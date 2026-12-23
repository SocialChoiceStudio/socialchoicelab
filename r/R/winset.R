#' Winset: a 2D majority winset region
#'
#' Wraps the \code{SCS_Winset} C handle. Create winset objects via the factory
#' functions (\code{\link{winset_2d}}, \code{\link{weighted_winset_2d}},
#' \code{\link{winset_with_veto_2d}}) rather than \code{Winset$new()} directly.
#'
#' Boolean operations (\code{$union()}, \code{$intersection()},
#' \code{$difference()}, \code{$symmetric_difference()}) return new
#' \code{Winset} objects; the inputs are never modified.
#'
#' @examples
#' \dontrun{
#' # 3 voters; status quo at origin.
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' ws <- winset_2d(c(0, 0), voters)
#' ws$is_empty()
#' ws$bbox()
#' bnd <- ws$boundary()
#' plot(bnd$xy, type = "l", asp = 1)
#' }
#' @export
Winset <- R6::R6Class(
  "Winset",
  # R6's built-in clone() would share the C handle with the original; use
  # copy() (review note in stage 5b; F19).
  cloneable = FALSE,
  private = list(
    ptr = NULL,
    finalize = function() {
      .Call("r_scs_winset_destroy", private$ptr,
            PACKAGE = "socialchoicelab")
    }
  ),
  public = list(

    #' @description Internal. Use factory functions instead.
    #' @param ptr External pointer returned by a C factory function.
    initialize = function(ptr) {
      private$ptr <- ptr
      invisible(self)
    },

    #' @description Test whether the winset is empty (no policy beats the SQ).
    #' @return Logical scalar.
    is_empty = function() {
      .Call("r_scs_winset_is_empty", private$ptr,
      PACKAGE = "socialchoicelab")
    },

    #' @description Test whether a point lies strictly inside the winset.
    #' @param x,y Point coordinates.
    #' @return Logical scalar.
    contains = function(x, y) {
      .check_number(x, "x", "contains")
      .check_number(y, "y", "contains")
      .Call("r_scs_winset_contains_point_2d", private$ptr,
            as.double(x), as.double(y),
      PACKAGE = "socialchoicelab")
    },

    #' @description Axis-aligned bounding box of the winset.
    #' @return Named list \code{list(min_x, min_y, max_x, max_y)}, or
    #'   \code{NULL} if the winset is empty.
    bbox = function() {
      .Call("r_scs_winset_bbox_2d", private$ptr,
      PACKAGE = "socialchoicelab")
    },

    #' @description Export the boundary as a matrix of sampled vertices.
    #' @return Named list with elements:
    #'   \describe{
    #'     \item{xy}{Numeric matrix (n_vertices × 2), columns \code{x} and
    #'       \code{y}.}
    #'     \item{path_starts}{Integer vector of 1-based row indices where each
    #'       boundary path starts.}
    #'     \item{path_is_hole}{Logical vector; \code{TRUE} if the path is a hole.}
    #'   }
    boundary = function() {
      .Call("r_scs_winset_boundary_2d", private$ptr,
      PACKAGE = "socialchoicelab")
    },

    #' @description A copy of this winset that shares nothing with the
    #'   original. (Python: \code{Winset.copy()}.)
    #' @return A new \code{Winset} object.
    copy = function() {
      Winset$new(.Call("r_scs_winset_clone", private$ptr,
      PACKAGE = "socialchoicelab"))
    },

    #' @description Union with another winset (this ∪ other).
    #' @param other A \code{Winset} object.
    #' @return A new \code{Winset}.
    union = function(other) {
      Winset$new(.Call("r_scs_winset_union", private$ptr, .ws_ptr(other),
      PACKAGE = "socialchoicelab"))
    },

    #' @description Intersection with another winset (this ∩ other).
    #' @param other A \code{Winset} object.
    #' @return A new \code{Winset}.
    intersection = function(other) {
      Winset$new(.Call("r_scs_winset_intersection", private$ptr, .ws_ptr(other),
      PACKAGE = "socialchoicelab"))
    },

    #' @description Set difference (this \ other).
    #' @param other A \code{Winset} object.
    #' @return A new \code{Winset}.
    difference = function(other) {
      Winset$new(.Call("r_scs_winset_difference", private$ptr, .ws_ptr(other),
      PACKAGE = "socialchoicelab"))
    },

    #' @description Symmetric difference (this △ other).
    #' @param other A \code{Winset} object.
    #' @return A new \code{Winset}.
    symmetric_difference = function(other) {
      Winset$new(.Call("r_scs_winset_symmetric_difference",
                       private$ptr, .ws_ptr(other),
      PACKAGE = "socialchoicelab"))
    }
  )
)

# ---------------------------------------------------------------------------
# Factory functions
# ---------------------------------------------------------------------------

#' Compute the 2D k-majority winset of a status quo
#'
#' Returns the set of all policy points that at least \code{k} voters prefer to
#' the status quo, under the given distance metric.
#'
#' @param status_quo Numeric vector of length 2: \code{c(x, y)}.
#' @param voter_ideals Numeric vector \code{[x0, y0, x1, y1, ...]} of length
#'   2 * n_voters.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param k Majority threshold: \code{"simple"} for ⌊n/2⌋ + 1 voters, or a
#'   positive integer.
#' @param num_samples Boundary approximation quality (>= 4). Higher values give
#'   smoother boundaries at the cost of computation. Default: 64.
#' @return A \code{\link{Winset}} object.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' ws <- winset_2d(c(0, 0), voters)
#' ws$is_empty()
#' ws$bbox()
#' }
#' @export
winset_2d <- function(status_quo,
                      voter_ideals,
                      dist_config = NULL,
                      k           = "simple",
                      num_samples = 64L) {
  fn <- "winset_2d"
  sq <- .point_2d(status_quo, "status_quo", fn)
  vi <- .points_2d(voter_ideals, "voter_ideals", fn)
  num_samples <- .check_whole(num_samples, fn, "num_samples", 4,
                            .Machine$integer.max)
  Winset$new(.Call("r_scs_winset_2d",
                   sq[1], sq[2], vi,
                   .resolve_k(k, fn),
                   as.integer(num_samples),
                   .dist_cfg(dist_config),
      PACKAGE = "socialchoicelab"))
}

#' Compute the weighted-majority 2D winset of a status quo
#'
#' Like \code{\link{winset_2d}} but with voter weights: a policy beats the
#' status quo if the total weight of its supporters meets or exceeds
#' \code{threshold * sum(weights)}.
#'
#' @param status_quo Numeric vector of length 2.
#' @param voter_ideals Numeric vector \code{[x0, y0, ...]} of length 2 * n_voters.
#'   A matrix with one row per point and 2 columns means the same.
#' @param weights Positive numeric vector of voter weights, exactly one per
#'   voter. Any other length is an error.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param threshold Weight fraction in (0, 1] required for majority. Use 0.5
#'   for simple weighted majority.
#' @param num_samples Boundary quality (>= 4). Default: 64.
#' @return A \code{\link{Winset}} object.
#' @examples
#' \dontrun{
#' voters  <- c(-1, -1, 1, -1, 1, 1)
#' weights <- c(10, 1, 1)
#' ws <- weighted_winset_2d(c(0, 0), voters, weights)
#' ws$is_empty()
#' }
#' @export
weighted_winset_2d <- function(status_quo,
                               voter_ideals,
                               weights,
                               dist_config = NULL,
                               threshold   = 0.5,
                               num_samples = 64L) {
  fn <- "weighted_winset_2d"
  sq <- .point_2d(status_quo, "status_quo", fn)
  vi <- .points_2d(voter_ideals, "voter_ideals", fn)
  .check_weights_length(weights, vi, fn)
  num_samples <- .check_whole(num_samples, fn, "num_samples", 4,
                            .Machine$integer.max)
  w  <- as.double(weights)
  Winset$new(.Call("r_scs_weighted_winset_2d",
                   sq[1], sq[2], vi, w,
                   as.double(threshold),
                   as.integer(num_samples),
                   .dist_cfg(dist_config),
      PACKAGE = "socialchoicelab"))
}

#' Compute the k-majority winset constrained by veto players
#'
#' A veto player at point \code{v} blocks any move to point \code{x} unless
#' \code{x} is strictly inside \code{v}'s preferred-to set at the status quo.
#'
#' @param status_quo Numeric vector of length 2.
#' @param voter_ideals Numeric vector \code{[x0, y0, ...]} of length 2 * n_voters.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param veto_ideals Numeric vector of veto player ideal points
#'   \code{[x0, y0, ...]}, or \code{NULL} for no veto constraint.
#'   A matrix with one row per point and 2 columns means the same.
#' @param k Majority threshold: \code{"simple"} or a positive integer.
#' @param num_samples Boundary quality (>= 4). Default: 64.
#' @return A \code{\link{Winset}} object.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' veto   <- c(0.5, 0.5)  # one veto player at (0.5, 0.5)
#' ws     <- winset_with_veto_2d(c(0, 0), voters, veto_ideals = veto)
#' ws$is_empty()
#' }
#' @export
winset_with_veto_2d <- function(status_quo,
                                voter_ideals,
                                dist_config = NULL,
                                veto_ideals = NULL,
                                k           = "simple",
                                num_samples = 64L) {
  fn   <- "winset_with_veto_2d"
  sq   <- .point_2d(status_quo, "status_quo", fn)
  vi   <- .points_2d(voter_ideals, "voter_ideals", fn)
  veto <- if (is.null(veto_ideals)) {
    double(0L)
  } else {
    .points_2d(veto_ideals, "veto_ideals", fn)
  }
  num_samples <- .check_whole(num_samples, fn, "num_samples", 4,
                            .Machine$integer.max)
  Winset$new(.Call("r_scs_winset_with_veto_2d",
                   sq[1], sq[2], vi, veto,
                   .resolve_k(k, fn),
                   as.integer(num_samples),
                   .dist_cfg(dist_config),
      PACKAGE = "socialchoicelab"))
}
