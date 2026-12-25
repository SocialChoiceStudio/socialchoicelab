# test_competition_canvas_limits.R: size limits and build speed of the
# competition animation (review package F23). The Python twin is
# test_competition_canvas_limits.py; the sentences are the same in both
# languages apart from how a language spells a value (NA and None, "x" and
# 'x').

.lim_fn <- "animate_competition_canvas"

.lim_trace <- function(positions, voters, max_rounds) {
  competition_run(
    positions, c("sticker", "sticker"), voters,
    dist_config = make_dist_config(),
    engine_config = make_competition_engine_config(
      seat_count = 1L, seat_rule = "plurality_top_k",
      max_rounds = max_rounds,
      step_config = make_competition_step_config(
        kind = "fixed", fixed_step_size = 0.5
      )
    )
  )
}

# n voters on a fixed pattern, with no random draw: x1, y1, x2, y2, ...
.lim_voters <- function(n) {
  i <- seq_len(n) - 1
  as.vector(rbind((i * 7) %% n / n, (i * 11) %% n / n))
}

.lim_v5 <- c(0, 0, 1, 0, 0.5, 1, 0.2, 0.7, 0.9, 0.4)   # 5 voters
.lim_v1d <- c(-1, -0.5, 0, 0.4, 1, 1.5, 2, 2.5, 3)     # 9 voters, 1D

.lim_msg <- function(expr) {
  tryCatch({
    force(expr)
    "NO ERROR"
  }, error = function(e) conditionMessage(e))
}

# ---------------------------------------------------------------------------
# The time estimate
# ---------------------------------------------------------------------------

test_that("the winset time estimate is winsets x voters cubed x 0.000025", {
  est <- socialchoicelab:::.winset_seconds_estimate
  expect_equal(est(1L, 10L), 0.025)
  expect_equal(est(101L, 61L), 101 * 61^3 * 2.5e-5)
  expect_equal(est(0L, 61L), 0)
  # Twice the voters is eight times the time.
  expect_equal(est(7L, 40L) / est(7L, 20L), 8)
})

test_that("a duration is written in seconds, minutes or hours", {
  words <- socialchoicelab:::.duration_words
  expect_identical(words(0.004), "0 seconds")
  expect_identical(words(1), "1 second")
  expect_identical(words(44.5), "45 seconds")
  expect_identical(words(89), "89 seconds")
  expect_identical(words(90), "2 minutes")
  expect_identical(words(573.1), "10 minutes")
  expect_identical(words(5399), "90 minutes")
  expect_identical(words(5400), "1.5 hours")
  expect_identical(words(86400), "24.0 hours")
})

# ---------------------------------------------------------------------------
# winset_max_seconds
# ---------------------------------------------------------------------------

test_that("an estimate equal to winset_max_seconds runs and one above is refused", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)   # 3 frames, 1 seat holder
  est <- socialchoicelab:::.winset_seconds_estimate(3L, 5L)
  expect_equal(est, 0.009375)
  w <- animate_competition_canvas(trace, voters = .lim_v5,
                                  compute_winset = TRUE,
                                  winset_max_seconds = est)
  expect_s3_class(w, "htmlwidget")
  expect_identical(
    .lim_msg(animate_competition_canvas(trace, voters = .lim_v5,
                                        compute_winset = TRUE,
                                        winset_max_seconds = 0.009)),
    paste0(
      "animate_competition_canvas: compute_winset would build 3 winsets for ",
      "5 voters, which is estimated to take about 0 seconds, more than the ",
      "limit winset_max_seconds = 0.009. The time for one winset grows with ",
      "the cube of the number of voters. Use fewer voters or fewer rounds, ",
      "or raise winset_max_seconds to wait for it."
    )
  )
  # Inf switches the check off; 0 refuses every winset.
  expect_s3_class(
    animate_competition_canvas(trace, voters = .lim_v5, compute_winset = TRUE,
                               winset_max_seconds = Inf),
    "htmlwidget"
  )
  expect_true(grepl(
    "winset_max_seconds = 0.",
    .lim_msg(animate_competition_canvas(trace, voters = .lim_v5,
                                        compute_winset = TRUE,
                                        winset_max_seconds = 0)),
    fixed = TRUE
  ))
})

test_that("61 voters and 100 rounds are refused at once by the default limit", {
  skip_without_lib()
  voters <- .lim_voters(61L)
  trace <- .lim_trace(c(0.1, 0.1, 0.9, 0.8), voters, 100L)
  started <- Sys.time()
  msg <- .lim_msg(animate_competition_canvas(trace, voters = voters,
                                             compute_winset = TRUE))
  elapsed <- as.numeric(difftime(Sys.time(), started, units = "secs"))
  expect_identical(
    msg,
    paste0(
      "animate_competition_canvas: compute_winset would build 101 winsets ",
      "for 61 voters, which is estimated to take about 10 minutes, more than ",
      "the limit winset_max_seconds = 120. The time for one winset grows ",
      "with the cube of the number of voters. Use fewer voters or fewer ",
      "rounds, or raise winset_max_seconds to wait for it."
    )
  )
  # Building the 101 winsets takes about 10 minutes; the refusal builds none.
  expect_lt(elapsed, 5)
})

test_that("winset_max_seconds is not asked for when compute_winset is FALSE", {
  skip_without_lib()
  voters <- .lim_voters(61L)
  trace <- .lim_trace(c(0.1, 0.1, 0.9, 0.8), voters, 100L)
  expect_s3_class(animate_competition_canvas(trace, voters = voters),
                  "htmlwidget")
})

# ---------------------------------------------------------------------------
# The two count limits, at the boundary
# ---------------------------------------------------------------------------

test_that("ic_max_curves equal to the need runs and one below is refused", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)   # 5 voters x 3 frames = 15
  expect_s3_class(
    animate_competition_canvas(trace, voters = .lim_v5, compute_ic = TRUE,
                               ic_max_curves = 15L),
    "htmlwidget"
  )
  expect_error(
    animate_competition_canvas(trace, voters = .lim_v5, compute_ic = TRUE,
                               ic_max_curves = 14L),
    "total IC count (15) exceeds ic_max_curves (14)", fixed = TRUE
  )
  expect_error(
    animate_competition_canvas(trace, voters = .lim_v5, compute_ic = TRUE,
                               ic_max_curves = 0L),
    "exceeds ic_max_curves (0)", fixed = TRUE
  )
})

test_that("winset_max equal to the need runs and one below is refused", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)   # 3 winsets
  expect_s3_class(
    animate_competition_canvas(trace, voters = .lim_v5, compute_winset = TRUE,
                               winset_max = 3L),
    "htmlwidget"
  )
  expect_error(
    animate_competition_canvas(trace, voters = .lim_v5, compute_winset = TRUE,
                               winset_max = 2L),
    "total WinSet count (3) exceeds winset_max (2)", fixed = TRUE
  )
})

# ---------------------------------------------------------------------------
# Size settings that are not a usable number
# ---------------------------------------------------------------------------

test_that("a size setting that is not a whole number in range is refused", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)
  call_with <- function(...) {
    .lim_msg(animate_competition_canvas(trace, voters = .lim_v5, ...))
  }
  whole <- function(arg, shown, lo) {
    paste0(.lim_fn, ": ", arg, " is ", shown, ", but it must be a single ",
           "whole number from ", lo, " to 2147483647.")
  }
  expect_identical(call_with(ic_max_curves = 2.5),
                   whole("ic_max_curves", "2.5", 0))
  expect_identical(call_with(ic_max_curves = -1),
                   whole("ic_max_curves", "-1", 0))
  expect_identical(call_with(ic_max_curves = NA),
                   whole("ic_max_curves", "NA", 0))
  expect_identical(call_with(ic_max_curves = "many"),
                   whole("ic_max_curves", "\"many\"", 0))
  expect_identical(call_with(winset_max = 2.5),
                   whole("winset_max", "2.5", 0))
  expect_identical(call_with(winset_max = NA),
                   whole("winset_max", "NA", 0))
  expect_identical(call_with(ic_num_samples = 2),
                   whole("ic_num_samples", "2", 3))
  expect_identical(call_with(winset_num_samples = 3),
                   whole("winset_num_samples", "3", 4))
  expect_identical(call_with(winset_num_samples = 8.5),
                   whole("winset_num_samples", "8.5", 4))
  seconds <- function(shown) {
    paste0(.lim_fn, ": winset_max_seconds is ", shown,
           ", but it must be a single number of at least 0.")
  }
  expect_identical(call_with(winset_max_seconds = -1), seconds("-1"))
  expect_identical(call_with(winset_max_seconds = NA), seconds("NA"))
  expect_identical(call_with(winset_max_seconds = "long"), seconds("\"long\""))
  expect_identical(call_with(winset_max_seconds = c(1, 2)), seconds("c(1, 2)"))
  # The settings are checked in a 1D run too, and when the feature is off.
  trace1 <- .lim_trace(c(0, 2), .lim_v1d, 2L)
  expect_identical(
    .lim_msg(animate_competition_canvas(trace1, voters = .lim_v1d,
                                        winset_max = 2.5)),
    whole("winset_max", "2.5", 0)
  )
})

# ---------------------------------------------------------------------------
# winset_k
# ---------------------------------------------------------------------------

.lim_rings <- function(w) {
  lapply(w$x$overlays_frames, function(frame) {
    lapply(frame$winsets, function(entry) {
      lapply(entry$polygons, function(poly) poly$ring)
    })
  })
}

test_that("winset_k changes the 2D winsets", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)
  build <- function(k) {
    animate_competition_canvas(trace, voters = .lim_v5, compute_winset = TRUE,
                               winset_k = k)
  }
  simple <- .lim_rings(build("simple"))
  three  <- .lim_rings(build(3L))      # a simple majority of 5 voters is 3
  four   <- .lim_rings(build(4L))
  expect_gt(length(simple[[1L]]), 0L)
  expect_identical(three, simple)
  expect_false(identical(four, simple))
  # The animation draws what winset_2d() gives for the same k. The seat
  # holder is a sticker at (0, 0) in every frame.
  seat <- trace$round_positions(1L)[1L, ]
  ws4 <- winset_2d(seat, .lim_v5, k = 4L, num_samples = 64L)
  expect_false(ws4$is_empty())
  expect_identical(nrow(do.call(rbind, four[[1L]][[1L]])),
                   nrow(ws4$boundary()$xy))
  # One voter sits on the seat holder, so no point is preferred by all five:
  # the winset is empty in every frame and no overlay is sent.
  expect_true(winset_2d(seat, .lim_v5, k = 5L)$is_empty())
  expect_null(build(5L)$x$overlays_frames)
})

test_that("a 1D animation refuses a winset_k other than \"simple\"", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 2), .lim_v1d, 2L)
  expect_identical(
    .lim_msg(animate_competition_canvas(trace, voters = .lim_v1d,
                                        compute_winset = TRUE, winset_k = 7)),
    paste0(
      "animate_competition_canvas: winset_k is 7, but a 1D animation ",
      "computes the winset for a simple majority only. Use winset_k = ",
      "\"simple\", or leave winset_k out."
    )
  )
  w <- animate_competition_canvas(trace, voters = .lim_v1d,
                                  compute_winset = TRUE, winset_k = "simple")
  expect_length(w$x$winset_intervals_1d, 3L)
  # Without compute_winset, winset_k is not used and is not refused.
  expect_s3_class(
    animate_competition_canvas(trace, voters = .lim_v1d, winset_k = 7),
    "htmlwidget"
  )
})

test_that("the size limits do not apply to a 1D animation", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 2), .lim_v1d, 2L)
  w <- animate_competition_canvas(
    trace, voters = .lim_v1d, compute_ic = TRUE, compute_winset = TRUE,
    ic_max_curves = 0L, winset_max = 0L, winset_max_seconds = 0
  )
  expect_length(w$x$indifference_curves, 3L)
  expect_length(w$x$winset_intervals_1d, 3L)
})

test_that("compute_voronoi on a 1D trace gives a warning and is skipped", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 2), .lim_v1d, 2L)
  expect_warning(
    w <- animate_competition_canvas(trace, voters = .lim_v1d,
                                    compute_voronoi = TRUE),
    paste0("animate_competition_canvas: compute_voronoi is not supported ",
           "for 1D traces and was skipped."),
    fixed = TRUE
  )
  expect_false("overlays_frames" %in% names(w$x))
})

# ---------------------------------------------------------------------------
# Each winset is built once
# ---------------------------------------------------------------------------

test_that("the animation builds one winset per seat holder and frame", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 4L)   # 5 frames, 1 seat holder
  real <- winset_2d
  calls <- 0L
  testthat::local_mocked_bindings(
    winset_2d = function(...) {
      calls <<- calls + 1L
      real(...)
    },
    .package = "socialchoicelab"
  )
  w <- animate_competition_canvas(trace, voters = .lim_v5,
                                  compute_winset = TRUE)
  expect_identical(calls, 5L)
  expect_length(w$x$overlays_frames, 5L)
})

test_that("the one-call boundary routine gives the boundary of winset_2d()", {
  skip_without_lib()
  # The routine builds the winset once and reads size and points from it
  # (review finding S07b-003). r/compound_api_demo.R calls it.
  voters <- c(0, 0, 2, 0, 1, 2)
  bnd <- .Call("r_scs_winset_2d_export_boundary", 1.0, 2 / 3, voters, -1L,
               64L, socialchoicelab:::.dist_cfg(make_dist_config(), 2L),
               PACKAGE = "socialchoicelab")
  ws <- winset_2d(c(1.0, 2 / 3), voters, num_samples = 64L)
  ref <- ws$boundary()
  expect_false(bnd$empty)
  expect_identical(length(bnd$paths), length(ref$path_starts))
  expect_identical(unlist(bnd$paths), as.vector(t(unname(ref$xy))))
  expect_identical(as.logical(bnd$is_hole), as.logical(ref$path_is_hole))
  # An empty winset: all three voters at the status quo.
  empty <- .Call("r_scs_winset_2d_export_boundary", 0, 0, c(0, 0, 0, 0, 0, 0),
                 -1L, 64L,
                 socialchoicelab:::.dist_cfg(make_dist_config(), 2L),
                 PACKAGE = "socialchoicelab")
  expect_true(empty$empty)
  expect_null(empty$paths)
  # A bad setting is an error, not a crash.
  expect_error(
    .Call("r_scs_winset_2d_export_boundary", 1.0, 2 / 3, voters, -1L, 1L,
          socialchoicelab:::.dist_cfg(make_dist_config(), 2L),
          PACKAGE = "socialchoicelab")
  )
})

# ---------------------------------------------------------------------------
# Rings are written fast, with the same text
# ---------------------------------------------------------------------------

.lim_json <- function(x) as.character(htmlwidgets:::toJSON2(x))

test_that("a ring is a matrix that is written as a list of points", {
  ring <- socialchoicelab:::.flat_path_to_ring(c(0, 0.5, 1, 1 / 3, 2, -1))
  expect_identical(dim(ring), c(3L, 2L))
  expect_identical(
    .lim_json(list(ring = ring)),
    '{"ring":[[0,0.5],[1,0.3333333333333333],[2,-1]]}'
  )
  # The text is the one a list of two-number lists gives.
  as_lists <- lapply(seq_len(nrow(ring)), function(i) as.list(ring[i, ]))
  expect_identical(.lim_json(list(ring = ring)),
                   .lim_json(list(ring = as_lists)))
  # One point, no point, and an odd last number (dropped, as before).
  one <- socialchoicelab:::.flat_path_to_ring(c(0.5, 0.25))
  expect_identical(.lim_json(list(ring = one)), '{"ring":[[0.5,0.25]]}')
  expect_identical(
    .lim_json(list(ring = socialchoicelab:::.flat_path_to_ring(numeric(0)))),
    '{"ring":[]}'
  )
  expect_identical(
    dim(socialchoicelab:::.flat_path_to_ring(c(1, 2, 3))), c(1L, 2L)
  )
  # The saved file keeps 17 significant digits.
  tmp <- tempfile(fileext = ".json")
  on.exit(unlink(tmp))
  jsonlite::write_json(list(ring = ring), tmp, auto_unbox = TRUE,
                       digits = I(17))
  expect_identical(
    paste(readLines(tmp, warn = FALSE), collapse = ""),
    '{"ring":[[0,0.5],[1,0.33333333333333331],[2,-1]]}'
  )
})

test_that("5000 indifference curves are written to the page in under 5 s", {
  # 50 voters x 100 frames at 33 points per curve took 10 s when a ring was
  # a list of two-number lists, and takes about 0.5 s as matrices.
  curves <- lapply(seq_len(5000L), function(i) {
    list(ring = socialchoicelab:::.flat_path_to_ring(sin(i + seq_len(66L))))
  })
  elapsed <- system.time(text <- .lim_json(curves))[["elapsed"]]
  expect_lt(elapsed, 5)
  expect_gt(nchar(text), 5000L * 33L * 10L)
})

test_that("a loaded animation holds its rings as matrices and sends the same page", {
  skip_without_lib()
  trace <- .lim_trace(c(0, 0, 2, 1), .lim_v5, 2L)
  w <- animate_competition_canvas(trace, voters = .lim_v5, compute_ic = TRUE,
                                  compute_winset = TRUE,
                                  compute_voronoi = TRUE)
  tmp <- tempfile(fileext = ".scsview")
  on.exit(unlink(tmp))
  save_competition_canvas(w, tmp)
  loaded <- load_competition_canvas(tmp)
  frame <- loaded$x$overlays_frames[[1L]]
  expect_true(is.matrix(frame$indifference_curves[[1L]]$curves[[1L]]$ring))
  expect_true(is.matrix(frame$winsets[[1L]]$polygons[[1L]]$ring))
  expect_true(is.matrix(frame$candidate_regions[[1L]]$polygons[[1L]]$ring))
  expect_identical(loaded$x$overlays_frames, w$x$overlays_frames)
  expect_identical(.lim_json(loaded$x), .lim_json(w$x))
})

test_that("a ring that is not a list of two-number points is left as it is", {
  as_matrix <- socialchoicelab:::.ring_as_matrix
  expect_identical(as_matrix(list()), list())
  expect_identical(as_matrix(list(list(1, 2), list(3))),
                   list(list(1, 2), list(3)))
  expect_identical(as_matrix(list(list(1, "a"))), list(list(1, "a")))
  expect_identical(as_matrix(list(list(1, 2), list(3, 4))),
                   matrix(c(1, 2, 3, 4), ncol = 2L, byrow = TRUE))
  # A payload without per-frame overlays passes through unchanged.
  payload <- list(n_dims = 2L, rounds = list("Final"))
  expect_identical(socialchoicelab:::.rings_as_matrices(payload), payload)
})

# ---------------------------------------------------------------------------
# Per-voter layers of the static plot
# ---------------------------------------------------------------------------

test_that("layer_ic and layer_preferred_regions keep earlier curves and add one per voter", {
  skip_without_lib()
  fig <- plot_spatial_voting(.lim_v5, sq = c(0.5, 0.5))
  fig <- layer_ic(fig, .lim_v5, sq = c(0.5, 0.5))
  expect_length(fig$x$layers$ic_curves, 5L)
  more <- .lim_voters(7L)
  fig <- layer_ic(fig, more, sq = c(0.5, 0.5))
  expect_length(fig$x$layers$ic_curves, 12L)
  expect_true(all(vapply(fig$x$layers$ic_curves,
                         function(e) is.numeric(e$xy) && is.character(e$line),
                         logical(1L))))
  fig <- layer_preferred_regions(fig, .lim_v5, sq = c(0.5, 0.5))
  fig <- layer_preferred_regions(fig, more, sq = c(0.5, 0.5))
  expect_length(fig$x$layers$preferred_regions, 12L)
  expect_true(all(vapply(fig$x$layers$preferred_regions,
                         function(e) is.numeric(e$xy) && is.character(e$fill),
                         logical(1L))))
})

test_that("the per-voter layers take time in proportion to the voters", {
  skip_without_lib()
  # 40,000 voters took 5.5 s in layer_ic when the list grew one voter at a
  # time; built at full length it takes well under a second.
  voters <- .lim_voters(40000L)
  fig <- plot_spatial_voting(.lim_v5, sq = c(0.5, 0.5))
  elapsed <- system.time(
    fig <- layer_ic(fig, voters, sq = c(0.5, 0.5))
  )[["elapsed"]]
  expect_length(fig$x$layers$ic_curves, 40000L)
  expect_lt(elapsed, 3)
})
