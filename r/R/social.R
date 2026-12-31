# social.R — B3.8: Social rankings and social-choice properties (C7)
#             B3.9: stream_manager() convenience factory
#
# All alternative index inputs/outputs are 1-based.

# ---------------------------------------------------------------------------
# C7.1 — Rank by scores
# ---------------------------------------------------------------------------

#' Sort alternatives by descending score with tie-breaking
#'
#' Produces a full ordering of all alternatives from a numeric score vector.
#'
#' @param scores Numeric vector of scores (one per alternative, any order).
#' @param tie_break \code{"smallest_index"} (default) or \code{"random"}.
#' @param stream_manager A \code{\link{StreamManager}} object; required when
#'   \code{tie_break = "random"}.
#' @param stream_name Character. Named stream for randomness.
#' @return Integer vector of 1-based alternative indices, best (highest score)
#'   first.
#' @examples
#' \dontrun{
#' # Rank 3 alternatives by score: alt3 wins, alt1 second, alt2 last.
#' rank_by_scores(c(1.5, 0.5, 2.0))  # c(3, 1, 2)
#' }
#' @export
rank_by_scores <- function(scores,
                            tie_break      = "smallest_index",
                            stream_manager = NULL,
                            stream_name    = NULL) {
  .check_tie_break_args(tie_break, stream_manager, stream_name)
  tb  <- .resolve_tie_break(tie_break)
  mgr <- if (is.null(stream_manager)) NULL else .sm_ptr(stream_manager)
  sn  <- if (is.null(stream_name)) character(0L) else .check_stream_name(stream_name)
  .Call("r_scs_rank_by_scores", as.double(scores), tb, mgr, sn,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# C7.2 — Pairwise ranking from matrix
# ---------------------------------------------------------------------------

#' Rank alternatives by Copeland score derived from a pairwise matrix
#'
#' The Copeland score of an alternative is the number of wins in its row of
#' the matrix minus the number of losses (Zwicker 2016, equation 2.2). A tie
#' changes neither count. For the matrix from
#' \code{\link{pairwise_matrix_2d}} the ranking is the order of the scores
#' from \code{\link{copeland_scores_2d}} with \code{k = "simple"}.
#'
#' @param pairwise_matrix Square matrix (n_alts × n_alts) of pairwise results.
#'   Typically the output of \code{\link{pairwise_matrix_2d}}.
#'   Values: \code{1} = WIN, \code{0} = TIE, \code{-1} = LOSS. Any other
#'   value, a missing value, or a matrix that is not square is an error. The
#'   number of alternatives is the number of rows.
#' @param tie_break \code{"smallest_index"} or \code{"random"}.
#' @param stream_manager A \code{\link{StreamManager}} object.
#' @param stream_name Character.
#' @return Integer vector of 1-based alternative indices, best (highest
#'   Copeland score) first.
#' @references
#' Zwicker, W. S. (2016). Introduction to the theory of voting. In
#' \emph{Handbook of Computational Social Choice}, chapter 2. Cambridge
#' University Press.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' mat    <- pairwise_matrix_2d(alts, voters)
#' pairwise_ranking_from_matrix(mat)
#' }
#' @export
pairwise_ranking_from_matrix <- function(pairwise_matrix,
                                          tie_break      = "smallest_index",
                                          stream_manager = NULL,
                                          stream_name    = NULL) {
  .check_tie_break_args(tie_break, stream_manager, stream_name)
  tb  <- .resolve_tie_break(tie_break)
  mgr <- if (is.null(stream_manager)) NULL else .sm_ptr(stream_manager)
  sn  <- if (is.null(stream_name)) character(0L) else .check_stream_name(stream_name)
  fn <- "pairwise_ranking_from_matrix"
  if (!is.matrix(pairwise_matrix) || !is.numeric(pairwise_matrix) ||
      nrow(pairwise_matrix) != ncol(pairwise_matrix) || nrow(pairwise_matrix) < 1L) {
    stop(
      fn, ": pairwise_matrix must be a square numeric matrix with at least one row, ",
      "but got ",
      if (is.matrix(pairwise_matrix)) {
        paste0("a ", nrow(pairwise_matrix), " by ", ncol(pairwise_matrix), " ",
               class(pairwise_matrix[0L])[1L], " matrix")
      } else {
        .describe_value(pairwise_matrix)
      },
      ". Supply the matrix that pairwise_matrix_2d() returns.",
      call. = FALSE
    )
  }
  # Same message text as the Python binding.
  if (anyNA(pairwise_matrix) || !all(pairwise_matrix %in% c(-1, 0, 1))) {
    stop(
      fn, ": every entry of the pairwise matrix must be -1 (loss), 0 (tie) ",
      "or 1 (win), but other values were found. Supply the matrix that ",
      "pairwise_matrix_2d() returns.",
      call. = FALSE
    )
  }
  int_matrix <- pairwise_matrix
  storage.mode(int_matrix) <- "integer"
  dimnames(int_matrix) <- NULL
  .Call("r_scs_pairwise_ranking_from_matrix",
        int_matrix, tb, mgr, sn,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# C7.3 — Pareto efficiency
# ---------------------------------------------------------------------------

#' Return the Pareto set of a profile
#'
#' The Pareto set contains all alternatives not Pareto-dominated by any other
#' alternative. It is always non-empty.
#'
#' @param profile A \code{\link{Profile}} object.
#' @return Integer vector of 1-based alternative indices.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' pareto_set(prof)
#' }
#' @export
pareto_set <- function(profile) {
  .Call("r_scs_pareto_set", .prof_ptr(profile),
      PACKAGE = "socialchoicelab")
}

#' Test whether a single alternative is Pareto-efficient
#'
#' @param profile A \code{\link{Profile}} object.
#' @param alt_index Integer (1-based). The alternative to test. A value outside
#'   1 to the number of alternatives is an error.
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' is_pareto_efficient(prof, 1L)
#' }
#' @export
is_pareto_efficient <- function(profile, alt_index) {
  ptr <- .prof_ptr(profile)
  alt <- .check_alt_index(alt_index, profile$dims()$n_alts, "is_pareto_efficient")
  .Call("r_scs_is_pareto_efficient", ptr, alt - 1L,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# C7.4 — Condorcet and majority-selection predicates (profile-based)
# ---------------------------------------------------------------------------

#' Test whether the profile has a Condorcet winner
#'
#' A Condorcet winner beats every other alternative by strict majority (more
#' than half of voters).
#'
#' @param profile A \code{\link{Profile}} object.
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' has_condorcet_winner_profile(prof)
#' }
#' @export
has_condorcet_winner_profile <- function(profile) {
  .Call("r_scs_has_condorcet_winner_profile", .prof_ptr(profile),
      PACKAGE = "socialchoicelab")
}

#' Return the Condorcet winner from a profile
#'
#' @param profile A \code{\link{Profile}} object.
#' @return Integer (1-based), or \code{NA_integer_} if no Condorcet winner.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' w <- condorcet_winner_profile(prof)
#' if (!is.na(w)) cat("Condorcet winner: alt", w, "\n")
#' }
#' @export
condorcet_winner_profile <- function(profile) {
  .Call("r_scs_condorcet_winner_profile", .prof_ptr(profile),
      PACKAGE = "socialchoicelab")
}

#' Test whether an alternative is Condorcet-consistent
#'
#' Returns \code{TRUE} if either no Condorcet winner exists (vacuously
#' consistent) or the given alternative IS the Condorcet winner.
#'
#' @param profile A \code{\link{Profile}} object.
#' @param alt_index Integer (1-based). The alternative to test. A value outside
#'   1 to the number of alternatives is an error.
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' is_condorcet_consistent(prof, 1L)
#' }
#' @export
is_condorcet_consistent <- function(profile, alt_index) {
  ptr <- .prof_ptr(profile)
  alt <- .check_alt_index(alt_index, profile$dims()$n_alts, "is_condorcet_consistent")
  .Call("r_scs_is_condorcet_consistent", ptr, alt - 1L,
      PACKAGE = "socialchoicelab")
}

#' Test whether an alternative is majority-consistent
#'
#' The majority criterion says that an alternative ranked first by more than
#' half of the voters must win (Felsenthal 2012, section 3.2.1.3). If some
#' alternative is ranked first by more than half of the voters, the result is
#' \code{TRUE} only for that alternative. If no alternative is ranked first by
#' more than half of the voters, the result is \code{TRUE} for every
#' alternative. The majority criterion is weaker than Condorcet consistency:
#' every alternative for which \code{\link{is_condorcet_consistent}} is
#' \code{TRUE} also gives \code{TRUE} here.
#'
#' @references Felsenthal, D. S. (2012). Review of paradoxes afflicting
#'   procedures for electing a single candidate. In D. S. Felsenthal and
#'   M. Machover (eds.), \emph{Electoral Systems}. Springer.
#'
#' @param profile A \code{\link{Profile}} object.
#' @param alt_index Integer (1-based). The alternative to test. A value outside
#'   1 to the number of alternatives is an error.
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' prof <- profile_build_spatial(c(0, 0, 2, 0, -2, 0), c(-1, -1, 1, -1, 1, 1))
#' is_majority_consistent(prof, 1L)
#' }
#' @export
is_majority_consistent <- function(profile, alt_index) {
  ptr <- .prof_ptr(profile)
  alt <- .check_alt_index(alt_index, profile$dims()$n_alts, "is_majority_consistent")
  .Call("r_scs_is_majority_consistent", ptr, alt - 1L,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# B3.9 — StreamManager convenience factory
# ---------------------------------------------------------------------------

#' Create a StreamManager (convenience factory)
#'
#' Equivalent to \code{StreamManager$new(master_seed, stream_names)}.
#'
#' @param master_seed Master seed: a single whole number from 0 to 2^53 - 1.
#' @param stream_names Optional character vector of stream names to register
#'   immediately.
#' @return A \code{\link{StreamManager}} object.
#' @examples
#' \dontrun{
#' sm <- stream_manager(42, c("voters", "ties"))
#' sm$uniform_real("voters", 0, 1)
#' }
#' @export
stream_manager <- function(master_seed, stream_names = NULL) {
  StreamManager$new(master_seed = master_seed, stream_names = stream_names)
}
