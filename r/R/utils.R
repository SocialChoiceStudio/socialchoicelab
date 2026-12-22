#' @useDynLib socialchoicelab, .registration = TRUE
#' @keywords internal
"_PACKAGE"

#' Create a distance configuration
#'
#' Returns a named list understood by all C API wrappers that accept a distance
#' configuration. The list element order is fixed by contract with the C helper
#' \code{build_dist_config()} in \file{src/scs_r_helpers.h}; do not reorder.
#'
#' @param distance_type Character. One of \code{"euclidean"} (L2, default),
#'   \code{"manhattan"} (L1), \code{"chebyshev"} (L∞), or
#'   \code{"minkowski"} (general Lp).
#' @param weights Numeric vector of salience weights, one per dimension.
#'   Default: all-ones vector of length \code{n_dims}. Weights must be finite
#'   and >= 0; a weight of 0 turns that dimension off in distance-only
#'   functions. Functions that build a 2D shape (indifference curves, winsets,
#'   \code{core_2d}, uncovered-set and Heart boundaries) need every
#'   weight > 0 and give an error otherwise.
#' @param n_dims Integer. Number of dimensions; used only when \code{weights}
#'   is \code{NULL}.
#' @param order_p Numeric. Minkowski exponent p (>= 1); ignored for other
#'   distance types. Must be a single number; \code{NULL}, \code{NA} or an
#'   empty vector is an error.
#' @return A named list accepted by all functions that take a distance
#'   configuration argument.
#' @examples
#' # Euclidean (default):
#' cfg <- make_dist_config()
#'
#' # Manhattan with equal weights:
#' cfg_l1 <- make_dist_config(distance_type = "manhattan")
#'
#' # Euclidean with asymmetric salience weights:
#' cfg_w <- make_dist_config(weights = c(2.0, 1.0))
#' @export
make_dist_config <- function(distance_type = "euclidean",
                             weights       = NULL,
                             n_dims        = 2L,
                             order_p       = 2.0) {
  type_int <- switch(distance_type,
    euclidean = 0L,
    manhattan = 1L,
    chebyshev = 2L,
    minkowski = 3L,
    stop(
      "make_dist_config: unknown distance_type '", distance_type, "'. ",
      "Choose one of: euclidean, manhattan, chebyshev, minkowski."
    )
  )
  if (is.null(weights)) {
    .check_count(n_dims, "n_dims", "make_dist_config", min = 1L)
    weights <- rep(1.0, as.integer(n_dims))
  }
  if (!is.numeric(weights) || length(weights) < 1L || anyNA(weights)) {
    stop(
      "make_dist_config: weights must be a numeric vector with at least one ",
      "value (one per dimension) and no NA, but got ",
      .describe_value(weights), ". Supply for example weights = c(1, 1), or ",
      "leave weights = NULL and set n_dims.",
      call. = FALSE
    )
  }
  .check_number(order_p, "order_p", "make_dist_config")
  weights <- as.double(weights)
  # Element order matches build_dist_config() in src/scs_r_helpers.h.
  list(
    distance_type = type_int,
    weights       = weights,
    n_weights     = length(weights),
    order_p       = as.double(order_p)
  )
}

#' Create a loss function configuration
#'
#' Returns a named list understood by all C API wrappers that accept a loss
#' configuration. The element order is fixed by contract with
#' \code{build_loss_config()} in \file{src/scs_r_helpers.h}; do not reorder.
#'
#' @param loss_type Character. One of \code{"linear"} (default),
#'   \code{"quadratic"}, or \code{"gaussian"}.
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
#' # Linear loss (default):
#' cfg <- make_loss_config()
#'
#' # Quadratic (proximity-squared) loss:
#' cfg_q <- make_loss_config(loss_type = "quadratic")
#'
#' # Gaussian loss with custom parameters:
#' cfg_g <- make_loss_config(loss_type = "gaussian", max_loss = 2.0,
#'                           steepness = 0.5)
#' @export
make_loss_config <- function(loss_type   = "linear",
                             sensitivity = 1.0,
                             max_loss    = 1.0,
                             steepness   = 1.0) {
  type_int <- switch(loss_type,
    linear    = 0L,
    quadratic = 1L,
    gaussian  = 2L,
    stop(
      "make_loss_config: unknown loss_type '", loss_type, "'. ",
      "Choose one of: linear, quadratic, gaussian."
    )
  )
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
  kind_int <- switch(kind,
    fixed = 0L,
    random_uniform = 1L,
    share_delta_proportional = 2L,
    stop(
      "make_competition_step_config: unknown kind '", kind, "'. ",
      "Choose one of: fixed, random_uniform, share_delta_proportional."
    )
  )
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
  seat_rule_int <- switch(seat_rule,
    plurality_top_k = 0L,
    hare_largest_remainder = 1L,
    stop(
      "make_competition_engine_config: unknown seat_rule '", seat_rule, "'. ",
      "Choose one of: plurality_top_k, hare_largest_remainder."
    )
  )
  boundary_policy_int <- switch(boundary_policy,
    project_to_box = 0L,
    stay_put = 1L,
    reflect = 2L,
    stop(
      "make_competition_engine_config: unknown boundary_policy '",
      boundary_policy, "'. Choose one of: project_to_box, stay_put, reflect."
    )
  )
  objective_kind_int <- switch(objective_kind,
    vote_share = 0L,
    seat_share = 1L,
    stop(
      "make_competition_engine_config: unknown objective_kind '",
      objective_kind, "'. Choose one of: vote_share, seat_share."
    )
  )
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
  if (alt < 1L || alt > n_alts) {
    stop(
      fn, ": alt is ", alt, ", but the profile has ",
      n_alts, " alternatives. Enter a whole number from 1 to ", n_alts, ".",
      call. = FALSE
    )
  }
  invisible(NULL)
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
.check_weights_length <- function(weights, voter_ideals, fn) {
  .check_numeric_vector(weights, "weights", fn)
  .check_numeric_vector(voter_ideals, "voter_ideals", fn)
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

# Resolve the majority threshold argument: "simple" → -1L, integer k → k.
.resolve_k <- function(k) {
  if (identical(k, "simple")) return(-1L)
  k <- as.integer(k)
  if (length(k) != 1L || is.na(k) || k < 1L) {
    stop("k must be \"simple\" or a positive integer, not ", deparse(k), ".")
  }
  k
}

# Resolve a tie-break string to the integer code expected by the C API.
.resolve_tie_break <- function(tie_break) {
  switch(tie_break,
    random         = 0L,
    smallest_index = 1L,
    stop(
      "tie_break must be \"random\" or \"smallest_index\", not ",
      deparse(tie_break), "."
    )
  )
}

# Safely extract the raw EXTPTR from a StreamManager R6 object.
.sm_ptr <- function(mgr) {
  if (!inherits(mgr, "StreamManager")) {
    stop("Expected a StreamManager object, got ", class(mgr)[1], ".")
  }
  mgr$.__enclos_env__$private$ptr
}

.sm_ptr_optional <- function(mgr) {
  if (is.null(mgr)) return(NULL)
  .sm_ptr(mgr)
}

# Safely extract the raw EXTPTR from a Winset R6 object.
.ws_ptr <- function(ws) {
  if (!inherits(ws, "Winset")) {
    stop("Expected a Winset object, got ", class(ws)[1], ".")
  }
  ws$.__enclos_env__$private$ptr
}

# Safely extract the raw EXTPTR from a Profile R6 object.
.prof_ptr <- function(p) {
  if (!inherits(p, "Profile")) {
    stop("Expected a Profile object, got ", class(p)[1], ".")
  }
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
