#' CompetitionTrace: one competition simulation trace
#'
#' Wraps the \code{SCS_CompetitionTrace} C handle. Create traces with
#' \code{\link{competition_run}}.
#'
#' @export
CompetitionTrace <- R6::R6Class(
  "CompetitionTrace",
  private = list(
    ptr = NULL,
    finalize = function() {
      .Call("r_scs_competition_trace_destroy", private$ptr,
            PACKAGE = "socialchoicelab")
    }
  ),
  public = list(
    #' @description Internal. Use \code{\link{competition_run}} instead.
    #' @param ptr External pointer returned by a C factory function.
    initialize = function(ptr) {
      private$ptr <- ptr
      invisible(self)
    },

    #' @description Return basic trace dimensions.
    #' @return Named list with \code{n_rounds}, \code{n_competitors}, and \code{n_dims}.
    dims = function() {
      .Call("r_scs_competition_trace_dims", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return the trace termination status.
    #' @return Named list with \code{terminated_early} and \code{reason}.
    termination = function() {
      out <- .Call("r_scs_competition_trace_termination", private$ptr,
                   PACKAGE = "socialchoicelab")
      out$reason <- .competition_trace_reason(out$reason)
      out
    },

    #' @description Return competitor positions for a given round.
    #' @param round_index 1-based round index.
    #' @return Numeric matrix with one row per competitor and one column per dimension.
    round_positions = function(round_index) {
      d <- self$dims()
      round <- .check_round(round_index, d$n_rounds, "round_positions")
      .Call("r_scs_competition_trace_round_positions", private$ptr, round - 1L,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final competitor positions after the last move.
    #' @return Numeric matrix with one row per competitor and one column per dimension.
    final_positions = function() {
      .Call("r_scs_competition_trace_final_positions", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return vote shares for a given round.
    #' @param round_index 1-based round index.
    #' @return Named numeric vector of vote shares by competitor.
    round_vote_shares = function(round_index) {
      d <- self$dims()
      round <- .check_round(round_index, d$n_rounds, "round_vote_shares")
      .Call("r_scs_competition_trace_round_vote_shares", private$ptr, round - 1L,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return seat shares for a given round.
    #' @param round_index 1-based round index.
    #' @return Named numeric vector of seat shares by competitor.
    round_seat_shares = function(round_index) {
      d <- self$dims()
      round <- .check_round(round_index, d$n_rounds, "round_seat_shares")
      .Call("r_scs_competition_trace_round_seat_shares", private$ptr, round - 1L,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return integer vote totals for a given round.
    #' @param round_index 1-based round index.
    #' @return Named integer vector of vote totals by competitor.
    round_vote_totals = function(round_index) {
      d <- self$dims()
      round <- .check_round(round_index, d$n_rounds, "round_vote_totals")
      .Call("r_scs_competition_trace_round_vote_totals", private$ptr, round - 1L,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return integer seat totals for a given round.
    #' @param round_index 1-based round index.
    #' @return Named integer vector of seat totals by competitor.
    round_seat_totals = function(round_index) {
      d <- self$dims()
      round <- .check_round(round_index, d$n_rounds, "round_seat_totals")
      .Call("r_scs_competition_trace_round_seat_totals", private$ptr, round - 1L,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final vote shares.
    #' @return Named numeric vector of vote shares by competitor.
    final_vote_shares = function() {
      .Call("r_scs_competition_trace_final_vote_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final seat shares.
    #' @return Named numeric vector of seat shares by competitor.
    final_seat_shares = function() {
      .Call("r_scs_competition_trace_final_seat_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return the strategy kind for each competitor.
    #' @return Character vector of strategy names (e.g. "hunter", "aggregator").
    strategy_kinds = function() {
      .Call("r_scs_competition_trace_strategy_kinds", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return the distance configuration this trace actually
    #'   ran under. Use this (rather than assuming Euclidean) before
    #'   requesting overlays in \code{\link{animate_competition_canvas}} that
    #'   are only valid for a specific metric, e.g. Voronoi candidate regions
    #'   (Euclidean only). See \code{docs/status/ROADMAP.md}, section
    #'   Non-Euclidean geometry.
    #' @return A distance-configuration list in the same shape as
    #'   \code{\link{make_dist_config}}'s return value.
    dist_config = function() {
      raw <- .Call("r_scs_competition_trace_dist_config", private$ptr,
                   PACKAGE = "socialchoicelab")
      list(
        distance_type    = raw$distance_type,
        salience_weights = raw$weights,
        order_p          = raw$order_p
      )
    }
  )
)

#' CompetitionExperiment: replicated competition runs
#'
#' Wraps the \code{SCS_CompetitionExperiment} C handle. Create experiments with
#' \code{\link{competition_run_experiment}}.
#'
#' @export
CompetitionExperiment <- R6::R6Class(
  "CompetitionExperiment",
  private = list(
    ptr = NULL,
    finalize = function() {
      .Call("r_scs_competition_experiment_destroy", private$ptr,
            PACKAGE = "socialchoicelab")
    }
  ),
  public = list(
    #' @description Internal. Use \code{\link{competition_run_experiment}} instead.
    #' @param ptr External pointer returned by a C factory function.
    initialize = function(ptr) {
      private$ptr <- ptr
      invisible(self)
    },

    #' @description Return basic experiment dimensions.
    #' @return Named list with \code{n_runs}, \code{n_competitors}, and \code{n_dims}.
    dims = function() {
      .Call("r_scs_competition_experiment_dims", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return summary statistics across experiment runs.
    #' @return Named list with summary metrics such as mean rounds and early termination rate.
    summary = function() {
      .Call("r_scs_competition_experiment_summary", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return mean final vote shares across runs.
    #' @return Named numeric vector of mean final vote shares by competitor.
    mean_final_vote_shares = function() {
      .Call("r_scs_competition_experiment_mean_final_vote_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return mean final seat shares across runs.
    #' @return Named numeric vector of mean final seat shares by competitor.
    mean_final_seat_shares = function() {
      .Call("r_scs_competition_experiment_mean_final_seat_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return the realized round count for each run.
    #' @return Integer vector of round counts.
    run_round_counts = function() {
      .Call("r_scs_competition_experiment_run_round_counts", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return the termination reason for each run.
    #' @return Character vector of termination reason labels.
    run_termination_reasons = function() {
      codes <- .Call("r_scs_competition_experiment_run_termination_reasons", private$ptr,
                     PACKAGE = "socialchoicelab")
      vapply(codes, .competition_trace_reason, character(1))
    },

    #' @description Return whether each run terminated early.
    #' @return Logical vector.
    run_terminated_early_flags = function() {
      .Call("r_scs_competition_experiment_run_terminated_early_flags", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final vote shares for each run.
    #' @return Numeric matrix with rows as runs and columns as competitors.
    run_final_vote_shares = function() {
      .Call("r_scs_competition_experiment_run_final_vote_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final seat shares for each run.
    #' @return Numeric matrix with rows as runs and columns as competitors.
    run_final_seat_shares = function() {
      .Call("r_scs_competition_experiment_run_final_seat_shares", private$ptr,
            PACKAGE = "socialchoicelab")
    },

    #' @description Return final competitor positions for each run.
    #' @return Numeric 3D array with dimensions run x competitor x dimension.
    run_final_positions = function() {
      .Call("r_scs_competition_experiment_run_final_positions", private$ptr,
            PACKAGE = "socialchoicelab")
    }
  )
)

# The 1-based round number of a trace with `n_rounds` rounds, returned as an
# integer. The sentence is the one .check_whole() gives (review package F16).
.check_round <- function(round, n_rounds, fn) {
  as.integer(.check_whole(round, fn, "round_index", 1, n_rounds))
}

# Map strategy names to the library's numbers. `kinds` is the set this
# function accepts, in the order of the numbers 0, 1, 2, ...
.competition_strategy_ints <- function(strategy_kinds, kinds, fn) {
  if (length(strategy_kinds) < 1L) {
    stop(
      fn, ": strategy_kinds is empty, so there are no competitors. Supply ",
      "one strategy kind per competitor, for example c(\"sticker\", ",
      "\"hunter\").",
      call. = FALSE
    )
  }
  ints <- match(strategy_kinds, kinds) - 1L
  if (anyNA(ints)) {
    stop(
      fn, ": unknown strategy kind '", strategy_kinds[is.na(ints)][1L], "'. ",
      "Choose from: ", paste(kinds, collapse = ", "), ".",
      call. = FALSE
    )
  }
  ints
}

# The shape rule of competition_run() and competition_run_experiment()
# (review package F16). The number of competitors is length(strategy_kinds).
# The number of dimensions follows the data: it is the number of position
# values per competitor, and must be 1 or 2. Every other vector must fit it.
# dist_config = NULL, or a dist_config without salience weights, means a
# weight of 1 on every dimension; salience weights must be exactly one per
# dimension. Returns the dist_config in the form the C glue reads.
# The sentences are the same in the Python binding
# (socialchoicelab._competition._prepare_competition_args).
# A competition input as a flat vector read item by item. A matrix has one
# row per item (competitor or voter) and is rearranged by rows, because R
# stores it column by column (owner answers Q38 and Q65). Returns the flat
# vector and the matrix shape, or NULL for the shape of a flat vector.
.competition_rows <- function(x, arg, fn) {
  .check_numeric_vector(x, arg, fn)
  d <- dim(x)
  if (is.null(d)) return(list(flat = as.double(x), dim = NULL))
  if (length(d) != 2L) {
    stop(
      fn, ": ", arg, " must be a flat vector or a 2D array with one row per ",
      "point, but got an array with ", length(d), " dimensions. Supply a ",
      "flat vector or a 2D array.",
      call. = FALSE
    )
  }
  list(flat = as.double(t(x)), dim = d)
}

# Returns the distance configuration to use and the three inputs as flat
# vectors: list(dist_config, positions, headings, voters).
.check_competition_shapes <- function(fn, competitor_positions,
                                      strategy_kinds, voter_ideals,
                                      competitor_headings, dist_config) {
  n_competitors <- length(strategy_kinds)
  pos <- .competition_rows(competitor_positions, "competitor_positions", fn)
  if (!is.null(pos$dim) && pos$dim[1L] != n_competitors) {
    stop(
      fn, ": competitor_positions has ", pos$dim[1L], " rows, but ",
      "strategy_kinds names ", n_competitors, " competitors. Supply one row ",
      "per competitor.",
      call. = FALSE
    )
  }
  competitor_positions <- pos$flat
  n_values <- length(competitor_positions)
  n_dims <- n_values %/% n_competitors
  if (n_values %% n_competitors != 0L || !(n_dims %in% c(1L, 2L))) {
    stop(
      fn, ": competitor_positions has ", n_values, " values for ",
      n_competitors, " competitors (the length of strategy_kinds), which is ",
      "not 1 or 2 coordinates per competitor. Supply 1 coordinate per ",
      "competitor for one dimension or 2 for two dimensions.",
      call. = FALSE
    )
  }
  dist_config <- .dist_cfg(dist_config, n_dims)
  n_weights <- dist_config$n_weights
  if (n_weights != n_dims) {
    stop(
      fn, ": dist_config has ", n_weights, " weights, but the positions ",
      "have ", n_dims, " dimensions (", n_values, " values for ",
      n_competitors, " competitors). Supply one weight per dimension, or ",
      "leave dist_config out to use a weight of 1 on every dimension.",
      call. = FALSE
    )
  }
  if (!is.null(competitor_headings)) {
    head <- .competition_rows(competitor_headings, "competitor_headings", fn)
    competitor_headings <- head$flat
    if (length(competitor_headings) != n_values) {
      stop(
        fn, ": competitor_headings has ", length(competitor_headings),
        " values, but ", n_competitors, " competitors in ", n_dims,
        " dimensions need ", n_values, ". Supply ", n_dims, " heading ",
        "coordinates per competitor, or leave competitor_headings out.",
        call. = FALSE
      )
    }
    if (!is.null(head$dim) && !all(head$dim == c(n_competitors, n_dims))) {
      stop(
        fn, ": competitor_headings has ", head$dim[1L], " rows and ",
        head$dim[2L], " columns, but ", n_competitors, " competitors in ",
        n_dims, " dimensions need ", n_competitors, " rows and ", n_dims,
        " columns. Supply one row per competitor.",
        call. = FALSE
      )
    }
  }
  voters <- .competition_rows(voter_ideals, "voter_ideals", fn)
  if (!is.null(voters$dim) && voters$dim[1L] >= 1L &&
        voters$dim[2L] != n_dims) {
    stop(
      fn, ": voter_ideals has ", voters$dim[2L], " columns, but the ",
      "positions have ", n_dims, " dimensions. Supply ", n_dims,
      " coordinates per voter.",
      call. = FALSE
    )
  }
  voter_ideals <- voters$flat
  if (length(voter_ideals) < n_dims || length(voter_ideals) %% n_dims != 0L) {
    stop(
      fn, ": voter_ideals has ", length(voter_ideals), " values, which is ",
      "not a whole number of voters (at least one) in ", n_dims,
      " dimensions. Supply ", n_dims, " coordinates per voter.",
      call. = FALSE
    )
  }
  list(
    dist_config = dist_config,
    positions = competitor_positions,
    headings = competitor_headings,
    voters = voter_ideals
  )
}

#' Run a spatial candidate competition simulation
#'
#' The number of competitors is \code{length(strategy_kinds)}. The number of
#' dimensions follows the data: it is the number of values in
#' \code{competitor_positions} per competitor, and must be 1 or 2. Every
#' other vector must fit that number of dimensions; a mismatch is an error.
#'
#' @param competitor_positions Numeric vector of length
#'   \code{n_competitors * n_dims}, row-major by competitor: one number per
#'   competitor for one dimension, or \code{x1, y1, x2, y2, ...} for two.
#'   A matrix with one row per competitor and one column per dimension means
#'   the same.
#' @param strategy_kinds Character vector. Entries are \code{"sticker"},
#'   \code{"hunter"}, \code{"aggregator"}, or \code{"predator"}. An
#'   \code{"aggregator"} moves, in one move, to the average position of the
#'   voters who currently support it (Laver 2005; Fowler and Laver 2008; Laver
#'   and Sergenti 2012, ch. 3). The step size does not apply to it. An
#'   aggregator with no supporters stays where it is.
#' @param voter_ideals Numeric vector of length \code{n_voters * n_dims}, in
#'   the same order, or a matrix with one row per voter and one column per
#'   dimension. The output of \code{\link{draw_voters}} can be passed as it
#'   is.
#' @param competitor_headings Optional numeric vector of the same length as
#'   \code{competitor_positions} (or a matrix of the same shape), or
#'   \code{NULL}.
#' @param dist_config Distance configuration from
#'   \code{\link{make_dist_config}}, or \code{NULL} (the default) for
#'   Euclidean distance with a weight of 1 on every dimension. A
#'   configuration without salience weights follows the data. Salience
#'   weights must be exactly one per dimension of the data.
#' @param engine_config Competition engine configuration from
#'   \code{\link{make_competition_engine_config}}.
#' @param stream_manager Optional \code{\link{StreamManager}} for stochastic
#'   strategies and step policies.
#' @return A \code{\link{CompetitionTrace}} object.
#' @export
competition_run <- function(competitor_positions,
                            strategy_kinds,
                            voter_ideals,
                            competitor_headings = NULL,
                            dist_config = NULL,
                            engine_config = make_competition_engine_config(),
                            stream_manager = NULL) {
  strategy_ints <- .competition_strategy_ints(
    strategy_kinds,
    c("sticker", "hunter", "aggregator", "predator", "hunter_sticker"),
    "competition_run"
  )
  shapes <- .check_competition_shapes(
    "competition_run", competitor_positions, strategy_kinds, voter_ideals,
    competitor_headings, dist_config
  )
  CompetitionTrace$new(.Call(
    "r_scs_competition_run",
    shapes$positions,
    shapes$headings,
    as.integer(strategy_ints),
    shapes$voters,
    shapes$dist_config,
    engine_config,
    .sm_ptr_optional(stream_manager),
    PACKAGE = "socialchoicelab"
  ))
}

#' Run replicated competition simulations
#'
#' @param competitor_positions,strategy_kinds,voter_ideals,competitor_headings
#'   See \code{\link{competition_run}}.
#' @param dist_config,engine_config See \code{\link{competition_run}}.
#'   \code{strategy_kinds} may not contain \code{"hunter_sticker"} here.
#' @param master_seed Seed used to derive per-run seeds: a single whole
#'   number from 0 to 2^53 - 1.
#' @param num_runs Number of replications: a single whole number of at
#'   least 1.
#' @return A \code{\link{CompetitionExperiment}} object.
#' @export
competition_run_experiment <- function(
    competitor_positions,
    strategy_kinds,
    voter_ideals,
    competitor_headings = NULL,
    dist_config = NULL,
    engine_config = make_competition_engine_config(),
    master_seed = 1,
    num_runs = 10L) {
  strategy_ints <- .competition_strategy_ints(
    strategy_kinds, c("sticker", "hunter", "aggregator", "predator"),
    "competition_run_experiment"
  )
  shapes <- .check_competition_shapes(
    "competition_run_experiment", competitor_positions, strategy_kinds,
    voter_ideals, competitor_headings, dist_config
  )
  num_runs <- .check_whole(num_runs, "competition_run_experiment", "num_runs",
                           1, .Machine$integer.max)
  CompetitionExperiment$new(.Call(
    "r_scs_competition_run_experiment",
    shapes$positions,
    shapes$headings,
    as.integer(strategy_ints),
    shapes$voters,
    shapes$dist_config,
    engine_config,
    .check_seed(master_seed, "competition_run_experiment", "master_seed"),
    num_runs,
    PACKAGE = "socialchoicelab"
  ))
}
