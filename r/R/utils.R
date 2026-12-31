#' @useDynLib socialchoicelab, .registration = TRUE
#' @keywords internal
"_PACKAGE"

#' Create a distance configuration
#'
#' Returns a named list accepted by every function that takes a
#' \code{dist_config} argument.
#'
#' @param distance_type Character. Any other value, including a number or a
#'   name in capital letters, is an error. One of \code{"euclidean"} (L2,
#'   default), \code{"manhattan"} (L1), \code{"chebyshev"} (L∞), or
#'   \code{"minkowski"} (general Lp).
#' @param salience_weights Numeric vector of salience weights, one per
#'   dimension, or \code{NULL} (default). \code{NULL} means a weight of 1 on
#'   every dimension of the data the configuration is used with, so the same
#'   configuration works for 1D and 2D data. Weights must be finite
#'   and >= 0; a weight of 0 turns that dimension off in distance-only
#'   functions. Functions that build a 2D shape (indifference curves, winsets,
#'   \code{core_2d}, uncovered-set and Heart boundaries) need every
#'   weight > 0 and give an error otherwise.
#' @param order_p Numeric. Minkowski exponent p (>= 1); ignored for other
#'   distance types. Must be a single number; \code{NULL}, \code{NA} or an
#'   empty vector is an error.
#' @return A named list with elements \code{distance_type},
#'   \code{salience_weights} and \code{order_p}.
#' @examples
#' # Euclidean (default):
#' cfg <- make_dist_config()
#'
#' # Manhattan with equal weights:
#' cfg_l1 <- make_dist_config(distance_type = "manhattan")
#'
#' # Euclidean with asymmetric salience weights:
#' cfg_w <- make_dist_config(salience_weights = c(2.0, 1.0))
#' @export
make_dist_config <- function(distance_type    = "euclidean",
                             salience_weights = NULL,
                             order_p          = 2.0) {
  type_int <- .check_choice(
    distance_type, "distance_type", "make_dist_config",
    c("euclidean", "manhattan", "chebyshev", "minkowski")
  ) - 1L
  if (!is.null(salience_weights)) {
    if (!is.numeric(salience_weights) || length(salience_weights) < 1L ||
        anyNA(salience_weights)) {
      stop(
        "make_dist_config: salience_weights must be a numeric vector with at ",
        "least one value (one per dimension) and no NA, but got ",
        .describe_value(salience_weights), ". Supply for example ",
        "salience_weights = c(1, 1), or leave salience_weights = NULL for a ",
        "weight of 1 on every dimension.",
        call. = FALSE
      )
    }
    salience_weights <- as.double(salience_weights)
  }
  .check_number(order_p, "order_p", "make_dist_config")
  list(
    distance_type    = type_int,
    salience_weights = salience_weights,
    order_p          = as.double(order_p)
  )
}

# The distance configuration in the form the C glue reads: build_dist_config()
# in src/scs_r_helpers.h takes the elements by position (distance_type,
# weights, n_weights, order_p), so do not reorder. dist_config = NULL is the
# default configuration. A configuration without salience weights gets a
# weight of 1 on each of the n_dims dimensions of the data (the Python
# binding does the same in _to_cffi_dist).
.dist_cfg <- function(dist_config, n_dims = 2L) {
  if (is.null(dist_config)) dist_config <- make_dist_config()
  if (!is.list(dist_config) ||
      !all(c("distance_type", "salience_weights", "order_p") %in%
             names(dist_config))) {
    stop(
      "dist_config must be a distance configuration made with ",
      "make_dist_config(), but got ", .describe_value(dist_config),
      ". Build it with make_dist_config(), or leave dist_config out for ",
      "Euclidean distance with a weight of 1 on every dimension.",
      call. = FALSE
    )
  }
  w <- dist_config[["salience_weights"]]
  if (is.null(w)) w <- rep(1.0, as.integer(n_dims))
  list(
    distance_type = dist_config[["distance_type"]],
    weights       = w,
    n_weights     = length(w),
    order_p       = dist_config[["order_p"]]
  )
}

#' Create a loss function configuration
#'
#' Returns a named list understood by all C API wrappers that accept a loss
#' configuration. The element order is fixed by contract with
#' \code{build_loss_config()} in \file{src/scs_r_helpers.h}; do not reorder.
#'
#' @param loss_type Character. One of \code{"linear"},
#'   \code{"quadratic"} (default), or \code{"gaussian"}. Python uses the
#'   same default.
#' @param sensitivity Numeric. Scale factor α used by linear and quadratic
#'   loss.
#' @param max_loss Numeric. Asymptote α used by Gaussian loss.
#' @param steepness Numeric. Rate parameter β used by Gaussian loss.
#'
#' Each of the three numbers must be a single number; \code{NULL}, \code{NA}
#' or an empty vector is an error.
#' @return A named list accepted by all functions that take a loss
#'   configuration argument.
#' @examples
#' # Quadratic (proximity-squared) loss (default):
#' cfg <- make_loss_config()
#'
#' # Linear loss:
#' cfg_l <- make_loss_config(loss_type = "linear")
#'
#' # Gaussian loss with custom parameters:
#' cfg_g <- make_loss_config(loss_type = "gaussian", max_loss = 2.0,
#'                           steepness = 0.5)
#' @export
make_loss_config <- function(loss_type   = "quadratic",
                             sensitivity = 1.0,
                             max_loss    = 1.0,
                             steepness   = 1.0) {
  type_int <- .check_choice(
    loss_type, "loss_type", "make_loss_config",
    c("linear", "quadratic", "gaussian")
  ) - 1L
  .check_number(sensitivity, "sensitivity", "make_loss_config")
  .check_number(max_loss, "max_loss", "make_loss_config")
  .check_number(steepness, "steepness", "make_loss_config")
  # Element order matches build_loss_config() in src/scs_r_helpers.h.
  list(
    loss_type   = type_int,
    sensitivity = as.double(sensitivity),
    max_loss    = as.double(max_loss),
    steepness   = as.double(steepness)
  )
}

#' Create a competition step-policy configuration
#'
#' Sets how far a competitor moves each round. It applies to strategies that
#' move by a step (\code{"hunter"}, \code{"predator"},
#' \code{"hunter_sticker"}). It does not apply to \code{"aggregator"}, which
#' moves straight to the average position of its supporters.
#'
#' The numbers used by the chosen \code{kind} must be finite and zero or
#' greater, and \code{jitter} must be from 0 to 1. Other values are an error
#' when the run starts.
#'
#' @param kind Character. One of \code{"fixed"}, \code{"random_uniform"}, or
#'   \code{"share_delta_proportional"}.
#' @param fixed_step_size Numeric. Used when \code{kind = "fixed"}.
#' @param min_step_size,max_step_size Numeric. Bounds for random-uniform steps.
#' @param proportionality_constant Numeric. Scale for share-delta-proportional
#'   step sizing.
#' @param jitter Numeric. Uniform noise magnitude added to each step after
#'   the primary step size is computed. Default \code{0.0} (no jitter).
#'
#' Each number must be a single number; \code{NULL}, \code{NA} or an empty
#' vector is an error.
#' @return Named list accepted by competition wrappers.
#' @export
make_competition_step_config <- function(kind = "fixed",
                                         fixed_step_size = 1.0,
                                         min_step_size = 0.0,
                                         max_step_size = 1.0,
                                         proportionality_constant = 1.0,
                                         jitter = 0.0) {
  kind_int <- .check_choice(
    kind, "kind", "make_competition_step_config",
    c("fixed", "random_uniform", "share_delta_proportional")
  ) - 1L
  fn <- "make_competition_step_config"
  .check_number(fixed_step_size, "fixed_step_size", fn)
  .check_number(min_step_size, "min_step_size", fn)
  .check_number(max_step_size, "max_step_size", fn)
  .check_number(proportionality_constant, "proportionality_constant", fn)
  .check_number(jitter, "jitter", fn)
  list(
    kind = kind_int,
    fixed_step_size = as.double(fixed_step_size),
    min_step_size = as.double(min_step_size),
    max_step_size = as.double(max_step_size),
    proportionality_constant = as.double(proportionality_constant),
    jitter = as.double(jitter)
  )
}

#' Create a competition termination configuration
#'
#' A run that stops because no competitor moved reports the reason
#' \code{"converged"}. This is so whether the convergence stop or the cycle
#' stop noticed it. The reason \code{"cycle_detected"} means the competitors
#' returned to positions they held two or more rounds earlier.
#'
#' @param stop_on_convergence Logical. Stop when no competitor moved more than
#'   \code{position_epsilon} in a round.
#' @param position_epsilon Numeric. Finite and zero or greater.
#' @param stop_on_cycle Logical. Stop when the competitors' positions repeat
#'   positions from one of the last \code{cycle_memory} rounds.
#' @param cycle_memory Integer. How many past rounds are remembered.
#' @param signature_resolution Numeric. Positions closer than this count as
#'   the same position when looking for a repeat. Must be finite and greater
#'   than zero, even when \code{stop_on_cycle} is \code{FALSE}; any other
#'   value is an error when the run starts.
#' @param stop_on_no_improvement Logical.
#' @param no_improvement_window Integer.
#' @param objective_epsilon Numeric. Finite and zero or greater.
#'
#' Each argument must be a single value of its type; \code{NULL}, \code{NA}
#' or an empty vector is an error.
#' @return Named list accepted by competition wrappers.
#' @export
make_competition_termination_config <- function(
    stop_on_convergence = FALSE,
    position_epsilon = 1e-8,
    stop_on_cycle = FALSE,
    cycle_memory = 50L,
    signature_resolution = 1e-6,
    stop_on_no_improvement = FALSE,
    no_improvement_window = 10L,
    objective_epsilon = 1e-8) {
  fn <- "make_competition_termination_config"
  .check_flag(stop_on_convergence, "stop_on_convergence", fn)
  .check_number(position_epsilon, "position_epsilon", fn)
  .check_flag(stop_on_cycle, "stop_on_cycle", fn)
  .check_count(cycle_memory, "cycle_memory", fn)
  .check_number(signature_resolution, "signature_resolution", fn)
  .check_flag(stop_on_no_improvement, "stop_on_no_improvement", fn)
  .check_count(no_improvement_window, "no_improvement_window", fn)
  .check_number(objective_epsilon, "objective_epsilon", fn)
  list(
    stop_on_convergence = as.logical(stop_on_convergence),
    position_epsilon = as.double(position_epsilon),
    stop_on_cycle = as.logical(stop_on_cycle),
    cycle_memory = as.integer(cycle_memory),
    signature_resolution = as.double(signature_resolution),
    stop_on_no_improvement = as.logical(stop_on_no_improvement),
    no_improvement_window = as.integer(no_improvement_window),
    objective_epsilon = as.double(objective_epsilon)
  )
}

#' Create a competition engine configuration
#'
#' @param seat_count Integer number of seats, 1 or greater. With
#'   \code{seat_rule = "plurality_top_k"} it must not exceed the number of
#'   competitors; a larger value is an error when the run starts.
#' @param seat_rule Character. One of \code{"plurality_top_k"} or
#'   \code{"hare_largest_remainder"}.
#' @param step_config A step config from \code{\link{make_competition_step_config}}.
#' @param boundary_policy Character. One of \code{"project_to_box"},
#'   \code{"stay_put"}, or \code{"reflect"}.
#' @param objective_kind Character. One of \code{"vote_share"} or
#'   \code{"seat_share"}.
#' @param max_rounds Integer.
#' @param termination A termination config from
#'   \code{\link{make_competition_termination_config}}.
#' @return Named list accepted by competition wrappers.
#' @export
make_competition_engine_config <- function(
    seat_count = 1L,
    seat_rule = "plurality_top_k",
    step_config = make_competition_step_config(),
    boundary_policy = "project_to_box",
    objective_kind = "vote_share",
    max_rounds = 10L,
    termination = make_competition_termination_config()) {
  fn <- "make_competition_engine_config"
  seat_rule_int <- .check_choice(
    seat_rule, "seat_rule", fn, c("plurality_top_k", "hare_largest_remainder")
  ) - 1L
  boundary_policy_int <- .check_choice(
    boundary_policy, "boundary_policy", fn,
    c("project_to_box", "stay_put", "reflect")
  ) - 1L
  objective_kind_int <- .check_choice(
    objective_kind, "objective_kind", fn, c("vote_share", "seat_share")
  ) - 1L
  .check_count(seat_count, "seat_count", "make_competition_engine_config")
  .check_count(max_rounds, "max_rounds", "make_competition_engine_config")
  list(
    seat_count = as.integer(seat_count),
    seat_rule = seat_rule_int,
    step_config = step_config,
    boundary_policy = boundary_policy_int,
    objective_kind = objective_kind_int,
    max_rounds = as.integer(max_rounds),
    termination = termination
  )
}

# ---------------------------------------------------------------------------
# Internal helpers (not exported)
# ---------------------------------------------------------------------------

# --- Input checks shared by the constructors and wrappers -------------------
#
# The C glue reads fixed numbers of values from R vectors. A vector that is
# empty or shorter than the count it is paired with makes the glue read memory
# R does not own (review findings S05b-001 to S05b-004). These helpers stop
# with an end-user message before any .Call(): what failed, what was entered,
# and how to fix it. The glue repeats the checks as a backstop.

# Describe a rejected value in a few words for an error message.
.describe_value <- function(x) {
  if (is.null(x)) return("NULL")
  if (!is.atomic(x)) return(paste0("an object of class '", class(x)[1L], "'"))
  if (length(x) == 0L) return(paste0("an empty ", class(x)[1L], " vector"))
  if (length(x) > 1L) {
    return(paste0("a ", class(x)[1L], " vector of length ", length(x)))
  }
  if (is.na(x)) return("NA")
  paste(deparse(x), collapse = "")
}

# One number that is not NA or NaN. Infinite values are left to the library,
# which rejects them where they are not allowed.
.check_number <- function(x, arg, fn) {
  if (!is.numeric(x) || length(x) != 1L || is.na(x)) {
    stop(
      fn, ": ", arg, " must be a single number, but got ", .describe_value(x),
      ". Supply one number, for example ", arg, " = 1.",
      call. = FALSE
    )
  }
  invisible(NULL)
}

# One whole number that is not NA and is at least `min`.
.check_count <- function(x, arg, fn, min = NULL) {
  ok <- is.numeric(x) && length(x) == 1L && !is.na(x) && is.finite(x) &&
    x == trunc(x) && abs(x) <= .Machine$integer.max &&
    (is.null(min) || x >= min)
  if (!ok) {
    stop(
      fn, ": ", arg, " must be a single whole number",
      if (!is.null(min)) paste0(" of at least ", min) else "",
      ", but got ", .describe_value(x), ". Supply one whole number, for ",
      "example ", arg, " = ", if (is.null(min)) 1L else max(min, 1L), ".",
      call. = FALSE
    )
  }
  invisible(NULL)
}

# The 1-based index of one alternative in a profile with `n_alts` alternatives.
# The message text is the same in the Python binding (`_check_alt_index`),
# apart from the argument name and the numbering (review finding S02c-004).
.check_alt_index <- function(alt, n_alts, fn) {
  if (!.is_whole_in(alt, 1, n_alts)) {
    stop(
      fn, ": alt_index is ",
      if (is.numeric(alt) && length(alt) == 1L && !is.na(alt)) {
        format(alt)
      } else {
        .show_value(alt)
      },
      ", but the profile has ",
      n_alts, " alternatives. Enter a whole number from 1 to ", n_alts, ".",
      call. = FALSE
    )
  }
  as.integer(alt)
}

# One TRUE or FALSE.
.check_flag <- function(x, arg, fn) {
  if (!is.logical(x) || length(x) != 1L || is.na(x)) {
    stop(
      fn, ": ", arg, " must be TRUE or FALSE, but got ", .describe_value(x),
      ". Supply ", arg, " = TRUE or ", arg, " = FALSE.",
      call. = FALSE
    )
  }
  invisible(NULL)
}

# A numeric vector (no particular length). Used before as.double().
.check_numeric_vector <- function(x, arg, fn) {
  if (!is.numeric(x)) {
    stop(
      fn, ": ", arg, " must be a numeric vector, but got ",
      .describe_value(x), ". Supply numbers for ", arg, ".",
      call. = FALSE
    )
  }
  invisible(NULL)
}

# A level set as level_set_2d() returns it, checked before
# level_set_to_polygon() hands it to the library (review findings S05a-010,
# S05b-005, S03a-003). The list can be edited or built by hand, so every
# element the type needs is looked up by name and checked. Returns the list in
# the fixed order and with the fixed types the C glue reads. The message texts
# are the same in the Python binding (socialchoicelab._functions
# ._check_level_set), apart from how a rejected value is described.
.level_set_fields <- list(
  circle = c("center_x", "center_y", "param0"),
  ellipse = c("center_x", "center_y", "param0", "param1"),
  superellipse = c("center_x", "center_y", "param0", "param1", "exponent_p"),
  polygon = c("center_x", "center_y", "vertices")
)

.level_set_field_meaning <- function(field, type) {
  switch(field,
    center_x = "the x coordinate of the centre",
    center_y = "the y coordinate of the centre",
    param0 = if (type == "circle") "the radius" else "the first semi-axis",
    param1 = "the second semi-axis",
    exponent_p = "the exponent",
    vertices = "the 4 corner points"
  )
}

.check_level_set <- function(level_set, fn) {
  hint <- " Pass the value returned by level_set_2d()."
  if (!is.list(level_set) || is.data.frame(level_set)) {
    stop(
      fn, ": level_set must be the value returned by level_set_2d(), but got ",
      .describe_value(level_set), ".", hint,
      call. = FALSE
    )
  }
  have <- names(level_set)
  have <- have[!is.na(have) & nzchar(have)]
  have_text <- if (length(have) > 0L) paste(have, collapse = ", ") else "nothing"
  type <- level_set[["type"]]
  if (!("type" %in% have)) {
    stop(
      fn, ": level_set has no \"type\". It has: ", have_text, ".", hint,
      call. = FALSE
    )
  }
  if (!is.character(type) || length(type) != 1L || is.na(type) ||
        !(type %in% names(.level_set_fields))) {
    stop(
      fn, ": level_set has type ", .describe_value(type), ", but the type ",
      "must be \"circle\", \"ellipse\", \"superellipse\" or \"polygon\".", hint,
      call. = FALSE
    )
  }
  out <- list(
    type = type, center_x = 0, center_y = 0, param0 = 0, param1 = 0,
    exponent_p = 0, vertices = NULL
  )
  for (field in .level_set_fields[[type]]) {
    meaning <- .level_set_field_meaning(field, type)
    value <- level_set[[field]]
    if (!(field %in% have) || is.null(value)) {
      stop(
        fn, ": level_set has no \"", field, "\" (", meaning, "), which ",
        if (type == "ellipse") "an" else "a", " \"", type, "\" level set needs. It has: ", have_text, ".", hint,
        call. = FALSE
      )
    }
    if (field == "vertices") {
      ok <- is.matrix(value) && is.numeric(value) &&
        identical(dim(value), c(4L, 2L)) && all(is.finite(value))
      if (!ok) {
        got <- if (is.matrix(value) && is.numeric(value)) {
          if (identical(dim(value), c(4L, 2L))) {
            "a value that is not finite"
          } else {
            paste0("a matrix with ", nrow(value), " rows and ", ncol(value),
                   " columns")
          }
        } else {
          .describe_value(value)
        }
        stop(
          fn, ": \"vertices\" of level_set must be 4 rows of 2 finite ",
          "numbers (x, y) for a polygon, but got ", got, ".", hint,
          call. = FALSE
        )
      }
      out$vertices <- matrix(as.double(value), nrow = 4L, ncol = 2L)
      next
    }
    if (!is.numeric(value) || length(value) != 1L || !is.finite(value)) {
      stop(
        fn, ": \"", field, "\" (", meaning, ") of level_set must be a single ",
        "finite number, but got ", .describe_value(value), ".", hint,
        call. = FALSE
      )
    }
    if (field %in% c("param0", "param1") && value < 0) {
      stop(
        fn, ": \"", field, "\" (", meaning, ") of level_set must not be ",
        "negative, but got ", format(value), ".", hint,
        call. = FALSE
      )
    }
    if (field == "exponent_p" && (value < 1 || value > 100)) {
      stop(
        fn, ": \"exponent_p\" (the exponent) of level_set must be from 1 to ",
        "100, but got ", format(value), ".", hint,
        call. = FALSE
      )
    }
    out[[field]] <- as.double(value)
  }
  out
}

# One weight per voter. The message text is the same in the Python binding
# (socialchoicelab._types._check_weights_length).
# `voter_ideals` is the flat vector that .points_2d() returns.
.check_weights_length <- function(weights, voter_ideals, fn) {
  .check_numeric_vector(weights, "weights", fn)
  n_voters <- length(voter_ideals) %/% 2L
  if (length(weights) != n_voters) {
    stop(
      fn, ": weights has length ", length(weights), " but there are ",
      n_voters, " voters. Supply exactly one weight per voter.",
      call. = FALSE
    )
  }
  invisible(NULL)
}

# Null-coalescing operator: return lhs unless it is NULL, then return rhs.
`%||%` <- function(lhs, rhs) if (!is.null(lhs)) lhs else rhs

# Validate that tie_break = "random" is accompanied by a stream_manager and
# stream_name. Call this at the top of every one_winner / rank_by_scores wrapper.
.check_tie_break_args <- function(tie_break, stream_manager, stream_name) {
  if (identical(tie_break, "random") &&
      (is.null(stream_manager) || is.null(stream_name))) {
    stop(
      "tie_break = \"random\" requires both stream_manager and stream_name. ",
      "Provide a StreamManager object and a registered stream name, or use ",
      "tie_break = \"smallest_index\"."
    )
  }
}

# Resolve the majority threshold argument: "simple" -> -1L, a whole number k
# of at least 1 -> k. A fraction, text, a logical or NA is an error
# (review finding S05a-013).
.resolve_k <- function(k, fn) {
  if (identical(k, "simple")) return(-1L)
  if (!.is_whole_in(k, 1, .Machine$integer.max)) {
    stop(fn, ": k is ", .show_value(k), ", but it must be \"simple\" or a ",
         "single whole number from 1 to 2147483647.", call. = FALSE)
  }
  as.integer(k)
}

# One of a fixed set of option names. Returns its position in `choices`.
# switch() and match.arg() are not used for this: given a number, switch()
# picks the option at that position, so distance_type = 2 used to mean
# "manhattan" (review finding S05a-013).
.check_choice <- function(x, arg, fn, choices) {
  i <- if (is.character(x) && length(x) == 1L && !is.na(x)) {
    match(x, choices)
  } else {
    NA_integer_
  }
  if (is.na(i)) {
    shown <- if (is.character(x) && length(x) == 1L && !is.na(x)) {
      paste0("'", x, "'")
    } else {
      .show_value(x)
    }
    stop(fn, ": unknown ", arg, " ", shown, ". Choose one of: ",
         paste(choices, collapse = ", "), ".", call. = FALSE)
  }
  i
}

# Resolve a tie-break string to the integer code expected by the C API.
# The sentence is the same in the Python binding (_voting_rules._resolve_tb).
.resolve_tie_break <- function(tie_break) {
  ok <- is.character(tie_break) && length(tie_break) == 1L && !is.na(tie_break)
  if (ok && tie_break == "random") return(0L)
  if (ok && tie_break == "smallest_index") return(1L)
  stop("tie_break is ", .show_value(tie_break), ", but it must be ",
       "\"smallest_index\" or \"random\".", call. = FALSE)
}

# An object of one of the package's classes, passed where `arg` belongs. The
# sentences are the same in the Python binding (_checks.check_object).
.check_object <- function(x, class_name, arg, hint) {
  if (!inherits(x, class_name)) {
    stop(arg, " must be a ", class_name, " object, but got ",
         .describe_value(x), ". ", hint, call. = FALSE)
  }
  invisible(NULL)
}

# Safely extract the raw EXTPTR from a StreamManager R6 object.
.sm_ptr <- function(mgr) {
  .check_object(mgr, "StreamManager", "stream_manager",
                "Create one with stream_manager(master_seed).")
  mgr$.__enclos_env__$private$ptr
}

.sm_ptr_optional <- function(mgr) {
  if (is.null(mgr)) return(NULL)
  .sm_ptr(mgr)
}

# Safely extract the raw EXTPTR from a Winset R6 object.
.ws_ptr <- function(ws) {
  .check_object(ws, "Winset", "other",
                "Create one with winset_2d().")
  ws$.__enclos_env__$private$ptr
}

# Safely extract the raw EXTPTR from a Profile R6 object.
.prof_ptr <- function(p) {
  .check_object(p, "Profile", "profile",
                "Create one with profile_build_spatial() or another profile_ function.")
  p$.__enclos_env__$private$ptr
}

.competition_trace_reason <- function(code) {
  switch(as.character(as.integer(code)),
    `0` = "max_rounds",
    `1` = "converged",
    `2` = "cycle_detected",
    `3` = "no_improvement_window",
    paste0("unknown(", code, ")")
  )
}

# ---------------------------------------------------------------------------
# Seeds, whole numbers and stream names (review package F15)
#
# R stores numbers as doubles, which hold every whole number exactly only up
# to 2^53. A seed, a skip count and the bounds of a whole-number draw are
# therefore limited to that range, in R and in Python alike, so that a value
# recorded in one language means the same in the other. The sentences below
# are the same as in python/src/socialchoicelab/_checks.py.
# ---------------------------------------------------------------------------

.SCS_MAX_WHOLE <- 9007199254740991  # 2^53 - 1

# Short text form of a value for an error message.
.show_value <- function(x) {
  s <- paste(deparse(x), collapse = "")
  if (nchar(s) > 60L) s <- paste0(substr(s, 1L, 57L), "...")
  s
}

.is_whole_in <- function(x, lo, hi) {
  is.numeric(x) && length(x) == 1L && is.finite(x) && x == floor(x) &&
    x >= lo && x <= hi
}

# A seed: one whole number from 0 to 2^53 - 1. Returns it as a double.
.check_seed <- function(x, fn, arg) {
  if (!.is_whole_in(x, 0, .SCS_MAX_WHOLE)) {
    stop(fn, ": ", arg, " is ", .show_value(x), ", but a seed must be a ",
         "single whole number from 0 to 9007199254740991 (2^53 - 1). ",
         "Pass a seed in that range, for example 42.", call. = FALSE)
  }
  as.double(x)
}

# One whole number from lo to hi. Returns it as a double.
.check_whole <- function(x, fn, arg, lo, hi) {
  if (!.is_whole_in(x, lo, hi)) {
    stop(fn, ": ", arg, " is ", .show_value(x), ", but it must be a single ",
         "whole number from ", format(lo, scientific = FALSE), " to ",
         format(hi, scientific = FALSE), ".", call. = FALSE)
  }
  as.double(x)
}

# A stream name: one non-empty string. Returns it encoded as UTF-8, so the
# same name selects the same stream whatever encoding R stored it in.
.check_stream_name <- function(x) {
  if (!is.character(x) || length(x) != 1L || is.na(x) || !nzchar(x)) {
    stop("stream_name is ", .show_value(x), ", but a stream name must be a ",
         "single non-empty string, for example \"voters\".", call. = FALSE)
  }
  enc2utf8(x)
}

# The names passed to register(): one or more non-empty strings.
.check_stream_names <- function(x) {
  if (!is.character(x) || length(x) < 1L || anyNA(x) || !all(nzchar(x))) {
    stop("stream_names is ", .show_value(x), ", but it must be one or more ",
         "non-empty strings, for example c(\"voters\", \"ties\").",
         call. = FALSE)
  }
  enc2utf8(x)
}

# ---------------------------------------------------------------------------
# Lists of 2D points (review package F17; owner answers Q38 and Q65)
#
# A list of 2D points is either a flat numeric vector x1, y1, x2, y2, ... or
# a numeric matrix with one row per point and 2 columns. Both mean the same
# points. R stores a matrix column by column, so a matrix is rearranged by
# rows here; before F17 it was read column by column and gave wrong results
# with no message. Anything else (an odd number of values, a matrix that is
# not n by 2, an array with 3 or more dimensions) is an error that states the
# shape it got. The sentences are the same as in
# python/src/socialchoicelab/_checks.py (check_points_2d).
# ---------------------------------------------------------------------------

.points_fix <- paste0(
  "Supply either a flat list of numbers x1, y1, x2, y2, ... or a matrix ",
  "with one row per point and 2 columns (x, y)."
)

# Returns the points as a flat double vector x1, y1, x2, y2, ...
.points_2d <- function(x, arg, fn) {
  if (!is.numeric(x)) {
    stop(fn, ": ", arg, " must be numeric, but got ", .describe_value(x),
         ". ", .points_fix, call. = FALSE)
  }
  d <- dim(x)
  if (!is.null(d)) {
    if (length(d) != 2L || d[2L] != 2L) {
      stop(fn, ": ", arg, " has shape ", paste(d, collapse = " x "),
           ", but a matrix of 2D points must have one row per point and 2 ",
           "columns (x, y). ", .points_fix, call. = FALSE)
    }
    return(as.double(t(x)))
  }
  # An empty list is left to the library, which names the count that must be
  # at least 1 (review package F12).
  if (length(x) %% 2L != 0L) {
    stop(fn, ": ", arg, " has ", length(x), " values, but a flat list of ",
         "2D points needs an even number (x1, y1, x2, y2, ...). ",
         .points_fix, call. = FALSE)
  }
  as.double(x)
}

# One 2D point: exactly 2 numbers. Returns them as a double vector.
.point_2d <- function(x, arg, fn) {
  if (!is.numeric(x) || length(x) != 2L) {
    stop(fn, ": ", arg, " must be one 2D point, which is exactly 2 numbers ",
         "(x, y), but got ", .describe_value(x), ". Supply for example ",
         arg, " = c(0, 0).", call. = FALSE)
  }
  as.double(x)
}

# One point in any number of dimensions: a flat numeric vector.
.check_flat_point <- function(x, arg, fn) {
  if (!is.numeric(x) || length(dim(x)) > 1L) {
    stop(fn, ": ", arg, " must be one point given as a flat list of ",
         "coordinates, but got ",
         if (length(dim(x)) > 1L) {
           paste0("an array of shape ", paste(dim(x), collapse = " x "))
         } else {
           .describe_value(x)
         },
         ". Supply one number per dimension, for example ", arg,
         " = c(0, 1).", call. = FALSE)
  }
  invisible(NULL)
}
