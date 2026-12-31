# competition_canvas.R — Canvas-based competition trajectory animation widget
#
# Data is stored once and frames are drawn on demand in the browser, so it
# scales to long runs. Returns an htmlwidget.

#' @importFrom htmlwidgets createWidget sizingPolicy
NULL

.title_case <- function(s) {
  paste0(toupper(substring(s, 1L, 1L)), substring(s, 2L))
}

.names_from_strategies <- function(kinds) {
  tbl <- table(kinds)
  labels <- character(length(kinds))
  counters <- list()
  for (i in seq_along(kinds)) {
    k <- kinds[i]
    nice <- .title_case(k)
    if (tbl[[k]] == 1L) {
      labels[i] <- nice
    } else {
      idx <- counters[[k]]
      if (is.null(idx)) idx <- 0L
      counters[[k]] <- idx + 1L
      labels[i] <- paste0(nice, " ", LETTERS[counters[[k]]])
    }
  }
  labels
}

.annotate_names_with_strategies <- function(names, kinds) {
  vapply(seq_along(names), function(i) {
    paste0(names[i], " (", .title_case(kinds[i]), ")")
  }, character(1))
}

# Serialise a named list of overlay objects to the overlays_static JSON format.
# Point overlays (centroid, marginal_median, geometric_mean): list(x, y).
# Polygon overlays (pareto_set): convex_hull_2d matrix → list of [x,y] pairs.
.serialise_overlays_static <- function(overlays) {
  if (is.null(overlays) || length(overlays) == 0L) return(NULL)
  point_keys   <- c("centroid", "marginal_median", "geometric_mean")
  polygon_keys <- c("pareto_set")
  result <- list()
  for (nm in names(overlays)) {
    obj <- overlays[[nm]]
    if (nm %in% point_keys) {
      if (!is.list(obj) || is.null(obj$x) || is.null(obj$y)) {
        stop("Overlay '", nm, "' must be a list(x, y) from the corresponding _2d() function.")
      }
      result[[nm]] <- list(x = unname(obj$x), y = unname(obj$y))
    } else if (nm %in% polygon_keys) {
      if (!is.matrix(obj) || ncol(obj) != 2L) {
        stop("Overlay '", nm, "' must be a 2-column matrix from convex_hull_2d().")
      }
      result[[nm]] <- list(
        polygon = unname(lapply(seq_len(nrow(obj)), function(i) {
          list(unname(obj[i, 1L]), unname(obj[i, 2L]))
        }))
      )
    } else {
      stop("Unknown overlay key: '", nm, "'. ",
           "Valid keys: ", paste(c(point_keys, polygon_keys), collapse = ", "), ".")
    }
  }
  result
}

# Frame labels: "Round 1", ..., "Round n", then "Final". sprintf() gives no
# label for zero rounds; paste("Round", integer(0)) would give "Round ".
.competition_frame_names <- function(n_rounds) {
  c(sprintf("Round %d", seq_len(n_rounds)), "Final")
}

# A ring is a matrix with one row per point and columns x and y. The page
# and the saved file read it as [[x, y], ...], the same text a list of
# two-number lists gives, but a matrix is written about 20 times faster
# (review finding S07b-004: 5000 curves took 10 s as lists).
.flat_path_to_ring <- function(path_flat) {
  vals <- as.double(unname(unlist(path_flat)))
  n_points <- length(vals) %/% 2L
  if (n_points < 1L) return(list())
  matrix(vals[seq_len(2L * n_points)], ncol = 2L, byrow = TRUE)
}

# A payload read from a file holds each ring as a list of two-number lists.
# Turn the rings of the per-frame overlays into matrices, as a payload built
# by animate_competition_canvas() holds them, so that a loaded animation is
# written to its page as fast as a built one.
.ring_as_matrix <- function(ring) {
  if (!is.list(ring) || length(ring) == 0L) return(ring)
  ok <- all(vapply(ring, function(pt) {
    is.list(pt) && length(pt) == 2L &&
      is.numeric(pt[[1L]]) && length(pt[[1L]]) == 1L &&
      is.numeric(pt[[2L]]) && length(pt[[2L]]) == 1L
  }, logical(1L)))
  if (!ok) return(ring)
  matrix(as.double(unlist(ring)), ncol = 2L, byrow = TRUE)
}

.rings_as_matrices <- function(payload) {
  frames <- payload[["overlays_frames"]]
  if (!is.list(frames)) return(payload)
  shapes <- c(indifference_curves = "curves", winsets = "polygons",
              candidate_regions = "polygons")
  for (f in seq_along(frames)) {
    if (!is.list(frames[[f]])) next
    for (kind in intersect(names(shapes), names(frames[[f]]))) {
      part <- shapes[[kind]]
      entries <- frames[[f]][[kind]]
      if (!is.list(entries)) next
      for (e in seq_along(entries)) {
        items <- if (is.list(entries[[e]])) entries[[e]][[part]] else NULL
        if (!is.list(items)) next
        for (i in seq_along(items)) {
          if (is.list(items[[i]]) && !is.null(items[[i]][["ring"]])) {
            items[[i]][["ring"]] <- .ring_as_matrix(items[[i]][["ring"]])
          }
        }
        entries[[e]][[part]] <- items
      }
      frames[[f]][[kind]] <- entries
    }
  }
  payload[["overlays_frames"]] <- frames
  payload
}

# Seconds one 2D winset takes per voter cubed. Measured on an Apple M-series
# laptop with Euclidean distance and 64 samples (0.25 s for 21 voters, 1.7 s
# for 41, 5.5 s for 61, 25 s for 101). Manhattan and Chebyshev winsets are
# faster. Python holds the same number in plots.py.
.WINSET_SECONDS_PER_VOTER_CUBED <- 2.5e-5

.winset_seconds_estimate <- function(n_winsets, n_voters) {
  as.double(n_winsets) * as.double(n_voters)^3 * .WINSET_SECONDS_PER_VOTER_CUBED
}

# "45 seconds", "9 minutes" or "2.5 hours". floor(x + 0.5) rounds a half up
# in both languages.
.duration_words <- function(seconds) {
  if (seconds < 90) {
    n <- floor(seconds + 0.5)
    return(paste(format(n, scientific = FALSE), if (n == 1) "second" else "seconds"))
  }
  if (seconds < 5400) {
    return(paste(format(floor(seconds / 60 + 0.5), scientific = FALSE), "minutes"))
  }
  paste(sprintf("%.1f", floor(seconds / 360 + 0.5) / 10), "hours")
}

# The size settings of animate_competition_canvas(). Returns them as whole
# numbers. Python gives the same sentences from _animation_sizes().
.animation_sizes <- function(ic_num_samples, ic_max_curves, winset_num_samples,
                             winset_max, winset_max_seconds) {
  fn <- "animate_competition_canvas"
  top <- .Machine$integer.max
  out <- list(
    ic_num_samples = as.integer(.check_whole(ic_num_samples, fn,
                                             "ic_num_samples", 3, top)),
    ic_max_curves = as.integer(.check_whole(ic_max_curves, fn,
                                            "ic_max_curves", 0, top)),
    winset_num_samples = as.integer(.check_whole(winset_num_samples, fn,
                                                 "winset_num_samples", 4, top)),
    winset_max = as.integer(.check_whole(winset_max, fn, "winset_max", 0, top))
  )
  if (!(is.numeric(winset_max_seconds) && length(winset_max_seconds) == 1L &&
        !is.na(winset_max_seconds) && winset_max_seconds >= 0)) {
    stop(fn, ": winset_max_seconds is ", .show_value(winset_max_seconds),
         ", but it must be a single number of at least 0.", call. = FALSE)
  }
  out$winset_max_seconds <- as.double(winset_max_seconds)
  out
}

.build_overlays_frames <- function(n_frames,
                                   ic_data = NULL,
                                   ic_indices = NULL,
                                   winsets = NULL,
                                   candidate_regions = NULL) {
  # A frame is a JSON object. An empty named list is written as {}, as in
  # Python; a plain list() would be written as [].
  frames <- replicate(as.integer(n_frames),
                      structure(list(), names = character(0)),
                      simplify = FALSE)

  if (!is.null(ic_data)) {
    for (frame_i in seq_along(ic_data)) {
      seat_curves <- ic_data[[frame_i]]
      if (length(seat_curves) == 0L) next
      seat_idxs <- if (!is.null(ic_indices) && frame_i <= length(ic_indices)) {
        ic_indices[[frame_i]]
      } else {
        as.list(seq_along(seat_curves) - 1L)
      }
      entries <- lapply(seq_along(seat_curves), function(seat_i) {
        list(
          candidate = unname(as.integer(seat_idxs[[seat_i]])),
          curves = lapply(seat_curves[[seat_i]], function(curve_flat) {
            list(ring = .flat_path_to_ring(curve_flat))
          })
        )
      })
      frames[[frame_i]][["indifference_curves"]] <- entries
    }
  }

  if (!is.null(winsets)) {
    for (frame_i in seq_along(winsets)) {
      frame_ws <- winsets[[frame_i]]
      entries <- Filter(Negate(is.null), lapply(frame_ws, function(ws) {
        if (is.null(ws)) return(NULL)
        paths <- ws$paths %||% list()
        holes <- ws$is_hole %||% list()
        polygons <- lapply(seq_along(paths), function(path_i) {
          list(
            ring = .flat_path_to_ring(paths[[path_i]]),
            hole = isTRUE(as.logical(holes[[path_i]]))
          )
        })
        list(
          candidate = unname(as.integer(ws$competitor_idx)),
          polygons = polygons
        )
      }))
      if (length(entries) > 0L) {
        frames[[frame_i]][["winsets"]] <- entries
      }
    }
  }

  if (!is.null(candidate_regions)) {
    for (frame_i in seq_along(candidate_regions)) {
      frame_regions <- candidate_regions[[frame_i]]
      entries <- Filter(Negate(is.null), lapply(frame_regions, function(region) {
        if (is.null(region)) return(NULL)
        paths <- region$paths %||% list()
        polygons <- lapply(paths, function(path_flat) {
          list(ring = .flat_path_to_ring(path_flat), hole = FALSE)
        })
        list(
          candidate = unname(as.integer(region$competitor_idx)),
          polygons = polygons
        )
      }))
      if (length(entries) > 0L) {
        frames[[frame_i]][["candidate_regions"]] <- entries
      }
    }
  }

  if (any(vapply(frames, length, integer(1L)) > 0L)) frames else NULL
}

# Internal helper: build the 1D canvas payload and return an htmlwidget.
.animate_competition_canvas_1d <- function(
    trace, d, competitor_names, voters, title, theme,
    width, height, trail, trail_len, dim_names, overlays,
    compute_ic, ic_loss_config, ic_dist_config, ic_num_samples, ic_max_curves,
    compute_winset = FALSE
) {
  n_rounds     <- d$n_rounds
  n_competitors <- d$n_competitors

  positions <- lapply(seq_len(n_rounds), function(r) trace$round_positions(r))
  positions[[n_rounds + 1L]] <- trace$final_positions()
  frame_names <- .competition_frame_names(n_rounds)

  vote_shares_list <- lapply(seq_len(n_rounds), function(r) {
    unname(as.list(trace$round_vote_shares(r)))
  })
  vote_shares_list[[n_rounds + 1L]] <- unname(as.list(trace$final_vote_shares()))

  # Voters — 1D flat numeric vector (each element is one voter's ideal point)
  voters_x <- unname(as.double(voters))

  all_x <- c(voters_x, unlist(lapply(positions, function(p) p[, 1L])))
  xlim  <- .range_with_origin(all_x)

  # 1D candidate colours use a green-free palette (voter dots are lime green).
  colors      <- .candidate_colors_1d(n_competitors, alpha = 0.95)
  voter_color <- .voter_point_color(theme)

  # 1D overlays — centroid (mean) and marginal median; others skipped with a warning
  overlays_out <- list()
  valid_1d <- c("centroid", "marginal_median")
  if (!is.null(overlays) && length(overlays) > 0L) {
    for (nm in names(overlays)) {
      if (nm == "centroid") {
        overlays_out[["centroid"]] <- list(x = unname(mean(voters_x)))
      } else if (nm == "marginal_median") {
        overlays_out[["marginal_median"]] <- list(x = unname(stats::median(voters_x)))
      } else {
        warning(
          "Overlay '", nm, "' is not supported for 1D traces and will be skipped. ",
          "Valid 1D overlays: ", paste(valid_1d, collapse = ", "), ".",
          call. = FALSE
        )
      }
    }
  }
  overlays_serialised <- if (length(overlays_out) > 0L) overlays_out else NULL

  # 1D IC computation
  ic_data               <- NULL
  ic_competitor_indices <- NULL
  if (isTRUE(compute_ic)) {
    n_voters <- length(voters_x)
    if (n_voters == 0L) stop("compute_ic = TRUE requires voters to be provided.")
    if (is.null(ic_loss_config)) ic_loss_config <- make_loss_config("linear")
    if (is.null(ic_dist_config)) ic_dist_config <- make_dist_config()

    n_frames <- n_rounds + 1L
    seat_idxs_per_frame <- vector("list", n_frames)
    for (r in seq_len(n_rounds)) {
      st <- trace$round_seat_totals(r)
      seat_idxs_per_frame[[r]] <- which(st > 0L)
    }
    final_ss <- trace$final_seat_shares()
    seat_idxs_per_frame[[n_frames]] <- which(final_ss > 0)
    # ic_max_curves does not apply in 1D: each curve is two numbers (lo, hi),
    # so the work is small whatever the number of voters and frames.

    ic_data               <- vector("list", n_frames)
    ic_competitor_indices <- vector("list", n_frames)
    for (frame_i in seq_len(n_frames)) {
      seat_idxs    <- seat_idxs_per_frame[[frame_i]]
      pos_mat      <- positions[[frame_i]]
      frame_curves <- vector("list", length(seat_idxs))
      frame_cidxs  <- integer(length(seat_idxs))
      for (s_i in seq_along(seat_idxs)) {
        s        <- unname(seat_idxs[s_i])
        seat_x   <- unname(pos_mat[s, 1L])
        frame_cidxs[s_i] <- s - 1L
        voter_curves <- vector("list", n_voters)
        for (v in seq_len(n_voters)) {
          voter_x_v <- voters_x[v]
          pts <- .Call("r_scs_ic_interval_1d",
                       as.double(voter_x_v), as.double(seat_x),
                       ic_loss_config, .dist_cfg(ic_dist_config, 1L),
                       PACKAGE = "socialchoicelab")
          voter_curves[[v]] <- as.list(unname(pts))
        }
        frame_curves[[s_i]] <- voter_curves
      }
      ic_data[[frame_i]]               <- frame_curves
      ic_competitor_indices[[frame_i]] <- as.list(frame_cidxs)
    }
  }

  # Seat-holder indices (unconditional, used by JS stats block)
  n_frames_all <- n_rounds + 1L
  seat_holder_indices_list <- vector("list", n_frames_all)
  for (r in seq_len(n_rounds)) {
    st <- trace$round_seat_totals(r)
    seat_holder_indices_list[[r]] <- as.list(unname(which(st > 0L) - 1L))
  }
  final_ss_all <- trace$final_seat_shares()
  seat_holder_indices_list[[n_frames_all]] <- as.list(unname(which(final_ss_all > 0) - 1L))

  dim_name_1d <- if (length(dim_names) >= 1L) as.character(dim_names[1L]) else "Dimension 1"

  payload <- list(
    n_dims            = 1L,
    voters_x          = unname(as.list(voters_x)),
    voter_color       = voter_color,
    xlim              = unname(as.list(xlim)),
    dim_names         = list(dim_name_1d),
    rounds            = unname(as.list(frame_names)),
    positions         = unname(lapply(positions, function(m) {
      unname(lapply(seq_len(nrow(m)), function(i) list(unname(m[i, 1L]))))
    })),
    competitor_names  = unname(as.list(competitor_names)),
    competitor_colors = unname(as.list(colors)),
    vote_shares       = unname(vote_shares_list),
    trail             = trail,
    trail_length      = trail_len,
    title             = title,
    seat_holder_indices = seat_holder_indices_list
  )
  if (!is.null(overlays_serialised)) {
    payload$overlays_static <- overlays_serialised
  }
  if (!is.null(ic_data)) {
    payload$indifference_curves   <- ic_data
    payload$ic_competitor_indices <- ic_competitor_indices
  }
  # WinSet intervals per frame (Euclidean 1D, exact O(n^2) sweep)
  if (isTRUE(compute_winset)) {
    if (length(voters_x) == 0L)
      stop("compute_winset = TRUE requires voters to be provided.")
    voters_x_dbl <- as.double(voters_x)
    n_frames_ws  <- n_rounds + 1L
    ws_data <- vector("list", n_frames_ws)
    for (frame_i in seq_len(n_frames_ws)) {
      seat_idxs <- if (frame_i <= n_rounds) {
        which(trace$round_seat_totals(frame_i) > 0L)
      } else {
        which(trace$final_seat_shares() > 0)
      }
      pos_mat <- positions[[frame_i]]
      frame_ws <- vector("list", length(seat_idxs))
      for (s_i in seq_along(seat_idxs)) {
        s      <- unname(seat_idxs[s_i])
        seat_x <- unname(pos_mat[s, 1L])
        iv     <- .Call("r_scs_winset_interval_1d", voters_x_dbl, as.double(seat_x))
        # An empty winset comes back as NaN. JSON has no NaN, so the two
        # ends are sent as null, as in Python.
        ws_empty <- !all(is.finite(iv))
        frame_ws[[s_i]] <- list(
          lo             = if (ws_empty) NULL else unname(iv[1L]),
          hi             = if (ws_empty) NULL else unname(iv[2L]),
          competitor_idx = s - 1L
        )
      }
      ws_data[[frame_i]] <- frame_ws
    }
    payload$winset_intervals_1d <- ws_data
  }

  htmlwidgets::createWidget(
    name = "competition_canvas",
    x = payload,
    width = width,
    height = height,
    package = "socialchoicelab",
    sizingPolicy = htmlwidgets::sizingPolicy(
      viewer.defaultWidth  = 800L,
      viewer.defaultHeight = 400L,
      viewer.fill = FALSE,
      browser.defaultWidth = 900L,
      browser.defaultHeight = 400L,
      browser.fill = FALSE,
      padding = 0
    )
  )
}

#' Animate 2D competition trajectories (canvas backend)
#'
#' Renders competition trajectories using a canvas-based \code{htmlwidget}.
#' Data is sent once; the browser draws frames on demand. This scales to long
#' runs (hundreds or thousands of rounds) without large HTML payloads.
#'
#' @param trace A \code{\link{CompetitionTrace}} object.
#' @param voters Optional voter ideal points, or \code{NULL} (default) for
#'   no voters. In a 2D run: a flat numeric vector \code{[x0, y0, ...]} or a
#'   matrix with one row per voter and 2 columns. In a 1D run: a flat numeric
#'   vector or a matrix with 1 column. Every value must be a finite number.
#'   In a 2D animation the voters also give the "Heatmap" layer: a smoothed
#'   picture of where the voters are, whose blur width is 0.14 of the larger
#'   axis range of the plot (it is not fitted to the voters).
#' @param competitor_names Optional character labels for competitors.
#' @param title Plot title (used for layout; currently not drawn on canvas).
#' @param theme Colour theme (same options as \code{\link{plot_spatial_voting}}).
#' @param width,height Widget dimensions in pixels.
#' @param trail Trail style: \code{"fade"}, \code{"full"}, or \code{"none"}.
#' @param trail_length When \code{trail = "fade"}, either \code{"short"},
#'   \code{"medium"}, \code{"long"}, or a positive integer.
#' @param dim_names Length-2 character vector for axis titles.
#' @param overlays Optional named list of static overlays to draw on every
#'   frame. Each element is the result of a geometry function:
#'   \describe{
#'     \item{\code{centroid}}{From \code{\link{centroid_2d}}: \code{list(x,y)}.}
#'     \item{\code{marginal_median}}{From \code{\link{marginal_median_2d}}: \code{list(x,y)}.}
#'     \item{\code{geometric_mean}}{From \code{\link{geometric_mean_2d}}: \code{list(x,y)}.
#'       Requires all voter coordinates to be strictly positive.}
#'     \item{\code{pareto_set}}{From \code{\link{convex_hull_2d}}: matrix of hull vertices.
#'       Valid only under Euclidean distance with uniform salience.}
#'   }
#' @param compute_ic Logical. When \code{TRUE}, compute per-frame indifference
#'   curves for every voter through each seat holder's position and bundle them
#'   into the widget payload. A toggle is then shown in the player UI. Default
#'   \code{FALSE}. Requires \code{voters} to be provided.
#' @param ic_loss_config Loss configuration for IC computation (from
#'   \code{\link{make_loss_config}}). Default \code{NULL} uses linear loss with
#'   sensitivity 1, producing pure iso-distance curves that match competition
#'   vote logic.
#' @param ic_dist_config Distance configuration for IC computation (from
#'   \code{\link{make_dist_config}}). Default \code{NULL} uses the distance
#'   configuration the competition actually ran under (\code{trace$dist_config()});
#'   pass an explicit value only to deliberately show indifference curves
#'   under a different metric than the trace.
#' @param ic_num_samples Integer >= 3. Number of polygon vertices sampled per
#'   indifference curve for smooth shapes (circle / ellipse / superellipse).
#'   Exact polygons always use 4 vertices regardless of this value. Default 32.
#' @param ic_max_curves Maximum total indifference curves allowed across all
#'   frames (\code{n_voters × seats_per_frame × n_frames}). Exceeding this
#'   raises an error; a total equal to the limit is accepted. Default 5000.
#'   Applies to 2D animations only: a 1D curve is two numbers, so no limit is
#'   needed.
#' @param compute_winset Logical. When \code{TRUE}, compute per-frame WinSet
#'   boundaries for each seat holder's current position and bundle them into
#'   the widget payload. A toggle is then shown in the player UI. Default
#'   \code{FALSE}. Requires \code{voters} to be provided. The WinSet is
#'   computed using the configured voting rule (\code{winset_k}) and distance
#'   metric (\code{winset_dist_config}); no assumption is made about which
#'   rule is in use.
#' @param winset_dist_config Distance configuration for WinSet computation
#'   (from \code{\link{make_dist_config}}). Default \code{NULL} uses the
#'   distance configuration the competition actually ran under
#'   (\code{trace$dist_config()}); pass an explicit value only to
#'   deliberately show the WinSet under a different metric than the trace.
#' @param winset_k Voting rule threshold passed to \code{\link{winset_2d}}.
#'   Use \code{"simple"} for simple majority, or a positive integer \code{k}.
#'   Default \code{"simple"}. A 1D animation computes the winset for a
#'   simple majority only, so any other value is an error there.
#' @param winset_num_samples Integer >= 4. Boundary approximation quality
#'   (number of sample points on the WinSet boundary). Default \code{64L}.
#' @param winset_max Maximum total WinSet computations allowed in the whole
#'   animation (\code{seats_per_frame × n_frames}). Exceeding this raises an
#'   error; a total equal to the limit is accepted. It bounds the size of the
#'   page. Default \code{1000L}. Applies to 2D animations only.
#' @param winset_max_seconds Longest estimated time, in seconds, that
#'   building all the winsets of the animation may take. The estimate is
#'   \code{n_winsets × n_voters^3 × 0.000025} seconds: the time for one
#'   winset grows with the cube of the number of voters. A run whose
#'   estimate is above the limit is refused before any winset is built;
#'   raise the limit to wait for it (\code{Inf} switches the check off).
#'   The estimate is rough: it was measured on one laptop for Euclidean
#'   distance, and Manhattan and Chebyshev winsets are faster. Default
#'   \code{120}. Applies to 2D animations only: a 1D winset is fast.
#' @param compute_voronoi Logical. When \code{TRUE}, compute Euclidean Voronoi
#'   (candidate) regions per frame and show a "Voronoi" toggle in the canvas.
#'   Requires the trace itself to have run under Euclidean (L2) distance with
#'   uniform salience (\code{trace$dist_config()}) — raises an error naming
#'   the trace's actual metric otherwise, since Voronoi regions are only
#'   geometrically valid relative to the metric the competition used.
#'   Default \code{FALSE}.
#' @param voronoi_dist_config Distance configuration for Voronoi (must be
#'   Euclidean when \code{compute_voronoi} is \code{TRUE}). Default
#'   \code{NULL} uses the trace's own distance configuration, which must
#'   itself be Euclidean with uniform salience for \code{compute_voronoi = TRUE}
#'   to succeed.
#' @return An \code{htmlwidget} object of class \code{competition_canvas}.
#' @export
animate_competition_canvas <- function(trace,
                                      voters = NULL,
                                      competitor_names = NULL,
                                      title = "Competition Trajectories",
                                      theme = "dark2",
                                      width = NULL,
                                      height = NULL,
                                      trail = "fade",
                                      trail_length = "medium",
                                      dim_names = c("Dimension 1", "Dimension 2"),
                                      overlays = NULL,
                                      compute_ic = FALSE,
                                      ic_loss_config = NULL,
                                      ic_dist_config = NULL,
                                      ic_num_samples = 32L,
                                      ic_max_curves  = 5000L,
                                      compute_winset = FALSE,
                                      winset_dist_config = NULL,
                                      winset_k           = "simple",
                                      winset_num_samples = 64L,
                                      winset_max         = 1000L,
                                      winset_max_seconds = 120,
                                      compute_voronoi    = FALSE,
                                      voronoi_dist_config = NULL) {
  .plot_trace(trace)
  d <- trace$dims()
  # Voters are a flat list of numbers in a 1D run and 2D points otherwise;
  # both are checked here, before either branch reads them.
  if (!is.null(voters)) {
    voters <- if (d$n_dims == 1L) {
      .plot_numbers(voters, "voters", "animate_competition_canvas")
    } else {
      .plot_points_2d(voters, "voters", "animate_competition_canvas")
    }
  }

  # The distance configuration the competition actually ran under. Overlay
  # parameters below default to this (rather than hardcoded Euclidean) and
  # Euclidean-only overlays are checked against it, not just against
  # whatever overlay-specific config the caller happened to pass — closing
  # the non-Euclidean overlay guard gap described in
  # docs/status/ROADMAP.md Non-Euclidean geometry.
  trace_dist_config <- trace$dist_config()
  if (is.null(ic_dist_config)) ic_dist_config <- trace_dist_config
  if (is.null(winset_dist_config)) winset_dist_config <- trace_dist_config
  if (is.null(voronoi_dist_config)) voronoi_dist_config <- trace_dist_config

  # Validate common parameters before dispatching on dimensionality.
  strategy_kinds <- trace$strategy_kinds()
  if (is.null(competitor_names)) {
    competitor_names <- .names_from_strategies(strategy_kinds)
  } else {
    if (length(competitor_names) != d$n_competitors) {
      stop("competitor_names length must match n_competitors.")
    }
    competitor_names <- .annotate_names_with_strategies(
      competitor_names, strategy_kinds
    )
  }
  # Spelled exactly, as in Python; match.arg() also took a prefix such as "fa".
  .check_choice(trail, "trail", "animate_competition_canvas",
                c("fade", "full", "none"))
  if (!is.character(trail_length) && !is.numeric(trail_length)) {
    stop('trail_length must be an integer or one of "short", "medium", "long".')
  }
  if (is.character(trail_length) && !trail_length %in% c("short", "medium", "long")) {
    stop('trail_length "', trail_length, '" is not recognised. ',
         'Use "short" (1/3 rounds), "medium" (1/2 rounds), "long" (3/4 rounds), or a positive integer.')
  }

  n_seg <- max(d$n_rounds, 0L)
  trail_len <- if (is.character(trail_length)) {
    switch(trail_length,
      short  = max(1L, floor(n_seg / 3L)),
      medium = max(1L, floor(n_seg / 2L)),
      long   = max(1L, floor(n_seg * 3L / 4L))
    )
  } else {
    tl <- as.integer(trail_length)
    if (tl < 1L) stop("trail_length must be >= 1, got ", tl, ".")
    tl
  }

  sizes <- .animation_sizes(ic_num_samples, ic_max_curves, winset_num_samples,
                            winset_max, winset_max_seconds)
  ic_num_samples     <- sizes$ic_num_samples
  ic_max_curves      <- sizes$ic_max_curves
  winset_num_samples <- sizes$winset_num_samples
  winset_max         <- sizes$winset_max
  winset_max_seconds <- sizes$winset_max_seconds

  if (d$n_dims == 1L) {
    # The 1D winset is computed for a simple majority only. Drawing it under
    # another winset_k would show the wrong interval (review finding S06d-012).
    if (isTRUE(compute_winset) && !identical(winset_k, "simple")) {
      stop("animate_competition_canvas: winset_k is ", .show_value(winset_k),
           ", but a 1D animation computes the winset for a simple majority ",
           "only. Use winset_k = \"simple\", or leave winset_k out.",
           call. = FALSE)
    }
    if (isTRUE(compute_voronoi)) {
      warning("animate_competition_canvas: compute_voronoi is not supported ",
              "for 1D traces and was skipped.", call. = FALSE)
    }
    return(.animate_competition_canvas_1d(
      trace, d, competitor_names, voters, title, theme,
      width, height, trail, trail_len, dim_names, overlays,
      compute_ic, ic_loss_config, ic_dist_config, ic_num_samples, ic_max_curves,
      compute_winset = compute_winset
    ))
  }
  if (d$n_dims != 2L) {
    stop("animate_competition_canvas supports 1D and 2D traces, got n_dims = ",
         d$n_dims, ".")
  }

  .is_euclidean_uniform <- function(dc) {
    type_ok <- identical(dc$distance_type, 0L) ||
               identical(dc$distance_type, "euclidean")
    # No salience weights means a weight of 1 on every dimension.
    weights <- dc$salience_weights
    type_ok && (is.null(weights) ||
                  (length(weights) >= 2L && length(unique(weights)) == 1L))
  }

  .dist_type_label <- function(code) {
    labels <- c("euclidean", "manhattan", "chebyshev", "minkowski")
    if (is.numeric(code) && code >= 0L && code < length(labels)) {
      labels[code + 1L]
    } else {
      as.character(code)
    }
  }

  if (isTRUE(compute_voronoi)) {
    if (!.is_euclidean_uniform(trace_dist_config)) {
      stop(
        "compute_voronoi = TRUE requires the competition trace to have run ",
        "under Euclidean (L2) distance with uniform salience, but this ",
        "trace's distance_type was ", .dist_type_label(trace_dist_config$distance_type),
        " with weights ", paste(trace_dist_config$salience_weights, collapse = ", "),
        ". Voronoi candidate regions are only valid relative to the metric ",
        "the competition actually used, so they cannot be drawn for this trace."
      )
    }
    if (!.is_euclidean_uniform(voronoi_dist_config)) {
      stop(
        "compute_voronoi = TRUE requires Euclidean (L2) distance with uniform ",
        "salience. Voronoi for non-Euclidean metrics is planned; use ",
        "voronoi_dist_config = NULL or make_dist_config() for Euclidean."
      )
    }
  }

  vxy <- .flat_to_xy(voters)
  positions <- lapply(seq_len(d$n_rounds), function(r) trace$round_positions(r))
  positions[[d$n_rounds + 1L]] <- trace$final_positions()
  frame_names <- .competition_frame_names(d$n_rounds)

  vote_shares_list <- lapply(seq_len(d$n_rounds), function(r) {
    unname(as.list(trace$round_vote_shares(r)))
  })
  vote_shares_list[[d$n_rounds + 1L]] <- unname(as.list(trace$final_vote_shares()))

  all_x <- c(vxy$x, unlist(lapply(positions, function(p) p[, 1L])))
  all_y <- c(vxy$y, unlist(lapply(positions, function(p) p[, 2L])))
  xlim <- .range_with_origin(all_x)
  ylim <- .range_with_origin(all_y)

  colors <- scl_palette(theme, d$n_competitors, alpha = 0.95)
  voter_color <- .voter_point_color(theme)

  overlays_serialised <- .serialise_overlays_static(overlays)

  # ── Indifference-curve computation ──────────────────────────────────────────
  ic_data               <- NULL
  ic_competitor_indices <- NULL
  if (isTRUE(compute_ic)) {
    n_voters <- length(vxy$x)
    if (n_voters == 0L) {
      stop("compute_ic = TRUE requires voters to be provided.")
    }
    if (is.null(ic_loss_config)) ic_loss_config <- make_loss_config("linear")
    if (is.null(ic_dist_config)) ic_dist_config <- make_dist_config()

    n_frames <- d$n_rounds + 1L
    seat_idxs_per_frame <- vector("list", n_frames)
    for (r in seq_len(d$n_rounds)) {
      st <- trace$round_seat_totals(r)
      seat_idxs_per_frame[[r]] <- which(st > 0L)
    }
    final_ss <- trace$final_seat_shares()
    seat_idxs_per_frame[[n_frames]] <- which(final_ss > 0)

    total_ics <- sum(sapply(seat_idxs_per_frame, function(s) n_voters * length(s)))
    if (total_ics > ic_max_curves) {
      n_seats_max <- max(sapply(seat_idxs_per_frame, length))
      stop(
        "compute_ic: total IC count (", total_ics, ") exceeds ic_max_curves (",
        ic_max_curves, "). Got n_voters=", n_voters, ", max seats per frame=",
        n_seats_max, ", n_frames=", n_frames, ". ",
        "Reduce the number of voters, seats, or rounds, or increase ic_max_curves."
      )
    }

    ic_data               <- vector("list", n_frames)
    ic_competitor_indices <- vector("list", n_frames)
    for (frame_i in seq_len(n_frames)) {
      seat_idxs    <- seat_idxs_per_frame[[frame_i]]
      pos_mat      <- positions[[frame_i]]
      frame_curves <- vector("list", length(seat_idxs))
      frame_cidxs  <- integer(length(seat_idxs))
      for (s_i in seq_along(seat_idxs)) {
        s        <- unname(seat_idxs[s_i])
        seat_pos <- unname(pos_mat[s, ])
        frame_cidxs[s_i] <- s - 1L
        voter_curves <- vector("list", n_voters)
        for (v in seq_len(n_voters)) {
          poly_mat <- ic_polygon_2d(
            vxy$x[v], vxy$y[v], seat_pos[1L], seat_pos[2L],
            ic_loss_config, ic_dist_config, ic_num_samples
          )
          voter_curves[[v]] <- as.vector(t(poly_mat))
        }
        frame_curves[[s_i]] <- voter_curves
      }
      ic_data[[frame_i]]               <- frame_curves
      ic_competitor_indices[[frame_i]] <- as.list(frame_cidxs)
    }
  }

  # ── WinSet computation ───────────────────────────────────────────────────────
  ws_data               <- NULL
  ws_competitor_indices <- NULL
  if (isTRUE(compute_winset)) {
    n_voters <- length(vxy$x)
    if (n_voters == 0L) {
      stop("compute_winset = TRUE requires voters to be provided.")
    }
    if (is.null(winset_dist_config)) winset_dist_config <- make_dist_config()

    n_frames <- d$n_rounds + 1L
    seat_idxs_per_frame <- vector("list", n_frames)
    for (r in seq_len(d$n_rounds)) {
      st <- trace$round_seat_totals(r)
      seat_idxs_per_frame[[r]] <- which(st > 0L)
    }
    final_ss <- trace$final_seat_shares()
    seat_idxs_per_frame[[n_frames]] <- which(final_ss > 0)

    total_winsets <- sum(sapply(seat_idxs_per_frame, length))
    if (total_winsets > winset_max) {
      n_seats_max <- max(sapply(seat_idxs_per_frame, length))
      stop(
        "compute_winset: total WinSet count (", total_winsets, ") exceeds ",
        "winset_max (", winset_max, "). Got max seats per frame=", n_seats_max,
        ", n_frames=", n_frames, ". ",
        "Reduce the number of seats or rounds, or increase winset_max."
      )
    }
    # The time for one winset grows with the cube of the number of voters, so
    # the count of winsets alone does not bound the wait (finding S07b-003).
    est_seconds <- .winset_seconds_estimate(total_winsets, n_voters)
    if (est_seconds > winset_max_seconds) {
      stop(
        "animate_competition_canvas: compute_winset would build ",
        total_winsets, if (total_winsets == 1L) " winset" else " winsets",
        " for ", n_voters, " voters, which is estimated to take about ",
        .duration_words(est_seconds), ", more than the limit ",
        "winset_max_seconds = ", sprintf("%g", winset_max_seconds),
        ". The time for one winset grows with the cube of the number of ",
        "voters. Use fewer voters or fewer rounds, or raise ",
        "winset_max_seconds to wait for it.",
        call. = FALSE
      )
    }

    voter_ideals_flat <- as.double(c(rbind(vxy$x, vxy$y)))

    ws_data <- vector("list", n_frames)
    for (frame_i in seq_len(n_frames)) {
      seat_idxs <- seat_idxs_per_frame[[frame_i]]
      pos_mat   <- positions[[frame_i]]
      frame_ws  <- vector("list", length(seat_idxs))
      for (s_i in seq_along(seat_idxs)) {
        s        <- unname(seat_idxs[s_i])
        seat_pos <- unname(pos_mat[s, ])
        # One winset object per seat holder and frame: its emptiness and
        # its boundary are read from the same object. Asking the library
        # for the boundary twice built the whole winset twice (S07b-003).
        ws <- winset_2d(seat_pos, voter_ideals_flat,
                        dist_config = winset_dist_config, k = winset_k,
                        num_samples = winset_num_samples)
        if (isTRUE(ws$is_empty())) {
          frame_ws[[s_i]] <- NULL
        } else {
          bnd    <- ws$boundary()
          starts <- bnd$path_starts
          ends   <- c(starts[-1L] - 1L, nrow(bnd$xy))
          # Each path is a flat numeric vector x1, y1, x2, y2, ...
          paths <- lapply(seq_along(starts), function(p_i) {
            rows <- seq.int(starts[p_i], length.out = ends[p_i] - starts[p_i] + 1L)
            as.vector(t(unname(bnd$xy[rows, , drop = FALSE])))
          })
          frame_ws[[s_i]] <- list(
            paths          = paths,
            is_hole        = as.list(as.integer(bnd$path_is_hole)),
            competitor_idx = s - 1L
          )
        }
        rm(ws)
      }
      ws_data[[frame_i]] <- frame_ws
    }
  }

  # ── Voronoi (Euclidean) per frame ────────────────────────────────────────────
  voronoi_cells <- NULL
  if (isTRUE(compute_voronoi)) {
    n_frames_v <- d$n_rounds + 1L
    bbox <- c(xlim[1], ylim[1], xlim[2], ylim[2])
    voronoi_cells <- vector("list", n_frames_v)
    for (frame_i in seq_len(n_frames_v)) {
      pos_mat <- positions[[frame_i]]
      sites_xy <- as.double(as.vector(t(pos_mat)))
      n_sites <- nrow(pos_mat)
      frame_cells <- .Call(
        "r_scs_voronoi_cells_2d",
        sites_xy,
        as.integer(n_sites),
        as.double(bbox),
        PACKAGE = "socialchoicelab"
      )
      voronoi_cells[[frame_i]] <- frame_cells
    }
  }

  # ── Seat-holder indices (unconditional, used by JS stats block) ─────────────
  # 0-based competitor indices of seat holders per frame; minimal payload cost.
  n_frames_all <- d$n_rounds + 1L
  seat_holder_indices_list <- vector("list", n_frames_all)
  for (r in seq_len(d$n_rounds)) {
    st <- trace$round_seat_totals(r)
    seat_holder_indices_list[[r]] <- as.list(unname(which(st > 0L) - 1L))
  }
  final_ss_all <- trace$final_seat_shares()
  seat_holder_indices_list[[n_frames_all]] <- as.list(unname(which(final_ss_all > 0) - 1L))

  payload <- list(
    voters_x = unname(as.list(vxy$x)),
    voters_y = unname(as.list(vxy$y)),
    voter_color = voter_color,
    xlim = unname(as.list(xlim)),
    ylim = unname(as.list(ylim)),
    dim_names = unname(as.list(dim_names)),
    rounds = unname(as.list(frame_names)),
    positions = unname(lapply(positions, function(m) {
      unname(lapply(seq_len(nrow(m)), function(i) as.list(unname(m[i, ]))))
    })),
    competitor_names = unname(as.list(competitor_names)),
    competitor_colors = unname(as.list(colors)),
    vote_shares = unname(vote_shares_list),
    trail = trail,
    trail_length = trail_len,
    title = title,
    seat_holder_indices = seat_holder_indices_list
  )
  if (!is.null(overlays_serialised)) {
    payload$overlays_static <- overlays_serialised
  }
  overlays_frames <- .build_overlays_frames(
    length(frame_names),
    ic_data = ic_data,
    ic_indices = ic_competitor_indices,
    winsets = ws_data,
    candidate_regions = voronoi_cells
  )
  if (!is.null(overlays_frames)) {
    payload$overlays_frames <- overlays_frames
  }

  htmlwidgets::createWidget(
    name = "competition_canvas",
    x = payload,
    width = width,
    height = height,
    package = "socialchoicelab",
    sizingPolicy = htmlwidgets::sizingPolicy(
      viewer.defaultWidth  = 800L,
      viewer.defaultHeight = 700L,
      viewer.fill = FALSE,
      browser.defaultWidth = 900L,
      browser.defaultHeight = 800L,
      browser.fill = FALSE,
      padding = 0
    )
  )
}

#' Save a competition canvas widget to a .scsview file
#'
#' Serialises the pre-computed animation payload (positions, ICs, WinSet,
#' Cutlines, etc.) to a JSON file with metadata.  The file can be reloaded
#' later with \code{\link{load_competition_canvas}} without recomputing
#' anything.  R and Python packages can read each other's files.
#'
#' The file is a JSON object with the fields \code{format} (always
#' \code{"scsview"}), \code{version} (the number 2), \code{created},
#' \code{generator}, \code{width}, \code{height} and \code{payload}.  A widget
#' built without an explicit size stores \code{null} for \code{width} and
#' \code{height}.  Numbers are written with 17 significant digits, so a
#' loaded file holds exactly the numbers that were computed.  An empty 1D
#' winset is stored with \code{lo} and \code{hi} set to \code{null}.
#'
#' @param widget An \code{htmlwidget} returned by
#'   \code{\link{animate_competition_canvas}}.
#' @param path Path to the output file.  By convention use the
#'   \code{.scsview} extension.
#' @return \code{path}, invisibly.
#' @export
save_competition_canvas <- function(widget, path) {
  if (!inherits(widget, "htmlwidget")) {
    stop(
      "save_competition_canvas: 'widget' must be an htmlwidget ",
      "(returned by animate_competition_canvas())."
    )
  }
  envelope <- list(
    format    = "scsview",
    version   = .scsview_version,
    created   = format(Sys.time(), "%Y-%m-%dT%H:%M:%SZ", tz = "UTC"),
    generator = paste0("socialchoicelab/r/",
                       utils::packageVersion("socialchoicelab")),
    width     = widget$width,
    height    = widget$height,
    payload   = widget$x
  )
  # null = "null": a missing size is written as null, not {}.
  # na = "null": JSON has no NaN.
  # digits = I(17): 17 significant digits give back the same double.
  jsonlite::write_json(envelope, path, auto_unbox = TRUE, digits = I(17),
                       null = "null", na = "null")
  invisible(path)
}

# The version of the .scsview file layout that this package writes and reads.
.scsview_version <- 2L

# What kind of JSON value an R object read with simplifyVector = FALSE is.
# The words are the ones Python's loader uses.
.json_kind <- function(x) {
  if (is.null(x)) return("null")
  if (is.list(x)) {
    return(if (is.null(names(x))) "a list" else "an object")
  }
  if (is.character(x)) return("text")
  if (is.logical(x)) return("true or false")
  if (is.numeric(x)) return("a number")
  "an unknown value"
}

# The clause that says what a file holds in `field`. Text is shown in double
# quotes, so the text "2" and the number 2 read differently: has version "1",
# has version 3, has a list as its version, has no version.
.json_has <- function(field, x) {
  if (is.null(x)) return(paste0("has no ", field))
  if (is.character(x)) return(paste0("has ", field, " \"", x, "\""))
  if (is.logical(x)) {
    return(paste0("has ", field, " ", if (isTRUE(x)) "true" else "false"))
  }
  if (is.numeric(x)) return(paste0("has ", field, " ", sprintf("%.15g", x)))
  paste0("has ", .json_kind(x), " as its ", field)
}

.json_is_list <- function(x) is.list(x) && is.null(names(x))
.json_is_object <- function(x) is.list(x) && !is.null(names(x))

# Read and check a .scsview file. Returns the envelope. Every check gives one
# sentence, the same as Python's _read_scsview: what failed, what the file
# holds, and how to fix it.
.read_scsview <- function(path, check_width, check_height) {
  head <- paste0("load_competition_canvas: '", path, "' ")
  fix <- paste0(" Build the animation again with ",
                "animate_competition_canvas() and save it.")
  parsed <- tryCatch(
    list(value = jsonlite::read_json(path, simplifyVector = FALSE)),
    error = function(e) NULL
  )
  if (is.null(parsed)) {
    stop(head, "is not a JSON file, so it is not a competition canvas file.",
         fix, call. = FALSE)
  }
  envelope <- parsed$value
  if (!.json_is_object(envelope)) {
    stop(head, "holds ", .json_kind(envelope), " at the top level, but a ",
         "competition canvas file is a JSON object with the fields format, ",
         "version and payload.", fix, call. = FALSE)
  }
  fmt <- envelope[["format"]]
  if (!identical(fmt, "scsview")) {
    stop(head, .json_has("format", fmt),
         ", but a competition canvas file has format \"scsview\". ",
         "Is this file a competition canvas file?", call. = FALSE)
  }
  ver <- envelope[["version"]]
  ver_ok <- is.numeric(ver) && length(ver) == 1L && ver == .scsview_version
  if (!ver_ok) {
    stop(head, .json_has("version", ver),
         "; this package reads version ", .scsview_version, ".", fix,
         call. = FALSE)
  }
  payload <- envelope[["payload"]]
  if (!.json_is_object(payload)) {
    stop(head, if (is.null(payload)) "has no payload" else
           paste0("has a payload that is ", .json_kind(payload)),
         ", but the payload must be a JSON object.", fix, call. = FALSE)
  }
  needed <- c("rounds", "positions", "vote_shares", "competitor_names")
  for (field in needed) {
    value <- payload[[field]]
    if (!.json_is_list(value)) {
      stop(head, "has a payload in which ", field, " is ",
           if (is.null(value)) "missing" else .json_kind(value),
           ", but the player needs the lists rounds, positions, vote_shares ",
           "and competitor_names.", fix, call. = FALSE)
    }
  }
  n_frames <- length(payload[["rounds"]])
  per_frame <- c("positions", "vote_shares", "seat_holder_indices",
                 "overlays_frames", "winset_intervals_1d",
                 "indifference_curves")
  for (field in per_frame) {
    value <- payload[[field]]
    if (is.null(value)) next
    if (!.json_is_list(value)) {
      stop(head, "has a payload in which ", field, " is ", .json_kind(value),
           ", but it must be a list with one entry per frame.", fix,
           call. = FALSE)
    }
    if (length(value) != n_frames) {
      stop(head, "has ", n_frames, " entries in rounds but ", length(value),
           " in ", field, ", and every per-frame list must have the same ",
           "length.", fix, call. = FALSE)
    }
  }
  sizes <- c(if (check_width) "width", if (check_height) "height")
  for (field in sizes) {
    value <- envelope[[field]]
    if (is.null(value)) next
    ok <- is.numeric(value) && length(value) == 1L && is.finite(value) &&
      value >= 1 && value == floor(value)
    if (!ok) {
      stop(head, .json_has(field, value), ", but a stored size ",
           "must be a whole number of at least 1, or null. Pass width and ",
           "height to load_competition_canvas(), or build the animation ",
           "again with animate_competition_canvas() and save it.",
           call. = FALSE)
    }
  }
  envelope
}

#' Load a competition canvas from a .scsview file
#'
#' Reads a file written by \code{\link{save_competition_canvas}} (or its Python
#' equivalent) and returns an \code{htmlwidget} that can be displayed in the
#' RStudio Viewer, Shiny, or R Markdown, or saved to a standalone HTML file
#' with \code{htmlwidgets::saveWidget()}.
#'
#' The file must have \code{format} \code{"scsview"} and \code{version} 2.
#' A file with any other version, including the files written before version
#' 2, is refused; build the animation again and save it.  A file that is not
#' JSON, has no payload, lacks a list the player needs, or holds per-frame
#' lists of different lengths is refused with a sentence that says what the
#' file holds.
#'
#' @param path Path to a \code{.scsview} JSON file.
#' @param width,height Widget dimensions in pixels.  \code{NULL} uses the
#'   value stored in the file, or the package default when the file stores
#'   \code{null} (a widget saved without an explicit size).
#' @return An \code{htmlwidget} of class \code{competition_canvas}.
#' @export
load_competition_canvas <- function(path, width = NULL, height = NULL) {
  if (!file.exists(path)) {
    stop("load_competition_canvas: file not found: ", path)
  }
  envelope <- .read_scsview(path, check_width = is.null(width),
                            check_height = is.null(height))
  w <- if (!is.null(width))  width  else envelope[["width"]]
  h <- if (!is.null(height)) height else envelope[["height"]]
  is_1d <- isTRUE(envelope[["payload"]][["n_dims"]] == 1)
  sizing <- if (is_1d) {
    htmlwidgets::sizingPolicy(
      viewer.defaultWidth  = 800L,
      viewer.defaultHeight = 400L,
      viewer.fill = FALSE,
      browser.defaultWidth = 900L,
      browser.defaultHeight = 400L,
      browser.fill = FALSE,
      padding = 0
    )
  } else {
    htmlwidgets::sizingPolicy(
      viewer.defaultWidth  = 800L,
      viewer.defaultHeight = 700L,
      viewer.fill = FALSE,
      browser.defaultWidth = 900L,
      browser.defaultHeight = 800L,
      browser.fill = FALSE,
      padding = 0
    )
  }
  htmlwidgets::createWidget(
    name         = "competition_canvas",
    x            = .rings_as_matrices(envelope[["payload"]]),
    width        = w,
    height       = h,
    package      = "socialchoicelab",
    sizingPolicy = sizing
  )
}
