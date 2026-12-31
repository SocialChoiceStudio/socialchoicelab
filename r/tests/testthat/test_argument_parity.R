# test_argument_parity.R: R and Python take the same arguments in the same
# order (review package F19).
#
# Each test here has a twin with the same cases in
# python/tests/test_argument_parity.py. The complete list of signatures is
# checked by test_signature_table.R; these tests check what a signature
# cannot show: that a positional call means the same thing, that option names
# are spelled the same way, and that the same values come back.

.p19_v5 <- c(-1, -1, 1, -1, 1, 1, 0.2, 0.3, -0.4, 0.8)  # five voters
.p19_w5 <- c(3, 1, 1, 1, 1)
.p19_sq <- c(0.2, 0.1)
.p19_a3 <- c(0, 0, 2, 0, -2, 0)
.p19_v3 <- c(-1, -1, 1, -1, 1, 1)

.p19_err <- function(expr) {
  tryCatch({
    force(expr)
    NA_character_
  }, error = function(e) conditionMessage(e))
}

# -- argument order -----------------------------------------------------------

test_that("uncovered_set_boundary_2d takes grid_resolution before k", {
  skip_without_lib()
  # Before F19 Python read the third argument as k and R read it as
  # grid_resolution. With five voters k = 8 is an error, so a call that runs
  # proves the 8 was read as the grid resolution.
  by_position <- uncovered_set_boundary_2d(.p19_v5, NULL, 8)
  by_name <- uncovered_set_boundary_2d(.p19_v5, grid_resolution = 8)
  expect_identical(by_position, by_name)
  expect_match(.p19_err(uncovered_set_boundary_2d(.p19_v5, NULL, 15, 8)), "k")
})

test_that("the spatial profile generators take the stream before the options", {
  skip_without_lib()
  for (make in list(profile_uniform_spatial, profile_gaussian_spatial)) {
    by_position <- make(10, 3, stream_manager(5, "s"), "s")
    by_name <- make(n_voters = 10, n_alts = 3,
                    stream_manager = stream_manager(5, "s"), stream_name = "s")
    expect_identical(by_position$dims(), list(n_voters = 10L, n_alts = 3L))
    expect_identical(by_position$export(), by_name$export())
  }
  # The fifth and sixth arguments are lo and hi, or mean and stddev.
  narrow <- profile_uniform_spatial(10, 3, stream_manager(5, "s"), "s", 0, 0.5)
  named <- profile_uniform_spatial(10, 3, stream_manager(5, "s"), "s",
                                   lo = 0, hi = 0.5)
  expect_identical(narrow$export(), named$export())
})

test_that("weighted_winset_2d takes dist_config before threshold", {
  skip_without_lib()
  by_position <- weighted_winset_2d(.p19_sq, .p19_v5, .p19_w5, NULL, 0.7)$bbox()
  by_name <- weighted_winset_2d(.p19_sq, .p19_v5, .p19_w5, threshold = 0.7)$bbox()
  default <- weighted_winset_2d(.p19_sq, .p19_v5, .p19_w5)$bbox()
  expect_identical(by_position, by_name)
  expect_false(identical(by_position, default))
  # weighted_majority_prefers_2d has the same order.
  expect_identical(
    weighted_majority_prefers_2d(c(0, 0), c(5, 0), .p19_v5, .p19_w5, NULL, 0.5),
    weighted_majority_prefers_2d(c(0, 0), c(5, 0), .p19_v5, .p19_w5,
                                 threshold = 0.5)
  )
})

test_that("winset_with_veto_2d takes dist_config before veto_ideals", {
  skip_without_lib()
  by_position <- winset_with_veto_2d(.p19_sq, .p19_v5, NULL, c(0.5, 0.5))$bbox()
  by_name <- winset_with_veto_2d(.p19_sq, .p19_v5,
                                 veto_ideals = c(0.5, 0.5))$bbox()
  no_veto <- winset_with_veto_2d(.p19_sq, .p19_v5)$bbox()
  expect_identical(by_position, by_name)
  expect_false(identical(by_position, no_veto))
  expect_identical(no_veto, winset_2d(.p19_sq, .p19_v5)$bbox())
})

# -- one point is one value ---------------------------------------------------

test_that("a single point is one pair of numbers", {
  skip_without_lib()
  expect_true(majority_prefers_2d(c(0, 0), c(5, 0), .p19_v3))
  expect_true(majority_prefers_2d(point_a = c(0, 0), point_b = c(5, 0),
                                  voter_ideals = .p19_v3))
  expect_false(winset_2d(status_quo = c(0.2, 0.3),
                         voter_ideals = .p19_v3)$is_empty())
  expect_match(
    .p19_err(winset_2d(0.2, 0.3, .p19_v3)),
    "winset_2d: status_quo must be one 2D point, which is exactly 2 numbers (x, y)",
    fixed = TRUE
  )
  expect_identical(
    .p19_err(majority_prefers_2d(c(0, 0, 1), c(1, 1), .p19_v3)),
    paste0("majority_prefers_2d: point_a must be one 2D point, which is ",
           "exactly 2 numbers (x, y), but got a numeric vector of length 3. ",
           "Supply for example point_a = c(0, 0).")
  )
})

# -- names --------------------------------------------------------------------

test_that("the renamed arguments work by name", {
  skip_without_lib()
  prof <- profile_build_spatial(alts = .p19_a3, voter_ideals = .p19_v3)
  expect_identical(prof$dims(), list(n_voters = 3L, n_alts = 3L))
  expect_type(is_pareto_efficient(prof, alt_index = 1), "logical")
  expect_equal(calculate_distance(ideal = c(0, 0), alt = c(3, 4)), 5)
  expect_length(copeland_scores_2d(alts = .p19_a3, voter_ideals = .p19_v3), 3L)
  mat <- pairwise_matrix_2d(.p19_a3, .p19_v3)
  expect_length(pairwise_ranking_from_matrix(pairwise_matrix = mat), 3L)
  expect_identical(ncol(ic_polygon_2d(0, 0, 1, 0, num_samples = 16)), 2L)
  sm <- stream_manager(1, "s")
  expect_type(sm$normal("s", mean = 0, stddev = 2), "double")
  expect_type(sm$bernoulli("s", probability = 0.5), "logical")
  trace <- competition_run(c(0, 1), c("sticker", "sticker"), c(0.2, 0.5, 0.8))
  expect_identical(dim(trace$round_positions(round_index = 1)), c(2L, 1L))
  cfg <- make_dist_config("manhattan", salience_weights = c(2, 1))
  expect_equal(calculate_distance(c(0, 0), c(1, 1), cfg), 3)
})

test_that("level_set_1d needs its weight", {
  skip_without_lib()
  # R gave weight a default of 1 in front of a required argument.
  expect_error(level_set_1d(0.5, -1.5), "utility_level")
  expect_length(level_set_1d(0.5, 1, -1.5, make_loss_config("linear")), 2L)
})

# -- option names are spelled exactly ----------------------------------------

.p19_unknown <- function(where, name, value, choices) {
  paste0(where, ": unknown ", name, " '", value, "'. Choose one of: ",
         paste(choices, collapse = ", "), ".")
}

test_that("an option name in capital letters is refused", {
  skip_without_lib()
  dist <- c("euclidean", "manhattan", "chebyshev", "minkowski")
  expect_identical(
    .p19_err(make_dist_config("EUCLIDEAN")),
    .p19_unknown("make_dist_config", "distance_type", "EUCLIDEAN", dist)
  )
  expect_identical(
    .p19_err(make_dist_config("Manhattan")),
    .p19_unknown("make_dist_config", "distance_type", "Manhattan", dist)
  )
  expect_identical(
    .p19_err(make_loss_config("LINEAR")),
    .p19_unknown("make_loss_config", "loss_type", "LINEAR",
                 c("linear", "quadratic", "gaussian"))
  )
  expect_identical(
    .p19_err(make_competition_step_config("FIXED")),
    .p19_unknown("make_competition_step_config", "kind", "FIXED",
                 c("fixed", "random_uniform"))
  )
  # The share-delta step was removed in fix package F31 (owner question Q32).
  expect_identical(
    .p19_err(make_competition_step_config("share_delta_proportional")),
    paste0("make_competition_step_config: unknown kind ",
           "'share_delta_proportional'. Choose one of: fixed, random_uniform.")
  )
  fn <- "make_competition_engine_config"
  expect_identical(
    .p19_err(make_competition_engine_config(seat_rule = "PLURALITY_TOP_K")),
    .p19_unknown(fn, "seat_rule", "PLURALITY_TOP_K",
                 c("plurality_top_k", "hare_largest_remainder"))
  )
  expect_identical(
    .p19_err(make_competition_engine_config(boundary_policy = "STAY_PUT")),
    .p19_unknown(fn, "boundary_policy", "STAY_PUT",
                 c("project_to_box", "stay_put", "reflect"))
  )
  expect_identical(
    .p19_err(make_competition_engine_config(objective_kind = "Vote_Share")),
    .p19_unknown(fn, "objective_kind", "Vote_Share",
                 c("vote_share", "seat_share"))
  )
  expect_identical(
    .p19_err(make_voter_sampler("Gaussian")),
    .p19_unknown("make_voter_sampler", "kind", "Gaussian",
                 c("gaussian", "uniform"))
  )
  expect_identical(
    .p19_err(competition_run(c(0, 1), c("Hunter", "sticker"),
                             c(0.2, 0.5, 0.8))),
    paste0("competition_run: unknown strategy kind 'Hunter'. Choose from: ",
           "sticker, hunter, aggregator, predator, hunter_sticker.")
  )
  prof <- profile_build_spatial(.p19_a3, .p19_v3)
  expect_identical(
    .p19_err(plurality_one_winner(prof, tie_break = "SMALLEST_INDEX")),
    paste0("tie_break is \"SMALLEST_INDEX\", but it must be ",
           "\"smallest_index\" or \"random\".")
  )
  trace <- competition_run(c(0, 1), c("sticker", "sticker"), c(0.2, 0.5, 0.8))
  expect_identical(
    .p19_err(animate_competition_canvas(trace, trail = "Fade")),
    .p19_unknown("animate_competition_canvas", "trail", "Fade",
                 c("fade", "full", "none"))
  )
  # match.arg() used to take a prefix.
  expect_false(is.na(.p19_err(animate_competition_canvas(trace, trail = "fa"))))
})

# -- k ------------------------------------------------------------------------

test_that("k is \"simple\" or a whole number of at least 1", {
  skip_without_lib()
  expect_identical(winset_2d(.p19_sq, .p19_v5)$bbox(),
                   winset_2d(.p19_sq, .p19_v5, k = "simple")$bbox())
  expect_identical(winset_2d(.p19_sq, .p19_v5, k = 3)$bbox(),
                   winset_2d(.p19_sq, .p19_v5, k = "simple")$bbox())
  for (bad in c(-1, -5, 0)) {
    expect_identical(
      .p19_err(winset_2d(.p19_sq, .p19_v5, k = bad)),
      paste0("winset_2d: k is ", bad, ", but it must be \"simple\" or a ",
             "single whole number from 1 to 2147483647.")
    )
  }
})

# -- returned values ----------------------------------------------------------

test_that("core_2d is a point or nothing", {
  skip_without_lib()
  expect_null(core_2d(.p19_v3))
  expect_identical(core_2d(c(0.5, -1, 0.5, -1, 0.5, -1)), list(x = 0.5, y = -1))
})

test_that("the winset boundary names its parts", {
  skip_without_lib()
  bnd <- winset_2d(.p19_sq, .p19_v5)$boundary()
  expect_named(bnd, c("xy", "path_starts", "path_is_hole"))
})

test_that("copy gives an object of its own", {
  skip_without_lib()
  ws <- winset_2d(.p19_sq, .p19_v5)
  twin <- ws$copy()
  expect_s3_class(twin, "Winset")
  expect_identical(twin$bbox(), ws$bbox())
  # R6's built-in clone() shared the C handle with the original; it is off.
  expect_null(ws$clone)
  expect_null(ws$clone_winset)
  prof <- profile_build_spatial(.p19_a3, .p19_v3)
  twin <- prof$copy()
  expect_s3_class(twin, "Profile")
  expect_identical(twin$export(), prof$export())
  expect_null(prof$clone)
  expect_null(prof$clone_profile)
  # The copy outlives the original.
  rm(prof, ws)
  invisible(gc())
  expect_identical(twin$dims(), list(n_voters = 3L, n_alts = 3L))
})

test_that("an empty status quo of a scenario is nothing", {
  names <- list_scenarios()
  expect_length(names, 34L)
  empty <- 0L
  for (name in names) {
    sc <- load_scenario(name)
    if (is.null(sc$status_quo)) {
      empty <- empty + 1L
    } else {
      expect_length(sc$status_quo, sc$n_dimensions)
    }
  }
  expect_identical(empty, 31L)
})

# -- defaults -----------------------------------------------------------------

test_that("a distance configuration without weights follows the data", {
  skip_without_lib()
  cfg <- make_dist_config("manhattan")
  expect_equal(calculate_distance(1, 3, cfg), 2)
  expect_equal(calculate_distance(c(0, 0), c(1, 2), cfg), 3)
  expect_equal(calculate_distance(c(0, 0, 0), c(1, 2, 2), cfg), 5)
  expect_equal(ic_interval_1d(0, 1, make_loss_config("linear"), cfg), c(-1, 1))
  expect_identical(
    .p19_err(calculate_distance(c(0, 0), c(1, 1),
                                make_dist_config(salience_weights = 1))),
    paste0("calculate_distance: dist_config has 1 salience weights, but the ",
           "points have 2 coordinates. Supply one weight per coordinate, or ",
           "leave salience_weights out for a weight of 1 on every dimension.")
  )
  expect_identical(
    .p19_err(calculate_distance(c(0, 0), c(1, 1), 3)),
    paste0("dist_config must be a distance configuration made with ",
           "make_dist_config(), but got 3. Build it with make_dist_config(), ",
           "or leave dist_config out for Euclidean distance with a weight of ",
           "1 on every dimension.")
  )
})

test_that("make_voter_sampler checks its numbers when it is made", {
  expect_identical(make_voter_sampler(), make_voter_sampler("gaussian", 0, 1))
  expect_identical(make_voter_sampler("uniform", 0, 1, -2, 2),
                   make_voter_sampler("uniform", lo = -2, hi = 2))
  expect_match(
    .p19_err(make_voter_sampler("gaussian", stddev = 0)),
    "make_voter_sampler: stddev must be a finite number greater than 0, but got 0",
    fixed = TRUE
  )
  expect_match(.p19_err(make_voter_sampler("gaussian", mean = Inf)),
               "make_voter_sampler: mean must be a finite number, but got ",
               fixed = TRUE)
  expect_match(.p19_err(make_voter_sampler("uniform", lo = 2, hi = 1)),
               "make_voter_sampler: lo must be less than hi, but got lo = 2",
               fixed = TRUE)
  expect_match(
    .p19_err(make_voter_sampler("uniform", hi = Inf)),
    "make_voter_sampler: lo and hi must be finite numbers, but got lo = -1",
    fixed = TRUE
  )
})

test_that("the competition settings functions give the default settings", {
  skip_without_lib()
  cfg <- make_competition_engine_config(
    seat_count = 2, max_rounds = 3,
    step_config = make_competition_step_config("fixed", 0.5)
  )
  trace <- competition_run(c(0, 1, 2), c("sticker", "sticker", "sticker"),
                           c(0.2, 0.5, 0.8), engine_config = cfg)
  expect_identical(trace$dims()$n_rounds, 3L)
  expect_match(.p19_err(make_competition_engine_config(seat_count = 1.5)),
               "make_competition_engine_config: seat_count must be a single whole number, but got 1.5",
               fixed = TRUE)
})

test_that("plot_utility_surface has one default size", {
  skip_without_lib()
  fig <- plot_utility_surface(0, 0, resolution = 4)
  expect_identical(c(fig$width, fig$height), c(700L, 580L))
})
