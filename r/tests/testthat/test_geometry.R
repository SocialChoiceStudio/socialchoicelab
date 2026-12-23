# test_geometry.R — Tests for Copeland, Condorcet, core, uncovered set,
#                   and centrality measures.

.voters <- c(-1, -1,  1, -1,  1,  1)
.alts   <- c( 0,  0,  2,  0, -2,  0)

# ---------------------------------------------------------------------------
# copeland_scores_2d
# ---------------------------------------------------------------------------

test_that("copeland_scores_2d returns named integer vector of correct length", {
  skip_without_lib()
  scores <- copeland_scores_2d(.alts, .voters)
  expect_type(scores, "integer")
  expect_length(scores, 3L)
  expect_identical(names(scores), c("alt1", "alt2", "alt3"))
})

# ---------------------------------------------------------------------------
# copeland_winner_2d
# ---------------------------------------------------------------------------

test_that("copeland_winner_2d returns a 1-based integer in [1, n_alts]", {
  skip_without_lib()
  w <- copeland_winner_2d(.alts, .voters)
  expect_type(w, "integer")
  expect_length(w, 1L)
  expect_gte(w, 1L)
  expect_lte(w, 3L)
})

# ---------------------------------------------------------------------------
# has_condorcet_winner_2d
# ---------------------------------------------------------------------------

test_that("has_condorcet_winner_2d returns a logical scalar", {
  skip_without_lib()
  result <- has_condorcet_winner_2d(.alts, .voters)
  expect_type(result, "logical")
  expect_length(result, 1L)
})

# ---------------------------------------------------------------------------
# condorcet_winner_2d
# ---------------------------------------------------------------------------

test_that("condorcet_winner_2d returns 1-based integer or NA", {
  skip_without_lib()
  w <- condorcet_winner_2d(.alts, .voters)
  expect_true(is.na(w) || (is.integer(w) && w >= 1L && w <= 3L))
})

test_that("has/condorcet_winner_2d agree", {
  skip_without_lib()
  has_w <- has_condorcet_winner_2d(.alts, .voters)
  w     <- condorcet_winner_2d(.alts, .voters)
  if (has_w) {
    expect_false(is.na(w))
  } else {
    expect_true(is.na(w))
  }
})

# ---------------------------------------------------------------------------
# core_2d
# ---------------------------------------------------------------------------

test_that("core_2d returns list(x, y), or NULL when the core is empty", {
  skip_without_lib()
  # Three voters at the corners of a triangle: no core. Before F19 R
  # returned list(found = FALSE, x = NA, y = NA) and Python returned None.
  expect_null(core_2d(.voters))
  # Three voters at one point: that point is the core.
  res <- core_2d(c(0.5, -1, 0.5, -1, 0.5, -1))
  expect_named(res, c("x", "y"))
  expect_equal(res$x, 0.5)
  expect_equal(res$y, -1)
})

# ---------------------------------------------------------------------------
# uncovered_set_2d
# ---------------------------------------------------------------------------

test_that("uncovered_set_2d returns non-empty 1-based integer vector", {
  skip_without_lib()
  uc <- uncovered_set_2d(.alts, .voters)
  expect_type(uc, "integer")
  expect_gte(length(uc), 1L)
  expect_true(all(uc >= 1L & uc <= 3L))
})

test_that("uncovered_set_2d indices are a subset of alternatives", {
  skip_without_lib()
  uc <- uncovered_set_2d(.alts, .voters)
  expect_true(all(uc %in% 1:3))
})

# Review finding S03b-003: each alternative keeps its own index.
test_that("uncovered_set_2d reports two alternatives at one point separately", {
  skip_without_lib()
  voters <- c(1, 1, 1, 1.1, 1.1, 1)
  expect_identical(uncovered_set_2d(c(1, 1, 1, 1, 3, 3), voters), c(1L, 2L))
  # The same two alternatives covered by alternative 1: neither is reported.
  expect_identical(uncovered_set_2d(c(1, 1, 3, 3, 3, 3), voters), 1L)
})

test_that("uncovered_set_2d reports a winner that is not first by its index", {
  skip_without_lib()
  voters <- c(1, 1, 1, 1.1, 1.1, 1)
  expect_identical(uncovered_set_2d(c(3, 3, 5, 5, 1, 1), voters), 3L)
})

test_that("uncovered_set_2d reports every alternative of a cycle with a repeat", {
  skip_without_lib()
  alts   <- c(0, 1, 1, 0, -1, 0, 1, 0)
  voters <- c(0.3, 1, 1, -2, -1, 0.3)
  expect_identical(uncovered_set_2d(alts, voters), 1:4)
})

# ---------------------------------------------------------------------------
# uncovered_set_boundary_2d
# ---------------------------------------------------------------------------

test_that("uncovered_set_boundary_2d returns an n×2 numeric matrix", {
  skip_without_lib()
  bnd <- uncovered_set_boundary_2d(.voters, grid_resolution = 5L)
  expect_true(is.matrix(bnd))
  expect_identical(ncol(bnd), 2L)
})

# ---------------------------------------------------------------------------
# Centrality measures
# ---------------------------------------------------------------------------

# Three collinear voters at (-1,0), (0,0), (1,0): median = (0,0), centroid = (0,0).
.cv3 <- c(-1, 0,  0, 0,  1, 0)

# Two voters at (1,2) and (4,8): geometric mean x = sqrt(4)=2, y = sqrt(16)=4.
.gm2 <- c(1, 2,  4, 8)

test_that("marginal_median_2d returns a list with x and y", {
  skip_without_lib()
  res <- marginal_median_2d(.cv3)
  expect_type(res, "list")
  expect_identical(names(res), c("x", "y"))
  expect_equal(res$x, 0.0, tolerance = 1e-10)
  expect_equal(res$y, 0.0, tolerance = 1e-10)
})

test_that("marginal_median_2d even-n uses average of two middle values", {
  skip_without_lib()
  # Four voters on x-axis: -2, -1, 1, 2 → median x = (-1+1)/2 = 0
  res <- marginal_median_2d(c(-2, 0,  -1, 0,  1, 0,  2, 0))
  expect_equal(res$x, 0.0, tolerance = 1e-10)
})

test_that("marginal_median_2d errors on empty input", {
  skip_without_lib()
  expect_error(marginal_median_2d(numeric(0)))
})

test_that("centroid_2d returns the arithmetic mean", {
  skip_without_lib()
  res <- centroid_2d(.cv3)
  expect_type(res, "list")
  expect_identical(names(res), c("x", "y"))
  expect_equal(res$x, 0.0, tolerance = 1e-10)
  expect_equal(res$y, 0.0, tolerance = 1e-10)
})

test_that("centroid_2d single voter returns that voter's position", {
  skip_without_lib()
  res <- centroid_2d(c(3.5, -7.2))
  expect_equal(res$x, 3.5, tolerance = 1e-10)
  expect_equal(res$y, -7.2, tolerance = 1e-10)
})

test_that("centroid_2d errors on empty input", {
  skip_without_lib()
  expect_error(centroid_2d(numeric(0)))
})

test_that("geometric_mean_2d returns the geometric mean for positive coords", {
  skip_without_lib()
  res <- geometric_mean_2d(.gm2)
  expect_equal(res$x, 2.0, tolerance = 1e-10)
  expect_equal(res$y, 4.0, tolerance = 1e-10)
})

test_that("geometric_mean_2d errors on non-positive coordinates", {
  skip_without_lib()
  expect_error(geometric_mean_2d(.voters))  # .voters has negative coords
})

test_that("geometric_mean_2d errors on empty input", {
  skip_without_lib()
  expect_error(geometric_mean_2d(numeric(0)))
})

# ---------------------------------------------------------------------------
# Salience weights (review findings S02a-001, S02b-001, S02b-003).
# The same cases are in python/tests/test_b8.py (TestSalienceWeights).
# ---------------------------------------------------------------------------

.zero_weight_msg <- paste0(
  "winset_2d: salience_weights[0] is 0 (weights entered: 0, 1), but a 2D ",
  "shape needs every weight to be finite and > 0"
)

test_that("ic_polygon_2d with equal non-unit weights passes through sq", {
  skip_without_lib()
  lc <- make_loss_config(loss_type = "quadratic")
  for (w in c(2, 0.5)) {
    dc <- make_dist_config(salience_weights = c(w, w))
    p <- ic_polygon_2d(0, 0, 1, 0, lc, dc, 64L)
    expect_equal(as.numeric(p[1, ]), c(1, 0), tolerance = 1e-12)
    expect_equal(sqrt(p[, 1]^2 + p[, 2]^2), rep(1, nrow(p)), tolerance = 1e-9)
  }
})

test_that("winset_2d with equal non-unit weights has the right size", {
  skip_without_lib()
  for (w in c(2, 0.5)) {
    dc <- make_dist_config(salience_weights = c(w, w))
    ws <- winset_2d(c(1, 0), c(0, 0), dist_config = dc, k = 1L)
    expect_false(ws$contains(1.5, 0))
    expect_true(ws$contains(0.9, 0))
  }
})

test_that("winset_2d with a zero salience weight gives a clear error", {
  skip_without_lib()
  dc <- make_dist_config(salience_weights = c(0, 1))
  expect_error(winset_2d(c(0.3, 0.5), .voters, dist_config = dc),
               .zero_weight_msg, fixed = TRUE)
})
