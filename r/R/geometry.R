# geometry.R — B3.5: Copeland scores/winner, Condorcet winner (discrete),
#              core (continuous), uncovered set (discrete and continuous)
#              B3.6: Centrality measures (marginal median, centroid, geometric mean)
#
# All alternative index inputs and outputs are 1-based (R convention).

# Shared example fixtures (used in \dontrun{} blocks):
#   voters <- c(-1, -1, 1, -1, 1, 1)  # 3 voters at (-1,-1), (1,-1), (1,1)
#   alts   <- c(0, 0, 2, 0, -2, 0)    # alts A=(0,0), B=(2,0), C=(-2,0)

# ---------------------------------------------------------------------------
# Copeland
# ---------------------------------------------------------------------------

#' Compute Copeland scores for a set of 2D alternatives
#'
#' The Copeland score of an alternative is the number of alternatives it beats
#' minus the number that beat it (Zwicker 2016, equation 2.2).
#'
#' With \code{k = "simple"}, an alternative beats another when more voters
#' prefer it than prefer the other. A voter at the same distance from both
#' counts for neither side (Brams and Fishburn 2002).
#'
#' With a whole number \code{k}, an alternative beats another when at least
#' \code{k} voters prefer it. This is an extension of this package with no
#' published source. When \code{k} is at or below half the number of voters,
#' both alternatives of a pair can reach \code{k} voters; the pair then counts
#' as a win and a loss for each and changes neither score.
#'
#' \code{k = "simple"} and the simple-majority number typed as \code{k} (for
#' example \code{k = 5} with 8 voters) give different scores when 4 voters
#' prefer one alternative, 3 prefer the other and 1 is at the same distance
#' from both: \code{"simple"} counts a win, \code{k = 5} counts a tie.
#'
#' The ranking from \code{\link{pairwise_ranking_from_matrix}} applied to
#' \code{\link{pairwise_matrix_2d}} is the order of these scores for
#' \code{k = "simple"}.
#'
#' @param alts Flat numeric vector \code{[x0, y0, ...]} of alternative
#'   coordinates (length = 2 * n_alts).
#'   A matrix with one row per point and 2 columns means the same.
#' @param voter_ideals Flat numeric vector of voter ideal coordinates.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param k Majority threshold: \code{"simple"} or a positive integer.
#' @return Integer vector of length n_alts. Names are \code{"alt1", "alt2", ...}.
#' @references
#' Zwicker, W. S. (2016). Introduction to the theory of voting. In
#' \emph{Handbook of Computational Social Choice}, chapter 2. Cambridge
#' University Press.
#'
#' Brams, S. J. and Fishburn, P. C. (2002). Voting procedures. In
#' \emph{Handbook of Social Choice and Welfare}, volume 1, chapter 4.
#' Elsevier.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' copeland_scores_2d(alts, voters)
#' }
#' @export
copeland_scores_2d <- function(alts, voter_ideals,
                                dist_config = NULL,
                                k = "simple") {
  fn <- "copeland_scores_2d"
  alt_xy <- .points_2d(alts, "alts", fn)
  n_alts <- length(alt_xy) %/% 2L
  scores <- .Call("r_scs_copeland_scores_2d",
                  alt_xy, .points_2d(voter_ideals, "voter_ideals", fn),
                  .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
  names(scores) <- paste0("alt", seq_len(n_alts))
  scores
}

#' Find the Copeland winner in a set of 2D alternatives
#'
#' The Copeland winner is the alternative with the highest Copeland score;
#' see \code{\link{copeland_scores_2d}} for the definition of the score and
#' of \code{k}. Ties are broken by smallest alternative index (1-based).
#'
#' @inheritParams copeland_scores_2d
#' @return Integer scalar (1-based alternative index).
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' copeland_winner_2d(alts, voters)  # 1-based index of winner
#' }
#' @export
copeland_winner_2d <- function(alts, voter_ideals,
                                dist_config = NULL,
                                k = "simple") {
  fn <- "copeland_winner_2d"
  .Call("r_scs_copeland_winner_2d",
        .points_2d(alts, "alts", fn),
        .points_2d(voter_ideals, "voter_ideals", fn),
        .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# Condorcet winner (discrete alternative set)
# ---------------------------------------------------------------------------

#' Test whether a Condorcet winner exists in a finite alternative set
#'
#' A Condorcet winner beats every other alternative under a \code{k}-majority.
#'
#' @inheritParams copeland_scores_2d
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' has_condorcet_winner_2d(alts, voters)
#' }
#' @export
has_condorcet_winner_2d <- function(alts, voter_ideals,
                                     dist_config = NULL,
                                     k = "simple") {
  fn <- "has_condorcet_winner_2d"
  .Call("r_scs_has_condorcet_winner_2d",
        .points_2d(alts, "alts", fn),
        .points_2d(voter_ideals, "voter_ideals", fn),
        .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

#' Find the Condorcet winner in a finite alternative set
#'
#' @inheritParams copeland_scores_2d
#' @return Integer (1-based alternative index), or \code{NA_integer_} if no
#'   Condorcet winner exists.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' condorcet_winner_2d(alts, voters)  # NA if none, otherwise 1-based index
#' }
#' @export
condorcet_winner_2d <- function(alts, voter_ideals,
                                 dist_config = NULL,
                                 k = "simple") {
  fn <- "condorcet_winner_2d"
  .Call("r_scs_condorcet_winner_2d",
        .points_2d(alts, "alts", fn),
        .points_2d(voter_ideals, "voter_ideals", fn),
        .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# Core (continuous 2D space)
# ---------------------------------------------------------------------------

#' Compute the core in continuous 2D space
#'
#' The core is non-empty only when a Condorcet point exists in the policy
#' space. For most voter configurations the core is empty.
#'
#' @param voter_ideals Flat numeric vector of voter ideal coordinates.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param k Majority threshold.
#' @return Named list \code{list(x, y)} with the core point, or \code{NULL}
#'   when the core is empty.
#' @examples
#' \dontrun{
#' # 3 symmetric voters: core will typically be empty.
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' res <- core_2d(voters)
#' if (!is.null(res)) cat("Core at:", res$x, res$y, "\n")
#' }
#' @export
core_2d <- function(voter_ideals,
                    dist_config = NULL,
                    k = "simple") {
  res <- .Call("r_scs_core_2d",
               .points_2d(voter_ideals, "voter_ideals", "core_2d"),
               .dist_cfg(dist_config), .resolve_k(k, "core_2d"),
               PACKAGE = "socialchoicelab")
  if (!isTRUE(res$found)) return(NULL)
  list(x = res$x, y = res$y)
}

# ---------------------------------------------------------------------------
# Uncovered set
# ---------------------------------------------------------------------------

#' Compute the uncovered set over a finite alternative set
#'
#' An alternative is uncovered if no other alternative beats it both directly
#' (by majority) and transitively (Miller 1980 covering relation).
#'
#' Two alternatives at the same point are both uncovered or both covered, and
#' each is reported under its own index.
#'
#' @inheritParams copeland_scores_2d
#' @return Integer vector of 1-based alternative indices in the uncovered set,
#'   in increasing order.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' uncovered_set_2d(alts, voters)  # 1-based indices
#' }
#' @export
uncovered_set_2d <- function(alts, voter_ideals,
                              dist_config = NULL,
                              k = "simple") {
  fn <- "uncovered_set_2d"
  .Call("r_scs_uncovered_set_2d",
        .points_2d(alts, "alts", fn),
        .points_2d(voter_ideals, "voter_ideals", fn),
        .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

#' Approximate the boundary of the continuous uncovered set
#'
#' Uses a grid-based approximation. Increase \code{grid_resolution} for
#' finer boundaries at higher computation cost.
#'
#' @param voter_ideals Flat numeric vector of voter ideal coordinates.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param grid_resolution Integer. Grid resolution for the approximation.
#'   Default: 15 (the library's \code{SCS_DEFAULT_BOUNDARY_GRID_RESOLUTION}).
#' @param k Majority threshold.
#' @return Numeric matrix (n_pts × 2) with columns \code{x} and \code{y}.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' bnd <- uncovered_set_boundary_2d(voters, grid_resolution = 10L)
#' plot(bnd, type = "l", asp = 1)
#' }
#' @export
uncovered_set_boundary_2d <- function(voter_ideals,
                                       dist_config = NULL,
                                       grid_resolution = 15L,
                                       k = "simple") {
  fn <- "uncovered_set_boundary_2d"
  grid_resolution <- .check_whole(grid_resolution, fn, "grid_resolution",
                                  -.Machine$integer.max, .Machine$integer.max)
  .Call("r_scs_uncovered_set_boundary_2d",
        .points_2d(voter_ideals, "voter_ideals", fn), .dist_cfg(dist_config),
        as.integer(grid_resolution), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# Centrality measures
# ---------------------------------------------------------------------------

#' Coordinate-wise median of voter ideal points (marginal median)
#'
#' Each output coordinate is the median of the corresponding input coordinates
#' computed independently — the issue-by-issue median voter (Black 1948).
#' For an even number of voters the median is the average of the two middle
#' values. Not generally a majority-rule equilibrium in 2D.
#'
#' @param voter_ideals Flat numeric vector \code{[x0, y0, ...]} of voter ideal
#'   coordinates (length 2 * n_voters).
#'   A matrix with one row per point and 2 columns means the same.
#' @return Named list \code{list(x, y)} with the marginal median coordinates.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 0, 1)
#' marginal_median_2d(voters)  # list(x = 0, y = -1)
#' }
#' @export
marginal_median_2d <- function(voter_ideals) {
  .Call("r_scs_marginal_median_2d",
        .points_2d(voter_ideals, "voter_ideals", "marginal_median_2d"),
        PACKAGE = "socialchoicelab")
}

#' Coordinate-wise arithmetic mean (centroid) of voter ideal points
#'
#' Each output coordinate is the arithmetic mean of the corresponding input
#' coordinates (centre of mass / mean voter position). Not generally a
#' majority-rule equilibrium in 2D.
#'
#' @param voter_ideals Flat numeric vector \code{[x0, y0, ...]} of voter ideal
#'   coordinates (length 2 * n_voters).
#'   A matrix with one row per point and 2 columns means the same.
#' @return Named list \code{list(x, y)} with the centroid coordinates.
#' @examples
#' \dontrun{
#' voters <- c(-1, 0, 1, 0, 0, 1)
#' centroid_2d(voters)  # list(x = 0, y = 1/3)
#' }
#' @export
centroid_2d <- function(voter_ideals) {
  .Call("r_scs_centroid_2d",
        .points_2d(voter_ideals, "voter_ideals", "centroid_2d"),
        PACKAGE = "socialchoicelab")
}

#' Coordinate-wise geometric mean of voter ideal points
#'
#' Each output coordinate is \code{exp(mean(log(xᵢ)))}. Requires all
#' coordinates to be strictly positive; throws an error for zero or negative
#' values (e.g. NOMINATE-scale \code{[-1, 1]} data) — use
#' \code{\link{centroid_2d}} or \code{\link{marginal_median_2d}} instead.
#'
#' @param voter_ideals Flat numeric vector \code{[x0, y0, ...]} of voter ideal
#'   coordinates (length 2 * n_voters). All values must be > 0.
#'   A matrix with one row per point and 2 columns means the same.
#' @return Named list \code{list(x, y)} with the geometric mean coordinates.
#' @examples
#' \dontrun{
#' voters <- c(1, 2, 4, 8)  # two voters: (1,2) and (4,8)
#' geometric_mean_2d(voters)  # list(x = 2, y = 4)
#' }
#' @export
geometric_mean_2d <- function(voter_ideals) {
  .Call("r_scs_geometric_mean_2d",
        .points_2d(voter_ideals, "voter_ideals", "geometric_mean_2d"),
        PACKAGE = "socialchoicelab")
}
