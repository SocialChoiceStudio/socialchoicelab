#' Profile: an ordinal preference profile
#'
#' Wraps the \code{SCS_Profile} C handle. Create profiles via the factory
#' functions (\code{\link{profile_build_spatial}},
#' \code{\link{profile_from_utility_matrix}}, etc.) rather than
#' \code{Profile$new()} directly.
#'
#' @examples
#' \dontrun{
#' alts   <- c(0, 0, 2, 0, -2, 0)   # 3 alternatives in 2D
#' voters <- c(-1, -1, 1, -1, 1, 1) # 3 voters
#' prof   <- profile_build_spatial(alts, voters)
#' prof$dims()        # list(n_voters = 3, n_alts = 3)
#' prof$get_ranking(1L)  # ranking of voter 1 (1-based)
#' prof$export()      # full 3×3 ranking matrix
#' }
#' @export
Profile <- R6::R6Class(
  "Profile",
  # R6's built-in clone() would share the C handle with the original; use
  # copy() (review note in stage 5b; F19).
  cloneable = FALSE,
  private = list(
    ptr = NULL,
    finalize = function() {
      .Call("r_scs_profile_destroy", private$ptr,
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

    #' @description Query profile dimensions.
    #' @return Named list \code{list(n_voters, n_alts)}.
    dims = function() {
      .Call("r_scs_profile_dims", private$ptr,
      PACKAGE = "socialchoicelab")
    },

    #' @description Get one voter's ranking as a 1-based integer vector.
    #' @param voter 1-based voter index.
    #' @return Integer vector of length n_alts. \code{result[r]} is the 1-based
    #'   alternative index at rank \code{r} (rank 1 = most preferred).
    get_ranking = function(voter) {
      d <- .Call("r_scs_profile_dims", private$ptr,
      PACKAGE = "socialchoicelab")
      voter <- as.integer(.check_whole(voter, "get_ranking", "voter", 1,
                                       d$n_voters))
      .Call("r_scs_profile_get_ranking", private$ptr, voter - 1L,
      PACKAGE = "socialchoicelab")
    },

    #' @description Export all rankings as an integer matrix.
    #' @return Integer matrix (n_voters × n_alts). Entry \code{[v, r]} is the
    #'   1-based alternative index at rank \code{r} for voter \code{v}.
    #'   Row names are \code{"voter1", "voter2", ...}; column names are
    #'   \code{"rank1", "rank2", ...}.
    export = function() {
      .Call("r_scs_profile_export_rankings", private$ptr,
      PACKAGE = "socialchoicelab")
    },

    #' @description A copy of this profile that shares nothing with the
    #'   original. (Python: \code{Profile.copy()}.)
    #' @return A new \code{Profile} object.
    copy = function() {
      Profile$new(.Call("r_scs_profile_clone", private$ptr,
      PACKAGE = "socialchoicelab"))
    }
  )
)

# ---------------------------------------------------------------------------
# Factory functions
# ---------------------------------------------------------------------------

#' Build an ordinal preference profile from a 2D spatial model
#'
#' Each voter ranks alternatives by distance: closest first, ties broken by
#' smallest alternative index.
#'
#' @param alts Numeric vector \code{[x0, y0, x1, y1, ...]} of alternative
#'   coordinates (length = 2 * n_alts).
#'   A matrix with one row per point and 2 columns means the same.
#' @param voter_ideals Numeric vector \code{[x0, y0, ...]} of voter ideal
#'   point coordinates (length = 2 * n_voters).
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @return A \code{\link{Profile}} object.
#' @examples
#' \dontrun{
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' prof   <- profile_build_spatial(alts, voters)
#' prof$dims()
#' }
#' @export
profile_build_spatial <- function(alts,
                                  voter_ideals,
                                  dist_config = NULL) {
  fn <- "profile_build_spatial"
  Profile$new(.Call("r_scs_profile_build_spatial",
                    .points_2d(alts, "alts", fn),
                    .points_2d(voter_ideals, "voter_ideals", fn),
                    .dist_cfg(dist_config),
      PACKAGE = "socialchoicelab"))
}

#' Build a profile from a utility matrix
#'
#' @param utilities Numeric matrix with one row per voter and one column per
#'   alternative (n_voters × n_alts), so that \code{utilities[v, a]} is the
#'   utility of voter \code{v} for alternative \code{a}; or a flat vector of
#'   length n_voters * n_alts that lists voter 1's utilities first, then
#'   voter 2's, and so on. Higher utility = preferred. A matrix of any other
#'   shape, or a vector of any other length, is an error.
#' @param n_voters Integer. Number of voters (at least 1).
#' @param n_alts Integer. Number of alternatives (at least 1).
#' @return A \code{\link{Profile}} object.
#' @examples
#' \dontrun{
#' # 2 voters, 3 alternatives.
#' # Voter 1 prefers: alt1 > alt2 > alt3 (utilities 3, 2, 1).
#' # Voter 2 prefers: alt3 > alt1 > alt2 (utilities 2, 1, 3).
#' u    <- matrix(c(3, 2, 1, 2, 1, 3), nrow = 2, byrow = TRUE)
#' prof <- profile_from_utility_matrix(u, n_voters = 2L, n_alts = 3L)
#' prof$export()
#' }
#' @export
profile_from_utility_matrix <- function(utilities, n_voters, n_alts) {
  fn <- "profile_from_utility_matrix"
  .check_numeric_vector(utilities, "utilities", fn)
  .check_count(n_voters, "n_voters", fn, min = 1L)
  .check_count(n_alts, "n_alts", fn, min = 1L)
  # Same message text as the Python binding.
  if (length(utilities) != n_voters * n_alts) {
    stop(
      fn, ": utilities has length ", length(utilities), " but n_voters * ",
      "n_alts = ", n_voters, " * ", n_alts, " = ",
      format(n_voters * n_alts, scientific = FALSE),
      ". Supply one utility for each voter and alternative.",
      call. = FALSE
    )
  }
  if (is.matrix(utilities)) {
    if (nrow(utilities) != n_voters || ncol(utilities) != n_alts) {
      stop(
        fn, ": utilities is a ", nrow(utilities), " by ", ncol(utilities),
        " matrix but n_voters = ", n_voters, " and n_alts = ", n_alts,
        ". Supply a matrix with one row per voter and one column per ",
        "alternative (use t() if yours is the other way round), or correct ",
        "n_voters and n_alts.",
        call. = FALSE
      )
    }
    # R stores a matrix column by column; the library reads voter by voter
    # (row by row). as.double() alone would hand over the columns
    # (review finding S05a-001).
    utilities <- t(utilities)
  }
  Profile$new(.Call("r_scs_profile_from_utility_matrix",
                    as.double(utilities),
                    as.integer(n_voters), as.integer(n_alts),
      PACKAGE = "socialchoicelab"))
}

#' Generate a profile under the impartial culture model
#'
#' Each voter's ranking is drawn independently and uniformly from all
#' \code{n_alts!} orderings (Fisher-Yates shuffle). Purely ordinal; no spatial
#' component.
#'
#' @param n_voters Integer. Number of voters.
#' @param n_alts Integer. Number of alternatives.
#' @param stream_manager A \code{\link{StreamManager}} object.
#' @param stream_name Character. Named stream to use for randomness.
#' @return A \code{\link{Profile}} object.
#' @examples
#' \dontrun{
#' sm   <- stream_manager(42, "draws")
#' prof <- profile_impartial_culture(n_voters = 50L, n_alts = 4L,
#'                                   stream_manager = sm, stream_name = "draws")
#' prof$dims()
#' }
#' @export
profile_impartial_culture <- function(n_voters, n_alts,
                                      stream_manager, stream_name) {
  fn <- "profile_impartial_culture"
  n_voters <- .check_whole(n_voters, fn, "n_voters", 1, .Machine$integer.max)
  n_alts <- .check_whole(n_alts, fn, "n_alts", 1, .Machine$integer.max)
  Profile$new(.Call("r_scs_profile_impartial_culture",
                    as.integer(n_voters), as.integer(n_alts),
                    .sm_ptr(stream_manager),
                    .check_stream_name(stream_name),
      PACKAGE = "socialchoicelab"))
}

#' Generate a spatial profile with voters drawn from a uniform 2D distribution
#'
#' Both voter ideal points and alternative positions are drawn from the uniform
#' distribution on \code{[lo, hi]^2}. Only 2D is supported.
#'
#' @param n_voters Integer. Number of voters.
#' @param n_alts Integer. Number of alternatives.
#' @param stream_manager A \code{\link{StreamManager}} object.
#' @param stream_name Character. Named stream to use for randomness.
#' @param lo Numeric. Lower bound of the uniform distribution.
#' @param hi Numeric. Upper bound of the uniform distribution (must satisfy lo < hi).
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @return A \code{\link{Profile}} object.
#' @examples
#' \dontrun{
#' sm   <- stream_manager(42, "spatial")
#' prof <- profile_uniform_spatial(n_voters = 20L, n_alts = 3L,
#'                                 stream_manager = sm, stream_name = "spatial",
#'                                 lo = -1, hi = 1)
#' prof$dims()
#' }
#' @export
profile_uniform_spatial <- function(n_voters, n_alts,
                                    stream_manager,
                                    stream_name,
                                    lo = -1.0, hi = 1.0,
                                    dist_config = NULL) {
  fn <- "profile_uniform_spatial"
  n_voters <- .check_whole(n_voters, fn, "n_voters", 1, .Machine$integer.max)
  n_alts <- .check_whole(n_alts, fn, "n_alts", 1, .Machine$integer.max)
  Profile$new(.Call("r_scs_profile_uniform_spatial",
                    as.integer(n_voters), as.integer(n_alts),
                    as.double(lo), as.double(hi),
                    .dist_cfg(dist_config),
                    .sm_ptr(stream_manager),
                    .check_stream_name(stream_name),
      PACKAGE = "socialchoicelab"))
}

#' Generate a spatial profile with voter ideals drawn from N(mean, stddev²)
#'
#' Both voter ideal points and alternative positions are drawn from the same
#' normal distribution per dimension. Only 2D is supported.
#'
#' @param n_voters Integer. Number of voters.
#' @param n_alts Integer. Number of alternatives.
#' @param stream_manager A \code{\link{StreamManager}} object.
#' @param stream_name Character. Named stream to use for randomness.
#' @param mean,stddev Numeric. Normal distribution parameters.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @return A \code{\link{Profile}} object.
#' @examples
#' \dontrun{
#' sm   <- stream_manager(99, "gaussian")
#' prof <- profile_gaussian_spatial(n_voters = 30L, n_alts = 3L,
#'                                  stream_manager = sm, stream_name = "gaussian",
#'                                  mean = 0, stddev = 1)
#' prof$dims()
#' }
#' @export
profile_gaussian_spatial <- function(n_voters, n_alts,
                                     stream_manager,
                                     stream_name,
                                     mean = 0.0, stddev = 1.0,
                                     dist_config = NULL) {
  fn <- "profile_gaussian_spatial"
  n_voters <- .check_whole(n_voters, fn, "n_voters", 1, .Machine$integer.max)
  n_alts <- .check_whole(n_alts, fn, "n_alts", 1, .Machine$integer.max)
  Profile$new(.Call("r_scs_profile_gaussian_spatial",
                    as.integer(n_voters), as.integer(n_alts),
                    as.double(mean), as.double(stddev),
                    .dist_cfg(dist_config),
                    .sm_ptr(stream_manager),
                    .check_stream_name(stream_name),
      PACKAGE = "socialchoicelab"))
}
