# functions.R — B3.1 (version), B3.2 (distance/loss/level-set),
#               B3.3 (convex hull, majority preference)
#
# All spatial coordinate arguments use the flat row-major convention:
#   [x0, y0, x1, y1, ...] as a plain numeric vector of length 2 * n_points.

# ---------------------------------------------------------------------------
# B3.1 — API version
# ---------------------------------------------------------------------------

#' Query the compiled C API version
#'
#' @return Named list \code{list(major, minor, patch)}.
#' @examples
#' \dontrun{
#' # Requires libscs_api to be built. See the package README.
#' scs_version()
#' }
#' @export
scs_version <- function() {
  .Call("r_scs_api_version", NULL,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# B3.2 — Distance functions
# ---------------------------------------------------------------------------

#' Compute the distance between two n-dimensional points
#'
#' @param ideal Numeric vector of length n (ideal point coordinates).
#' @param alt Numeric vector of length n (alternative coordinates).
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension. \code{ideal} and \code{alt} must have the same number
#'   of coordinates. A configuration with salience weights must have one
#'   weight per coordinate; any other number is an error.
#' @return Scalar double.
#' @examples
#' \dontrun{
#' # Euclidean distance between origin and (3, 4) — result should be 5.
#' calculate_distance(c(0, 0), c(3, 4))
#'
#' # Manhattan distance:
#' calculate_distance(c(0, 0), c(3, 4), make_dist_config("manhattan"))
#' }
#' @export
calculate_distance <- function(ideal, alt, dist_config = NULL) {
  .check_flat_point(ideal, "ideal", "calculate_distance")
  .check_flat_point(alt, "alt", "calculate_distance")
  n_dims <- length(ideal)
  if (length(alt) != n_dims) {
    stop(
      "calculate_distance: ideal has ", n_dims, " coordinates but alt has ",
      length(alt), ". Supply two points with the same number of coordinates.",
      call. = FALSE
    )
  }
  cfg <- .dist_cfg(dist_config, n_dims)
  if (cfg$n_weights != n_dims) {
    stop(
      "calculate_distance: dist_config has ", cfg$n_weights,
      " salience weights, but the points have ", n_dims, " coordinates. ",
      "Supply one weight per coordinate, or leave salience_weights out for a ",
      "weight of 1 on every dimension.",
      call. = FALSE
    )
  }
  .Call("r_scs_calculate_distance",
        as.double(ideal), as.double(alt), cfg,
      PACKAGE = "socialchoicelab")
}

#' Convert a distance to a utility value
#'
#' @param distance Non-negative scalar distance.
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @return Scalar double (≤ 0 for the supported loss functions).
#' @examples
#' \dontrun{
#' # Quadratic loss (the default): utility at distance 0 is 0; at
#' # distance 2 it is -4.
#' distance_to_utility(0)
#' distance_to_utility(2)
#'
#' # Linear loss: utility at distance 2 is -2.
#' distance_to_utility(2, make_loss_config("linear"))
#' }
#' @export
distance_to_utility <- function(distance, loss_config = make_loss_config()) {
  .Call("r_scs_distance_to_utility", as.double(distance), loss_config,
      PACKAGE = "socialchoicelab")
}

#' Normalize a utility value to \code{[0, 1]}
#'
#' @param utility Raw utility from \code{\link{distance_to_utility}}.
#' @param max_distance Maximum possible distance (defines worst utility).
#' @param loss_config Loss configuration (must match how utility was computed).
#' @return Scalar double in \code{[0, 1]}.
#' @examples
#' \dontrun{
#' u <- distance_to_utility(1.5)
#' normalize_utility(u, max_distance = 3.0)
#' }
#' @export
normalize_utility <- function(utility, max_distance,
                               loss_config = make_loss_config()) {
  .Call("r_scs_normalize_utility",
        as.double(utility), as.double(max_distance), loss_config,
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# B3.2 — Level-set functions
# ---------------------------------------------------------------------------

#' Compute the 1D level set (indifference points)
#'
#' Returns the set of 1D points \code{x} where the utility at distance
#' \code{|x - ideal|} equals \code{utility_level}. There are 0, 1, or 2 such
#' points.
#'
#' The result is empty only when no point has that utility: a level above 0,
#' or, with Gaussian loss, a level at or below \code{-max_loss}. A loss setting
#' that is not valid (for example a sensitivity that is not greater than 0) or
#' a weight that is not greater than 0 is an error, not an empty result.
#'
#' @param ideal Ideal point coordinate (scalar).
#' @param weight Salience weight for the single dimension (> 0).
#' @param utility_level Target utility level.
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @return Numeric vector of length 0, 1, or 2.
#' @examples
#' \dontrun{
#' # Under linear loss, ideal at 0, utility -1: points at ±1.
#' level_set_1d(ideal = 0, weight = 1, utility_level = -1)
#' }
#' @export
level_set_1d <- function(ideal, weight, utility_level,
                          loss_config = make_loss_config()) {
  .Call("r_scs_level_set_1d",
        as.double(ideal), as.double(weight), as.double(utility_level),
        loss_config,
      PACKAGE = "socialchoicelab")
}

#' Compute the 1D indifference curve through a reference point
#'
#' Returns the points that are as far from the ideal as \code{reference_x} is:
#' \code{reference_x} and its mirror image about the ideal, in increasing
#' order. The curve is built from the distance itself, so it is exact for every
#' loss type and every reference point. The loss and distance settings are
#' still checked, and a setting that is not valid is an error. The distance
#' configuration must be 1D (no salience weights, or exactly one) with a weight greater
#' than 0.
#'
#' @param ideal Voter ideal coordinate (scalar).
#' @param reference_x Reference coordinate (status quo or seat).
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default). A configuration with salience weights must
#'   have exactly one weight.
#' @return Numeric vector of length 2, or of length 1 when \code{reference_x}
#'   is the ideal.
#' @export
ic_interval_1d <- function(ideal, reference_x,
                             loss_config = make_loss_config(),
                             dist_config = NULL) {
  .Call("r_scs_ic_interval_1d",
        as.double(ideal), as.double(reference_x),
        loss_config, .dist_cfg(dist_config, 1L),
        PACKAGE = "socialchoicelab")
}

#' Compute the exact 2D level set (indifference curve)
#'
#' Returns a named list describing the exact shape of the indifference curve
#' at \code{utility_level}. The shape depends on the distance and loss
#' configuration:
#' \describe{
#'   \item{circle}{Euclidean distance with equal salience weights.}
#'   \item{ellipse}{Euclidean distance with unequal weights.}
#'   \item{superellipse}{Minkowski distance with \code{1 < p < ∞}.}
#'   \item{polygon}{Manhattan or Chebyshev distance (4 vertices).}
#' }
#'
#' Pass the returned list to \code{\link{level_set_to_polygon}} to get sampled
#' vertices.
#'
#' @param ideal_x,ideal_y Ideal point coordinates.
#' @param utility_level Target utility level.
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @return Named list with elements: \code{type} (character), \code{center_x},
#'   \code{center_y} (the ideal point, for every type), \code{param0} (radius
#'   of a circle, or first semi-axis), \code{param1} (second semi-axis),
#'   \code{exponent_p} (superellipse only), \code{vertices} (4 × 2 matrix for
#'   polygons, \code{NULL} otherwise).
#' @examples
#' \dontrun{
#' # Circle centred at (1, 2) with linear loss at utility -0.5.
#' ls <- level_set_2d(ideal_x = 1, ideal_y = 2, utility_level = -0.5)
#' ls$type  # "circle"
#' ls$param0  # radius ≈ 0.5
#' }
#' @export
level_set_2d <- function(ideal_x, ideal_y, utility_level,
                          loss_config = make_loss_config(),
                          dist_config = NULL) {
  .Call("r_scs_level_set_2d",
        as.double(ideal_x), as.double(ideal_y), as.double(utility_level),
        loss_config, .dist_cfg(dist_config),
      PACKAGE = "socialchoicelab")
}

#' Sample a 2D level set as a closed polygon
#'
#' Converts the result of \code{\link{level_set_2d}} to a matrix of sampled
#' vertex coordinates. For circle / ellipse / superellipse shapes,
#' \code{num_samples} points are distributed uniformly around the curve. For
#' polygon shapes the 4 exact vertices are returned regardless of
#' \code{num_samples}.
#'
#' The list is checked before it is used. A list returned by
#' \code{\link{level_set_2d}} always passes. A list that was edited or built by
#' hand must have the elements its \code{type} needs, looked up by name:
#' \code{center_x} and \code{center_y} for every type; \code{param0} for a
#' circle; \code{param0} and \code{param1} for an ellipse; those two and
#' \code{exponent_p} (from 1 to 100) for a superellipse; \code{vertices} (a
#' 4 × 2 numeric matrix) for a polygon. Numbers must be finite, and
#' \code{param0} and \code{param1} must not be negative. Anything else is an
#' error that names the element and the value. Elements a type does not use
#' are ignored.
#'
#' @param level_set Named list returned by \code{\link{level_set_2d}}.
#' @param num_samples Integer >= 3. Number of sample points for smooth shapes.
#'   Default: 64.
#' @return Numeric matrix (n_vertices × 2) with columns \code{x} and \code{y}.
#' @examples
#' \dontrun{
#' ls   <- level_set_2d(ideal_x = 0, ideal_y = 0, utility_level = -1)
#' poly <- level_set_to_polygon(ls, num_samples = 32L)
#' plot(poly, type = "l", asp = 1)
#' }
#' @export
level_set_to_polygon <- function(level_set, num_samples = 64L) {
  level_set <- .check_level_set(level_set, "level_set_to_polygon")
  num_samples <- .check_whole(num_samples, "level_set_to_polygon", "num_samples",
                            3, .Machine$integer.max)
  .Call("r_scs_level_set_to_polygon", level_set, as.integer(num_samples),
      PACKAGE = "socialchoicelab")
}

#' Sample a 2D level set as a polygon in one call
#'
#' Compound convenience: same result as \code{\link{level_set_2d}} followed by
#' \code{\link{level_set_to_polygon}}, without passing the intermediate
#' named list across the C boundary.
#'
#' @param ideal_x,ideal_y Ideal point coordinates.
#' @param utility_level Target utility level (same as \code{\link{level_set_2d}}).
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param num_samples Integer. Sample count for smooth shapes; ignored for polygon
#'   level sets (Manhattan / Chebyshev). Default: 64.
#' @return Numeric matrix (n_pts × 2) with columns \code{x} and \code{y}.
#' @examples
#' \dontrun{
#' lc <- make_loss_config(loss_type = "linear", sensitivity = 1)
#' dc <- make_dist_config(distance_type = "euclidean", salience_weights = c(1, 1))
#' poly <- level_set_polygon_2d(1, -0.5, utility_level = -0.5, lc, dc, num_samples = 32L)
#' plot(poly, type = "l", asp = 1)
#' }
#' @export
level_set_polygon_2d <- function(ideal_x, ideal_y, utility_level,
                                    loss_config = make_loss_config(),
                                    dist_config = NULL,
                                    num_samples = 64L) {
  num_samples <- .check_whole(num_samples, "level_set_polygon_2d", "num_samples",
                            3, .Machine$integer.max)
  .Call("r_scs_level_set_polygon_2d",
        as.double(ideal_x), as.double(ideal_y), as.double(utility_level),
        loss_config, .dist_cfg(dist_config), as.integer(num_samples),
        PACKAGE = "socialchoicelab")
}

#' Compute the indifference curve through a reference point as a polygon
#'
#' The curve is the set of points at the same weighted distance from the ideal
#' as the reference point. It is built from that distance directly, so it is
#' exact for every loss type and every reference point, however far away. The
#' loss settings are still checked, and a setting that is not valid is an
#' error.
#'
#' @param ideal_x,ideal_y Voter's ideal point coordinates.
#' @param sq_x,sq_y Reference point coordinates (status quo or seat position).
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param num_samples Integer >= 3. Boundary samples for smooth shapes.
#'   Ignored for polygon shapes (exact 4 vertices). Default: 64.
#' @return Numeric matrix (n_pts x 2) with columns \code{x} and \code{y}.
#' @export
ic_polygon_2d <- function(ideal_x, ideal_y, sq_x, sq_y,
                           loss_config = make_loss_config(),
                           dist_config = NULL,
                           num_samples = 64L) {
  num_samples <- .check_whole(num_samples, "ic_polygon_2d", "num_samples",
                            3, .Machine$integer.max)
  .Call("r_scs_ic_polygon_2d",
        as.double(ideal_x), as.double(ideal_y),
        as.double(sq_x), as.double(sq_y),
        loss_config, .dist_cfg(dist_config), as.integer(num_samples),
        PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# B3.3 — Convex hull
# ---------------------------------------------------------------------------

#' Compute the 2D convex hull of a set of points
#'
#' Vertices are returned in counter-clockwise order. Under Euclidean
#' preferences the convex hull of voter ideal points is the Pareto set.
#'
#' @param points Flat numeric vector \code{[x0, y0, x1, y1, ...]} of length
#'   2 * n_points.
#'   A matrix with one row per point and 2 columns means the same.
#' @return Numeric matrix (n_hull × 2) with columns \code{x} and \code{y}.
#' @examples
#' \dontrun{
#' # 5 points; the interior point (0.5, 0.5) is not on the hull.
#' pts  <- c(0, 0, 1, 0, 1, 1, 0, 1, 0.5, 0.5)
#' hull <- convex_hull_2d(pts)
#' nrow(hull)  # 4
#' }
#' @export
convex_hull_2d <- function(points) {
  .Call("r_scs_convex_hull_2d", .points_2d(points, "points", "convex_hull_2d"),
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# B3.3 — Majority preference
# ---------------------------------------------------------------------------

#' Test whether a k-majority of voters prefer point A to point B
#'
#' Voter \code{i} strictly prefers \code{A} iff
#' \code{d(ideal_i, A) < d(ideal_i, B)}. Ties in distance contribute 0 votes.
#'
#' @param point_a Numeric vector of length 2: \code{c(x, y)} of point A.
#' @param point_b Numeric vector of length 2: \code{c(x, y)} of point B.
#' @param voter_ideals Flat numeric vector \code{[x0, y0, ...]} of voter
#'   ideal points (length = 2 * n_voters).
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param k Majority threshold: \code{"simple"} for ⌊n/2⌋ + 1, or a positive
#'   integer.
#' @return Logical scalar: \code{TRUE} if at least \code{k} voters prefer A.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)  # 3 voters
#' # A = (0,0) is closer to all 3 voters than B = (5,0).
#' majority_prefers_2d(c(0, 0), c(5, 0), voters)  # TRUE
#' }
#' @export
majority_prefers_2d <- function(point_a, point_b, voter_ideals,
                                 dist_config = NULL,
                                 k = "simple") {
  fn <- "majority_prefers_2d"
  av <- .point_2d(point_a, "point_a", fn)
  bv <- .point_2d(point_b, "point_b", fn)
  .Call("r_scs_majority_prefers_2d",
        av[1], av[2], bv[1], bv[2],
        .points_2d(voter_ideals, "voter_ideals", fn), .dist_cfg(dist_config),
        .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
}

#' Compute the n_alts × n_alts pairwise preference matrix
#'
#' Entry \code{[i, j]} is \code{1} (WIN), \code{0} (TIE), or \code{-1}
#' (LOSS) from alternative \code{i}'s perspective. The matrix is
#' anti-symmetric: \code{M[i,j] = -M[j,i]}.
#'
#' @param alts Flat numeric vector \code{[x0, y0, ...]} of alternative
#'   coordinates (length = 2 * n_alts).
#'   A matrix with one row per point and 2 columns means the same.
#' @param voter_ideals Flat numeric vector of voter ideal coordinates.
#'   A matrix with one row per point and 2 columns means the same.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param k Majority threshold.
#' @return Integer matrix (n_alts × n_alts) with row and column names
#'   \code{"alt1", "alt2", ...}.
#' @examples
#' \dontrun{
#' voters <- c(-1, -1, 1, -1, 1, 1)
#' alts   <- c(0, 0, 2, 0, -2, 0)
#' mat <- pairwise_matrix_2d(alts, voters)
#' mat["alt1", "alt2"]  # 1 (alt1 beats alt2) or -1 or 0
#' }
#' @export
pairwise_matrix_2d <- function(alts, voter_ideals,
                                dist_config = NULL,
                                k = "simple") {
  fn <- "pairwise_matrix_2d"
  alt_xy <- .points_2d(alts, "alts", fn)
  n_alts <- length(alt_xy) %/% 2L
  result <- .Call("r_scs_pairwise_matrix_2d",
                  alt_xy, .points_2d(voter_ideals, "voter_ideals", fn),
                  .dist_cfg(dist_config), .resolve_k(k, fn),
      PACKAGE = "socialchoicelab")
  alt_names <- paste0("alt", seq_len(n_alts))
  dimnames(result) <- list(alt_names, alt_names)
  result
}

#' Test whether the weighted majority prefers point A to point B
#'
#' Returns \code{TRUE} if the total weight of voters preferring A meets or
#' exceeds \code{threshold * sum(weights)}.
#'
#' @param point_a,point_b Numeric vectors of length 2: \code{c(x, y)} of each
#'   point.
#' @param voter_ideals Flat numeric vector of voter ideal coordinates.
#'   A matrix with one row per point and 2 columns means the same.
#' @param weights Positive numeric vector of voter weights, exactly one per
#'   voter. Any other length is an error.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#' @param threshold Weight fraction in \code{(0, 1]}. Use 0.5 for simple
#'   weighted majority.
#' @return Logical scalar.
#' @examples
#' \dontrun{
#' voters  <- c(-1, -1, 1, -1, 1, 1)
#' weights <- c(10, 1, 1)  # first voter has most weight
#' # A = (-0.5,-0.5) is close to voter 1; B = (2, 0) is not.
#' weighted_majority_prefers_2d(c(-0.5, -0.5), c(2, 0), voters, weights)
#' }
#' @export
weighted_majority_prefers_2d <- function(point_a, point_b, voter_ideals,
                                          weights,
                                          dist_config = NULL,
                                          threshold = 0.5) {
  fn <- "weighted_majority_prefers_2d"
  av <- .point_2d(point_a, "point_a", fn)
  bv <- .point_2d(point_b, "point_b", fn)
  vi <- .points_2d(voter_ideals, "voter_ideals", fn)
  .check_weights_length(weights, vi, fn)
  .Call("r_scs_weighted_majority_prefers_2d",
        av[1], av[2], bv[1], bv[2],
        vi, as.double(weights),
        .dist_cfg(dist_config), as.double(threshold),
      PACKAGE = "socialchoicelab")
}

# ---------------------------------------------------------------------------
# Utility surface plot
# ---------------------------------------------------------------------------

#' Plot a voter's 3D utility surface over 2D policy space
#'
#' Renders the utility function \eqn{u(x, y)} as an interactive 3D surface
#' using Three.js (WebGL). The surface peaks at \code{(ideal_x, ideal_y)} and
#' falls off according to \code{loss_config} and \code{dist_config}. Horizontal
#' slices through the surface at fixed utility levels correspond to the 2D
#' indifference curves produced by \code{\link{level_set_polygon_2d}} and
#' \code{\link{ic_polygon_2d}}.
#'
#' Drag the plot with the mouse to rotate the surface.
#'
#' @param ideal_x,ideal_y Numeric scalars: voter ideal-point coordinates.
#' @param dist_config Distance configuration from \code{\link{make_dist_config}},
#'   or \code{NULL} (default) for Euclidean distance with a weight of 1 on
#'   every dimension.
#'   salience weights, if given, must be 2.
#' @param loss_config Loss configuration from \code{\link{make_loss_config}}.
#'   The default is quadratic loss.
#' @param xlim,ylim Numeric vectors of length 2: policy-space extents.
#'   Defaults to \code{c(-3, 3)} for both axes.
#' @param resolution Integer: number of grid points per axis. Higher values
#'   produce smoother surfaces. Default \code{60L}.
#' @param n_levels Integer: number of indifference rings to draw on the
#'   surface. Default \code{5L}.
#' @param axis_labels Character vector of length 2: labels for the two policy
#'   dimensions. Default \code{c("Dimension 1", "Dimension 2")}.
#' @param title Optional character string for a plot title.
#' @param width,height Widget width and height in pixels. Defaults 700 and
#'   580, the same as in Python.
#' @return An htmlwidget object (invisible in scripts; displayed in RStudio /
#'   Shiny / \code{knitr}).
#' @examples
#' \dontrun{
#' # Euclidean distance + quadratic loss (the textbook circular-tent case)
#' plot_utility_surface(
#'   ideal_x = 1, ideal_y = 0.5,
#'   dist_config = make_dist_config("euclidean"),
#'   loss_config = make_loss_config("quadratic")
#' )
#'
#' # Manhattan distance produces a diamond-shaped tent
#' plot_utility_surface(
#'   ideal_x = 0, ideal_y = 0,
#'   dist_config = make_dist_config("manhattan"),
#'   loss_config = make_loss_config("linear"),
#'   axis_labels = c("Guns", "Butter"),
#'   title = "Voter C utility surface"
#' )
#' }
#' @export
plot_utility_surface <- function(ideal_x, ideal_y,
                                 dist_config  = NULL,
                                 loss_config  = make_loss_config(),
                                 xlim         = c(-3, 3),
                                 ylim         = c(-3, 3),
                                 resolution   = 60L,
                                 n_levels     = 5L,
                                 axis_labels  = c("Dimension 1", "Dimension 2"),
                                 title        = NULL,
                                 width        = 700L,
                                 height       = 580L) {
  stopifnot(
    is.numeric(ideal_x), length(ideal_x) == 1L,
    is.numeric(ideal_y), length(ideal_y) == 1L,
    is.numeric(xlim), length(xlim) == 2L, xlim[1L] < xlim[2L],
    is.numeric(ylim), length(ylim) == 2L, ylim[1L] < ylim[2L],
    is.integer(resolution) || is.numeric(resolution), resolution >= 4L,
    is.integer(n_levels)   || is.numeric(n_levels),   n_levels   >= 1L,
    length(axis_labels) >= 2L
  )
  resolution <- as.integer(resolution)
  n_levels   <- as.integer(n_levels)

  xvals <- seq(xlim[1L], xlim[2L], length.out = resolution)
  yvals <- seq(ylim[1L], ylim[2L], length.out = resolution)

  ideal <- c(ideal_x, ideal_y)
  z     <- numeric(resolution * resolution)
  for (i in seq_len(resolution)) {
    for (j in seq_len(resolution)) {
      alt  <- c(xvals[i], yvals[j])
      d    <- calculate_distance(ideal, alt, dist_config)
      z[(i - 1L) * resolution + j] <- distance_to_utility(d, loss_config)
    }
  }

  min_u    <- min(z)
  max_u    <- max(z)
  ideal_u  <- max_u
  urange   <- max_u - min_u
  lv       <- seq(min_u + urange / (n_levels + 1L),
                  max_u - urange / (n_levels + 1L),
                  length.out = n_levels)

  payload <- list(
    xvals        = xvals,
    yvals        = yvals,
    z            = z,
    ideal_x      = ideal_x,
    ideal_y      = ideal_y,
    ideal_u      = max_u,
    min_u        = min_u,
    max_u        = max_u,
    # I() keeps one level an array in the JSON the browser reads.
    level_values = I(lv),
    axis_labels  = c(axis_labels[1L], axis_labels[2L], "Utility"),
    title        = title
  )

  htmlwidgets::createWidget(
    name    = "utility_surface_canvas",
    x       = payload,
    width   = width,
    height  = height,
    package = "socialchoicelab"
  )
}
