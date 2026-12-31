# test_config.R — Tests for make_dist_config() and make_loss_config().
# These are pure-R functions; no C library required.

test_that("make_dist_config returns correct structure for defaults", {
  cfg <- make_dist_config()
  expect_type(cfg, "list")
  expect_named(cfg, c("distance_type", "salience_weights", "order_p"))
  expect_identical(cfg$distance_type, 0L)   # euclidean
  # No salience weights: a weight of 1 on every dimension of the data.
  expect_null(cfg$salience_weights)
  expect_equal(cfg$order_p, 2.0)
})

test_that("make_dist_config encodes distance types correctly", {
  expect_identical(make_dist_config("euclidean")$distance_type,  0L)
  expect_identical(make_dist_config("manhattan")$distance_type,  1L)
  expect_identical(make_dist_config("chebyshev")$distance_type,  2L)
  expect_identical(make_dist_config("minkowski")$distance_type,  3L)
})

test_that("make_dist_config rejects unknown distance_type", {
  expect_error(make_dist_config("cosine"), "unknown distance_type")
})

test_that("make_dist_config respects custom weights", {
  cfg <- make_dist_config(salience_weights = c(2.0, 0.5))
  expect_equal(cfg$salience_weights, c(2.0, 0.5))
})

test_that("make_dist_config has no n_dims: a default configuration follows the data", {
  # Before F19, make_dist_config() carried 2 weights and refused 1D and 3D
  # points. Python's DistanceConfig() always followed the data.
  expect_error(make_dist_config(n_dims = 3L), "unused argument")
  skip_without_lib()
  expect_equal(calculate_distance(1, 3), 2)
  expect_equal(calculate_distance(c(0, 0, 0), c(1, 2, 2)), 3)
  expect_equal(calculate_distance(c(0, 0, 0), c(1, 2, 2),
                                  make_dist_config("manhattan")), 5)
  expect_equal(ic_interval_1d(0, 1, dist_config = make_dist_config()), c(-1, 1))
  expect_identical(
    tryCatch(calculate_distance(c(0, 0), c(1, 1),
                                make_dist_config(salience_weights = 1)),
             error = conditionMessage),
    paste0("calculate_distance: dist_config has 1 salience weights, but the ",
           "points have 2 coordinates. Supply one weight per coordinate, or ",
           "leave salience_weights out for a weight of 1 on every dimension.")
  )
  expect_identical(
    tryCatch(calculate_distance(c(0, 0), c(1, 1), 3), error = conditionMessage),
    paste0("dist_config must be a distance configuration made with ",
           "make_dist_config(), but got 3. Build it with make_dist_config(), ",
           "or leave dist_config out for Euclidean distance with a weight of ",
           "1 on every dimension.")
  )
})

test_that("make_loss_config returns correct structure for defaults", {
  # Quadratic is the default in R and Python (owner answer to Q62, F28).
  cfg <- make_loss_config()
  expect_type(cfg, "list")
  expect_named(cfg, c("loss_type", "sensitivity", "max_loss", "steepness"))
  expect_identical(cfg$loss_type, 1L)   # quadratic
  expect_equal(cfg$sensitivity, 1.0)
})

test_that("make_loss_config encodes loss types correctly", {
  expect_identical(make_loss_config("linear")$loss_type,    0L)
  expect_identical(make_loss_config("quadratic")$loss_type, 1L)
  expect_identical(make_loss_config("gaussian")$loss_type,  2L)
})

test_that("make_loss_config no longer accepts threshold loss", {
  # Threshold loss was removed (owner decision 2026-12-21: no voting source).
  expect_error(
    make_loss_config("threshold"),
    "unknown loss_type 'threshold'. Choose one of: linear, quadratic, gaussian.",
    fixed = TRUE
  )
  expect_error(make_loss_config(threshold = 0.5), "unused argument")
})

test_that("make_loss_config rejects unknown loss_type", {
  expect_error(make_loss_config("sigmoid"), "unknown loss_type")
})

test_that("make_dist_config rejects k='bad' through resolve_k via geometry fn", {
  skip_without_lib()
  alts <- c(0, 0, 1, 0); voters <- c(0, 0, 1, 0)
  expect_error(
    copeland_scores_2d(alts, voters, k = 0L),
    paste0("copeland_scores_2d: k is 0L, but it must be \"simple\" or a ",
           "single whole number from 1 to 2147483647."),
    fixed = TRUE
  )
})

test_that("plurality_one_winner errors on tie_break='random' without stream", {
  skip_without_lib()
  prof <- profile_from_utility_matrix(c(1, 2), n_voters = 1L, n_alts = 2L)
  expect_error(
    plurality_one_winner(prof, tie_break = "random"),
    "requires both"
  )
})

test_that("plurality_one_winner errors on unknown tie_break", {
  skip_without_lib()
  prof <- profile_from_utility_matrix(c(1, 2), n_voters = 1L, n_alts = 2L)
  expect_error(
    plurality_one_winner(prof, tie_break = "median"),
    "must be"
  )
})
