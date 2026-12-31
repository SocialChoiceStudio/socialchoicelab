# test_functions.R — Tests for distance, utility, level-set, convex hull,
#                   and majority-preference functions.
# Tests call the C library via the package; skip if libscs_api is unavailable.

# Pure-R data — no C calls at file-load time.
.voters <- c(-1, -1,  1, -1,  1,  1)
.alts   <- c( 0,  0,  2,  0, -2,  0)

# ---------------------------------------------------------------------------
# scs_version
# ---------------------------------------------------------------------------

test_that("scs_version returns named integer list", {
  skip_without_lib()
  v <- scs_version()
  expect_type(v, "list")
  expect_named(v, c("major", "minor", "patch"))
  expect_true(all(sapply(v, is.integer) | sapply(v, is.double)))
  expect_true(all(unlist(v) >= 0))
})

# ---------------------------------------------------------------------------
# calculate_distance
# ---------------------------------------------------------------------------

test_that("calculate_distance returns 0 for identical points", {
  skip_without_lib()
  expect_equal(calculate_distance(c(0, 0), c(0, 0)), 0.0)
})

test_that("calculate_distance returns 5 for Euclidean (3,4) triangle", {
  skip_without_lib()
  expect_equal(calculate_distance(c(0, 0), c(3, 4)), 5.0, tolerance = 1e-10)
})

test_that("calculate_distance returns correct Manhattan distance", {
  skip_without_lib()
  d <- calculate_distance(c(0, 0), c(3, 4), make_dist_config("manhattan"))
  expect_equal(d, 7.0, tolerance = 1e-10)
})

test_that("calculate_distance is non-negative", {
  skip_without_lib()
  d <- calculate_distance(c(1, 2), c(-1, -3))
  expect_gte(d, 0.0)
})

# ---------------------------------------------------------------------------
# distance_to_utility
# ---------------------------------------------------------------------------

test_that("distance_to_utility at 0 is 0 under the default loss", {
  skip_without_lib()
  expect_equal(distance_to_utility(0), 0.0, tolerance = 1e-10)
})

test_that("distance_to_utility uses quadratic loss when no loss is given", {
  # The same expectation is in python/tests/test_b5.py (Q62, F28).
  skip_without_lib()
  expect_equal(distance_to_utility(2), -4.0, tolerance = 1e-12)
  expect_equal(distance_to_utility(2),
               distance_to_utility(2, make_loss_config("quadratic")))
  expect_equal(distance_to_utility(2, make_loss_config("linear")), -2.0,
               tolerance = 1e-12)
})

test_that("distance_to_utility is non-increasing", {
  skip_without_lib()
  u0 <- distance_to_utility(0)
  u1 <- distance_to_utility(1)
  u2 <- distance_to_utility(2)
  expect_gte(u0, u1)
  expect_gte(u1, u2)
})

# ---------------------------------------------------------------------------
# normalize_utility
# ---------------------------------------------------------------------------

test_that("normalize_utility returns 1 at distance 0", {
  skip_without_lib()
  u0 <- distance_to_utility(0)
  expect_equal(normalize_utility(u0, max_distance = 5), 1.0, tolerance = 1e-10)
})

test_that("normalize_utility returns value in [0, 1]", {
  skip_without_lib()
  u <- distance_to_utility(2)
  n <- normalize_utility(u, max_distance = 5)
  expect_gte(n, 0.0)
  expect_lte(n, 1.0)
})

# ---------------------------------------------------------------------------
# level_set_1d
# ---------------------------------------------------------------------------

test_that("level_set_1d returns a numeric vector of length 0 to 2", {
  skip_without_lib()
  pts <- level_set_1d(ideal = 0, weight = 1, utility_level = -1)
  expect_type(pts, "double")
  expect_true(length(pts) %in% 0:2)
})

# Fix package F09: a bad loss setting is an error, not an empty result.
test_that("level_set_1d gives an error for a bad loss setting", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear", sensitivity = -1)
  expect_error(
    level_set_1d(ideal = 0, weight = 1, utility_level = -1, lc),
    "level_set_1d: sensitivity is -1, but linear loss needs a sensitivity that is finite and greater than 0.",
    fixed = TRUE
  )
  # A level no point has is still an empty result.
  expect_length(level_set_1d(ideal = 0, weight = 1, utility_level = 1), 0L)
})

# ---------------------------------------------------------------------------
# ic_interval_1d
# ---------------------------------------------------------------------------

test_that("ic_interval_1d matches three-call path", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear", sensitivity = 1)
  dc <- make_dist_config(salience_weights = 1)
  ideal <- 0.5
  ref <- 1.2
  p1 <- ic_interval_1d(ideal, ref, lc, dc)
  d <- calculate_distance(ideal, ref, dc)
  ul <- distance_to_utility(d, lc)
  p3 <- level_set_1d(ideal, weight = 1, utility_level = ul, lc)
  expect_equal(as.numeric(p1), as.numeric(p3), tolerance = 1e-12)
})

# ---------------------------------------------------------------------------
# level_set_2d
# ---------------------------------------------------------------------------

test_that("level_set_2d returns a named list with expected elements", {
  skip_without_lib()
  ls <- level_set_2d(ideal_x = 0, ideal_y = 0, utility_level = -1)
  expect_type(ls, "list")
  expect_true(all(c("type", "center_x", "center_y", "param0") %in% names(ls)))
  expect_true(ls$type %in% c("circle", "ellipse", "superellipse", "polygon"))
})

# ---------------------------------------------------------------------------
# level_set_to_polygon
# ---------------------------------------------------------------------------

test_that("level_set_to_polygon returns a n×2 numeric matrix", {
  skip_without_lib()
  ls   <- level_set_2d(0, 0, utility_level = -1)
  poly <- level_set_to_polygon(ls, num_samples = 16L)
  expect_true(is.matrix(poly))
  expect_identical(ncol(poly), 2L)
  expect_gte(nrow(poly), 3L)
})

# Fix package F11: level_set_to_polygon checks the list it is given
# (review findings S05a-010, S05b-005, S03a-003, S03a-011).

f11_polygon <- function() {
  level_set_2d(3, 4, -1, make_loss_config(loss_type = "linear"),
               make_dist_config(distance_type = "manhattan", salience_weights = c(1, 1)))
}
f11_circle <- function() {
  level_set_2d(0, 0, -1, make_loss_config(loss_type = "linear"))
}
f11_superellipse <- function(p) {
  ls <- f11_circle()
  ls$type <- "superellipse"
  ls$param1 <- 1
  ls$exponent_p <- p
  ls
}

test_that("a polygon level set reports the ideal point as its centre", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear")
  for (dt in c("manhattan", "chebyshev")) {
    ls <- level_set_2d(3, 4, -1, lc,
                       make_dist_config(distance_type = dt, salience_weights = c(1, 1)))
    expect_identical(ls$type, "polygon")
    expect_identical(ls$center_x, 3)
    expect_identical(ls$center_y, 4)
    expect_equal(unname(colMeans(ls$vertices)), c(3, 4), tolerance = 1e-12)
  }
})

test_that("level_set_to_polygon needs exactly 4 polygon vertices", {
  skip_without_lib()
  ls <- f11_polygon()
  expect_equal(unname(level_set_to_polygon(ls)), unname(ls$vertices))
  bad <- ls
  bad$vertices <- rbind(ls$vertices, c(9, 9), c(8, 8))
  expect_error(level_set_to_polygon(bad),
               "must be 4 rows of 2 finite numbers.*6 rows and 2 columns")
  bad$vertices <- ls$vertices[1:3, ]
  expect_error(level_set_to_polygon(bad), "3 rows and 2 columns")
  bad$vertices <- ls$vertices[0, , drop = FALSE]
  expect_error(level_set_to_polygon(bad), "0 rows and 2 columns")
  bad$vertices <- c(1, 2, 3, 4)
  expect_error(level_set_to_polygon(bad), "a numeric vector of length 4")
  bad$vertices <- ls$vertices
  bad$vertices[2, 1] <- NaN
  expect_error(level_set_to_polygon(bad), "a value that is not finite")
  bad$vertices <- matrix("a", 4, 2)
  expect_error(level_set_to_polygon(bad), "4 rows of 2 finite numbers")
  bad$vertices <- NULL
  expect_error(level_set_to_polygon(bad),
               "has no \"vertices\" \\(the 4 corner points\\)")
})

test_that("level_set_to_polygon checks the superellipse exponent", {
  skip_without_lib()
  for (p in c(0, -2, 0.999, 100.5, 5000)) {
    expect_error(level_set_to_polygon(f11_superellipse(p), 8L),
                 "\"exponent_p\" \\(the exponent\\) of level_set must be from 1 to 100")
  }
  for (p in list(NaN, Inf, NA_real_, "2", c(2, 3))) {
    expect_error(level_set_to_polygon(f11_superellipse(p), 8L),
                 "\"exponent_p\" \\(the exponent\\) of level_set must be a single finite number")
  }
  for (p in c(1, 1.5, 100)) {
    poly <- level_set_to_polygon(f11_superellipse(p), 8L)
    expect_identical(dim(poly), c(8L, 2L))
    expect_true(all(is.finite(poly)))
  }
})

test_that("level_set_to_polygon refuses a negative radius or semi-axis", {
  skip_without_lib()
  ls <- f11_circle()
  ls$param0 <- -3
  expect_error(level_set_to_polygon(ls),
               "\"param0\" \\(the radius\\) of level_set must not be negative, but got -3")
  ell <- f11_circle()
  ell$type <- "ellipse"
  ell$param1 <- -1
  expect_error(level_set_to_polygon(ell),
               "\"param1\" \\(the second semi-axis\\) of level_set must not be negative")
  ell$param1 <- 1
  ell$param0 <- -1
  expect_error(level_set_to_polygon(ell), "\"param0\" \\(the first semi-axis\\)")
})

test_that("level_set_to_polygon gives an error for a broken list", {
  skip_without_lib()
  ls <- f11_circle()
  bad <- ls
  bad$param0 <- numeric(0)  # crashed R before F11
  expect_error(level_set_to_polygon(bad),
               "must be a single finite number, but got an empty numeric vector")
  bad$param0 <- NULL
  expect_error(level_set_to_polygon(bad),
               "has no \"param0\" \\(the radius\\), which a \"circle\" level set needs. It has: type, center_x")
  expect_error(level_set_to_polygon(list(type = "circle", radius = 2)),
               "has no \"center_x\".*It has: type, radius")
  expect_error(level_set_to_polygon(list("circle", 0, 0, 1, 1, 2)),
               "level_set has no \"type\". It has: nothing")
  bad <- ls
  bad$center_x <- Inf
  expect_error(level_set_to_polygon(bad), "\"center_x\" \\(the x coordinate of the centre\\)")
  bad <- ls
  bad$type <- "square"
  expect_error(level_set_to_polygon(bad),
               "has type \"square\", but the type must be \"circle\"")
  bad$type <- c("circle", "circle")
  expect_error(level_set_to_polygon(bad), "but the type must be")
  expect_error(level_set_to_polygon("circle"),
               "level_set must be the value returned by level_set_2d\\(\\), but got \"circle\"")
  expect_error(level_set_to_polygon(NULL), "but got NULL")
  # The C glue refuses a short list from a direct call.
  expect_error(.Call("r_scs_level_set_to_polygon", list("circle", 0, 0, 1, 1, 2),
                     8L, PACKAGE = "socialchoicelab"),
               "list of 7 elements")
})

test_that("level_set_to_polygon reads a valid list by name and ignores unused elements", {
  skip_without_lib()
  ls <- f11_circle()
  want <- level_set_to_polygon(ls, 8L)
  expect_identical(level_set_to_polygon(rev(ls), 8L), want)
  whole <- ls
  whole$param0 <- 1L
  whole$center_x <- 0L
  expect_equal(level_set_to_polygon(whole, 8L), want)
  extra <- ls
  extra$param1 <- -9
  extra$exponent_p <- -2
  extra$vertices <- c(1, 2, 3)
  extra$note <- "mine"
  expect_identical(level_set_to_polygon(extra, 8L), want)
})

test_that("every level set from level_set_2d still converts, also at utility 0", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear")
  configs <- list(
    make_dist_config(distance_type = "euclidean", salience_weights = c(1, 1)),
    make_dist_config(distance_type = "euclidean", salience_weights = c(1, 2)),
    make_dist_config(distance_type = "minkowski", order_p = 3, salience_weights = c(1, 2)),
    make_dist_config(distance_type = "manhattan", salience_weights = c(1, 2)),
    make_dist_config(distance_type = "chebyshev", salience_weights = c(1, 2))
  )
  for (dc in configs) {
    for (level in c(0, -1)) {
      ls <- level_set_2d(3, 4, level, lc, dc)
      p1 <- level_set_to_polygon(ls, 16L)
      p2 <- level_set_polygon_2d(3, 4, level, lc, dc, 16L)
      expect_true(all(is.finite(p1)))
      expect_equal(p1, p2, tolerance = 1e-12)
    }
  }
})

# ---------------------------------------------------------------------------
# level_set_polygon_2d
# ---------------------------------------------------------------------------

test_that("level_set_polygon_2d matches level_set_2d + level_set_to_polygon", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear", sensitivity = 1)
  dc <- make_dist_config(distance_type = "euclidean", salience_weights = c(1, 1))
  n  <- 24L
  ul <- -0.5
  p1 <- level_set_polygon_2d(1, -0.5, ul, lc, dc, n)
  ls <- level_set_2d(1, -0.5, ul, lc, dc)
  p2 <- level_set_to_polygon(ls, n)
  expect_equal(as.numeric(p1), as.numeric(p2), tolerance = 1e-12)
})

# ---------------------------------------------------------------------------
# ic_polygon_2d
# ---------------------------------------------------------------------------

test_that("ic_polygon_2d matches four-call path", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear", sensitivity = 1)
  dc <- make_dist_config(distance_type = "euclidean", salience_weights = c(1, 1))
  n  <- 32L
  p1 <- ic_polygon_2d(1, 2, 4, 6, lc, dc, n)
  d  <- calculate_distance(c(1, 2), c(4, 6), dc)
  ul <- distance_to_utility(d, lc)
  ls <- level_set_2d(1, 2, ul, lc, dc)
  p4 <- level_set_to_polygon(ls, n)
  expect_equal(as.numeric(p1), as.numeric(p4), tolerance = 1e-12)
})

# ---------------------------------------------------------------------------
# convex_hull_2d
# ---------------------------------------------------------------------------

test_that("convex_hull_2d returns a matrix with 2 columns", {
  skip_without_lib()
  pts  <- c(0, 0, 1, 0, 1, 1, 0, 1, 0.5, 0.5)
  hull <- convex_hull_2d(pts)
  expect_true(is.matrix(hull))
  expect_identical(ncol(hull), 2L)
  expect_identical(nrow(hull), 4L)
})

# ---------------------------------------------------------------------------
# majority_prefers_2d
# ---------------------------------------------------------------------------

test_that("majority_prefers_2d returns a logical scalar", {
  skip_without_lib()
  result <- majority_prefers_2d(c(0, 0), c(5, 0), .voters)
  expect_type(result, "logical")
  expect_length(result, 1L)
})

test_that("majority_prefers_2d: clearly dominant point wins", {
  skip_without_lib()
  expect_true(majority_prefers_2d(c(0, 0), c(5, 0), .voters))
})

# ---------------------------------------------------------------------------
# pairwise_matrix_2d
# ---------------------------------------------------------------------------

test_that("pairwise_matrix_2d returns a square integer matrix", {
  skip_without_lib()
  mat <- pairwise_matrix_2d(.alts, .voters)
  expect_true(is.matrix(mat))
  expect_identical(nrow(mat), 3L)
  expect_identical(ncol(mat), 3L)
  expect_type(mat, "integer")
})

test_that("pairwise_matrix_2d has zero diagonal", {
  skip_without_lib()
  mat <- pairwise_matrix_2d(.alts, .voters)
  expect_equal(unname(diag(mat)), rep(0L, 3L))
})

test_that("pairwise_matrix_2d is antisymmetric", {
  skip_without_lib()
  mat <- pairwise_matrix_2d(.alts, .voters)
  expect_equal(mat, -t(mat))
})

test_that("pairwise_matrix_2d entries are in {-1, 0, 1}", {
  skip_without_lib()
  mat <- pairwise_matrix_2d(.alts, .voters)
  expect_true(all(mat %in% c(-1L, 0L, 1L)))
})

test_that("pairwise_matrix_2d has correct dimnames", {
  skip_without_lib()
  mat <- pairwise_matrix_2d(.alts, .voters)
  expect_identical(rownames(mat), c("alt1", "alt2", "alt3"))
  expect_identical(colnames(mat), c("alt1", "alt2", "alt3"))
})

# ---------------------------------------------------------------------------
# weighted_majority_prefers_2d
# ---------------------------------------------------------------------------

test_that("weighted_majority_prefers_2d returns logical", {
  skip_without_lib()
  result <- weighted_majority_prefers_2d(
    c(0, 0), c(5, 0), .voters, weights = c(1, 1, 1)
  )
  expect_type(result, "logical")
  expect_length(result, 1L)
})

# ---------------------------------------------------------------------------
# plot_utility_surface
# ---------------------------------------------------------------------------

test_that("plot_utility_surface returns an htmlwidget", {
  skip_without_lib()
  w <- plot_utility_surface(
    ideal_x = 1, ideal_y = 0.5,
    dist_config = make_dist_config("euclidean"),
    loss_config = make_loss_config("quadratic"),
    resolution  = 10L,
    n_levels    = 3L
  )
  expect_s3_class(w, "htmlwidget")
})

test_that("plot_utility_surface payload has expected fields", {
  skip_without_lib()
  w <- plot_utility_surface(
    ideal_x = 0, ideal_y = 0,
    resolution = 8L, n_levels = 2L
  )
  x <- w$x
  expect_true(!is.null(x$xvals))
  expect_true(!is.null(x$yvals))
  expect_true(!is.null(x$z))
  expect_length(x$xvals, 8L)
  expect_length(x$yvals, 8L)
  expect_length(x$z, 64L)
  expect_length(x$level_values, 2L)
  expect_true(x$max_u >= x$min_u)
})

test_that("plot_utility_surface peak is at ideal point", {
  skip_without_lib()
  # With Euclidean + quadratic loss the peak must be at the grid point
  # nearest the ideal — utility at ideal == max_u.
  w <- plot_utility_surface(
    ideal_x = 0, ideal_y = 0,
    xlim = c(-2, 2), ylim = c(-2, 2),
    resolution = 20L, n_levels = 3L
  )
  expect_equal(w$x$ideal_u, w$x$max_u)
})

test_that("plot_utility_surface accepts manhattan dist_config", {
  skip_without_lib()
  w <- plot_utility_surface(
    ideal_x = 0, ideal_y = 0,
    dist_config = make_dist_config("manhattan"),
    loss_config = make_loss_config("linear"),
    resolution = 8L, n_levels = 2L
  )
  expect_s3_class(w, "htmlwidget")
  expect_true(all(is.finite(w$x$z)))
})


# ---------------------------------------------------------------------------
# Fix package F09: Gaussian curves through far reference points
# ---------------------------------------------------------------------------

test_that("Gaussian ic_interval_1d works for a reference point 7 away", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "gaussian")
  dc <- make_dist_config(salience_weights = 1)
  # Before the fix this returned no points.
  expect_identical(as.numeric(ic_interval_1d(0, 7, lc, dc)), c(-7, 7))
})

test_that("Gaussian ic_polygon_2d works for a reference point 7 away", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "gaussian")
  dc <- make_dist_config(distance_type = "euclidean", salience_weights = c(1, 1))
  # Before the fix this was an error.
  poly <- ic_polygon_2d(0, 0, 7, 0, lc, dc, 64L)
  expect_equal(dim(poly), c(64L, 2L))
  expect_equal(sqrt(poly[, 1]^2 + poly[, 2]^2), rep(7, 64L), tolerance = 1e-12)
  expect_equal(unname(poly[1, ]), c(7, 0), tolerance = 1e-12)
})

# Fix package F12: a count of 0 is an error wherever at least 1 is needed
# (review finding S03b-009). Before F12 these calls returned NA, an empty
# profile or zeros.

test_that("no alternatives is an error", {
  skip_without_lib()
  v <- c(0, 0, 1, 1, 2, 0)
  none <- numeric(0)
  msg <- "n_alts must be from 1 to [0-9]+, but got 0"
  expect_error(condorcet_winner_2d(none, v), msg)
  expect_error(has_condorcet_winner_2d(none, v), msg)
  expect_error(uncovered_set_2d(none, v), msg)
  expect_error(copeland_scores_2d(none, v), msg)
  expect_error(copeland_winner_2d(none, v), msg)
  expect_error(profile_build_spatial(none, v), msg)
  expect_error(approval_scores_spatial(none, v, 1), msg)
  expect_error(approval_all_winners_spatial(none, v, 1), msg)
})

test_that("no voters is an error", {
  skip_without_lib()
  a <- c(0, 0, 1, 0, 0, 1)
  none <- numeric(0)
  msg <- "n_voters must be from 1 to [0-9]+, but got 0"
  expect_error(condorcet_winner_2d(a, none), msg)
  expect_error(has_condorcet_winner_2d(a, none), msg)
  expect_error(uncovered_set_2d(a, none), msg)
  expect_error(copeland_scores_2d(a, none), msg)
  expect_error(copeland_winner_2d(a, none), msg)
  expect_error(profile_build_spatial(a, none), msg)
  expect_error(approval_scores_spatial(a, none, 1), msg)
  expect_error(approval_all_winners_spatial(a, none, 1), msg)
  expect_error(core_2d(none), msg)
  expect_error(winset_2d(c(0, 0), none), msg)
  expect_error(majority_prefers_2d(c(0, 0), c(1, 1), none), msg)
})

# Fix package F13: an option number that names no option is an error, never a
# default (review findings S03a-002, S03c-003). The settings lists hold the
# option as a whole number, so a list edited by hand can carry any number.

test_that("a loss settings list with an unknown loss number is an error", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "linear")
  lc$loss_type <- 99L
  expect_error(distance_to_utility(2, lc),
               "loss_cfg->loss_type is 99, but it must be 0 \\(linear\\), 1 \\(quadratic\\) or 2 \\(gaussian\\)")
  lc$loss_type <- 3L  # was threshold loss, which was removed
  expect_error(distance_to_utility(2, lc), "loss_cfg->loss_type is 3, but it must be")
  expect_error(level_set_2d(0, 0, -1, lc), "loss_cfg->loss_type is 3")
})

test_that("a distance settings list with an unknown distance number is an error", {
  skip_without_lib()
  dc <- make_dist_config()
  dc$distance_type <- 77L
  lc <- make_loss_config(loss_type = "linear")
  expect_error(level_set_2d(0, 0, -1, lc, dc),
               "dist_cfg->distance_type is 77, but it must be 0 \\(euclidean\\)")
  expect_error(ic_polygon_2d(0, 0, 1, 0, lc, dc, 8L), "dist_cfg->distance_type is 77")
  expect_error(calculate_distance(c(0, 0), c(1, 1), dc), "dist_cfg->distance_type is 77")
})
