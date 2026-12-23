# test_competition.R — Competition trace and experiment binding smoke tests.

test_that("competition_run returns a CompetitionTrace with usable exports", {
  skip_without_lib()
  competitors <- c(0.0, 3.0)
  voters <- c(0.1, 0.2, 2.9)
  cfg <- make_competition_engine_config(
    seat_count = 1L,
    seat_rule = "plurality_top_k",
    max_rounds = 2L,
    step_config = make_competition_step_config(
      kind = "fixed",
      fixed_step_size = 1.0
    )
  )
  trace <- competition_run(
    competitors,
    c("sticker", "sticker"),
    voters,
    dist_config = make_dist_config(),
    engine_config = cfg
  )
  expect_s3_class(trace, "CompetitionTrace")
  expect_equal(trace$dims(), list(n_rounds = 2L, n_competitors = 2L, n_dims = 1L))
  term <- trace$termination()
  expect_false(term$terminated_early)
  expect_identical(term$reason, "max_rounds")
  round0 <- trace$round_positions(1L)
  expect_true(is.matrix(round0))
  expect_identical(dim(round0), c(2L, 1L))
  expect_equal(unname(drop(round0[, 1])), c(0, 3), tolerance = 1e-12)
  expect_equal(
    unname(trace$round_vote_shares(1L)),
    c(2 / 3, 1 / 3),
    tolerance = 1e-12
  )
  expect_identical(unname(trace$round_vote_totals(1L)), c(2L, 1L))
  expect_identical(unname(trace$round_seat_totals(1L)), c(1L, 0L))
  expect_equal(unname(trace$final_vote_shares()), c(2 / 3, 1 / 3), tolerance = 1e-12)
  expect_equal(unname(trace$final_seat_shares()), c(1, 0), tolerance = 1e-12)
})

test_that("trace$dist_config() reports the metric actually used", {
  # Used by animate_competition_canvas for the non-Euclidean overlay guard;
  # must report the real DistanceConfig, not a hardcoded Euclidean default.
  skip_without_lib()
  cfg <- make_competition_engine_config(
    seat_count = 1L,
    seat_rule = "plurality_top_k",
    max_rounds = 1L,
    step_config = make_competition_step_config(kind = "fixed", fixed_step_size = 1.0)
  )
  trace <- competition_run(
    c(0.0, 0.0, 3.0, 3.0),
    c("sticker", "sticker"),
    c(0.1, 0.1, 0.2, 0.2, 2.9, 2.9),
    dist_config = make_dist_config(distance_type = "manhattan", salience_weights = c(2.0, 1.0)),
    engine_config = cfg
  )
  dc <- trace$dist_config()
  expect_identical(dc$distance_type, 1L)
  expect_equal(unname(dc$salience_weights), c(2.0, 1.0))
  # The same shape as make_dist_config() returns (F19).
  expect_named(dc, names(make_dist_config()))
})

test_that("competition_run_experiment returns summary statistics", {
  skip_without_lib()
  competitors <- c(0.0, 3.0)
  voters <- c(0.1, 0.2, 2.9)
  cfg <- make_competition_engine_config(
    seat_count = 1L,
    seat_rule = "plurality_top_k",
    max_rounds = 3L,
    step_config = make_competition_step_config(
      kind = "fixed",
      fixed_step_size = 1.0
    ),
    termination = make_competition_termination_config(
      stop_on_convergence = TRUE,
      position_epsilon = 1e-12
    )
  )
  experiment <- competition_run_experiment(
    competitors,
    c("sticker", "sticker"),
    voters,
    dist_config = make_dist_config(),
    engine_config = cfg,
    master_seed = 2026,
    num_runs = 3L
  )
  expect_s3_class(experiment, "CompetitionExperiment")
  expect_equal(experiment$dims(),
               list(n_runs = 3L, n_competitors = 2L, n_dims = 1L))
  expect_equal(experiment$summary()$mean_rounds, 1.0, tolerance = 1e-12)
  expect_equal(experiment$summary()$early_termination_rate, 1.0, tolerance = 1e-12)
  expect_equal(unname(experiment$mean_final_vote_shares()),
               c(2 / 3, 1 / 3), tolerance = 1e-12)
  expect_identical(as.integer(experiment$run_round_counts()), c(1L, 1L, 1L))
  expect_identical(experiment$run_termination_reasons(),
                   c("converged", "converged", "converged"))
  expect_identical(as.logical(experiment$run_terminated_early_flags()),
                   c(TRUE, TRUE, TRUE))
  expect_equal(experiment$run_final_vote_shares(),
               matrix(rep(c(2 / 3, 1 / 3), 3), nrow = 3, byrow = TRUE),
               tolerance = 1e-12)
  expect_equal(experiment$run_final_seat_shares(),
               matrix(rep(c(1, 0), 3), nrow = 3, byrow = TRUE),
               tolerance = 1e-12)
  # Run x competitor x dimension: competitor 1 is at 0 and competitor 2 at 3
  # in every run. (This test used to expect c(0, 3, 0, 3, 0, 3), which puts
  # competitor 1 at 3 in run 2: review finding S06b-001.)
  expect_equal(experiment$run_final_positions(),
               array(c(0, 0, 0, 3, 3, 3), dim = c(3, 2, 1)),
               tolerance = 1e-12)
})

test_that("run_final_positions is run x competitor x dimension in 2D", {
  skip_without_lib()
  # Three stickers never move, so every run ends where it started. The
  # positions are all different, so any mix-up of run, competitor or
  # dimension shows. Same values as the Python test
  # test_run_final_positions_layout_2d.
  start <- matrix(c(0.1, 0.2,
                    0.3, 0.4,
                    0.5, 0.6), nrow = 3, byrow = TRUE)
  experiment <- competition_run_experiment(
    as.double(t(start)),
    c("sticker", "sticker", "sticker"),
    c(0, 0, 1, 1, 0.5, 0.5),
    dist_config = make_dist_config(),
    master_seed = 7,
    num_runs = 2L
  )
  positions <- experiment$run_final_positions()
  expect_identical(dim(positions), c(2L, 3L, 2L))
  for (run in 1:2) {
    expect_equal(positions[run, , ], start, tolerance = 1e-12)
  }
  expect_equal(positions[2, 3, ], c(0.5, 0.6), tolerance = 1e-12)
  expect_equal(positions[, 2, 1], c(0.3, 0.3), tolerance = 1e-12)
})

# ---------------------------------------------------------------------------
# hunter_sticker tests
# ---------------------------------------------------------------------------

skip_without_lib <- function() {
  if (!requireNamespace("socialchoicelab", quietly = TRUE)) {
    skip("socialchoicelab not available")
  }
}

test_that("hunter_sticker strategy kind round-trips through trace", {
  sm <- stream_manager(42L, c("competition_adaptation_hunter"))
  trace <- competition_run(
    c(-1.0, 1.0),
    c("hunter_sticker", "hunter_sticker"),
    c(-0.5, 0.0, 0.5),
    dist_config   = make_dist_config(),
    engine_config = make_competition_engine_config(
      seat_count  = 1L,
      seat_rule   = "plurality_top_k",
      max_rounds  = 3L,
      step_config = make_competition_step_config(kind = "fixed", fixed_step_size = 0.1)
    ),
    stream_manager = sm
  )
  expect_equal(trace$strategy_kinds(), c("hunter_sticker", "hunter_sticker"))
})

test_that("hunter_sticker seat winner freezes in subsequent rounds", {
  sm <- stream_manager(42L, c("competition_adaptation_hunter"))
  # Competitor 0 near centre wins round 1; competitor 1 far right loses.
  trace <- competition_run(
    c(-0.1, 1.5),
    c("hunter_sticker", "hunter_sticker"),
    c(-0.3, 0.0, 0.3),
    dist_config   = make_dist_config(),
    engine_config = make_competition_engine_config(
      seat_count  = 1L,
      seat_rule   = "plurality_top_k",
      max_rounds  = 5L,
      step_config = make_competition_step_config(kind = "fixed", fixed_step_size = 0.1)
    ),
    stream_manager = sm
  )
  seats_r1 <- unname(trace$round_seat_totals(1L))
  expect_equal(seats_r1[1], 1L,
    label = "competitor 0 should win seat in round 1")

  pos_r1 <- trace$round_positions(1L)[1, 1]
  n_rounds <- trace$dims()$n_rounds
  for (r in seq(2L, n_rounds)) {
    pos_r <- trace$round_positions(r)[1, 1]
    expect_equal(pos_r, pos_r1, tolerance = 1e-12,
      label = paste0("hunter_sticker C0 must not move after winning seat (round ", r, ")")
    )
  }
})

# --- Fix package F07 of the October 2026 review -----------------------------

.f07_run <- function(strategies = c("sticker", "sticker"),
                     competitors = c(0.0, 3.0),
                     voters = c(0.1, 0.2, 2.9), ...) {
  competition_run(
    competitors, strategies, voters,
    dist_config = make_dist_config(),
    engine_config = make_competition_engine_config(...)
  )
}

test_that("an aggregator moves to its supporters' average in one move", {
  skip_without_lib()
  # Competitor 1 is supported by the voters at 0.1 and 0.2, whose average is
  # 0.15. The step size of 1 does not apply to an aggregator. Competitor 2 has
  # no supporters and stays at 3.
  trace <- .f07_run(
    strategies = c("aggregator", "aggregator"),
    voters = c(0.1, 0.2),
    max_rounds = 1L,
    step_config = make_competition_step_config(fixed_step_size = 1.0)
  )
  final <- trace$final_positions()
  expect_equal(unname(drop(final[, 1])), c(0.15, 3), tolerance = 1e-12)
})

test_that("a run where nobody moves stops as converged under the cycle stop", {
  skip_without_lib()
  trace <- .f07_run(
    max_rounds = 5L,
    termination = make_competition_termination_config(stop_on_cycle = TRUE)
  )
  term <- trace$termination()
  expect_true(term$terminated_early)
  expect_identical(term$reason, "converged")
})

test_that("a signature_resolution of zero or below is an error", {
  skip_without_lib()
  for (bad in c(-1, 0)) {
    expect_error(
      .f07_run(termination = make_competition_termination_config(
        stop_on_cycle = TRUE, signature_resolution = bad
      )),
      "signature_resolution must be a finite number greater than zero",
      fixed = TRUE
    )
  }
})

test_that("an infinite step size is an error, also with the reflect boundary", {
  skip_without_lib()
  expect_error(
    .f07_run(
      strategies = c("sticker", "predator"),
      boundary_policy = "reflect",
      step_config = make_competition_step_config(fixed_step_size = Inf)
    ),
    "fixed_step_size must be a finite number",
    fixed = TRUE
  )
})

test_that("a top-k seat count above the number of competitors is an error", {
  skip_without_lib()
  expect_error(
    .f07_run(seat_count = 3L),
    "seat_count = 3 and 2 active competitor",
    fixed = TRUE
  )
})

# Fix package F14 (review findings S03c-001, S03c-009).

test_that("competition_run_experiment names the input that is not finite", {
  skip_without_lib()
  run <- function(pos = c(0.0, 0.1, 1.9, 1.9),
                  voters = c(0, 0, 1, 1, 2, 0, 0.5, 1.5),
                  headings = NULL, max_rounds = 2L) {
    competition_run_experiment(
      competitor_positions = pos,
      strategy_kinds = c("sticker", "sticker"),
      voter_ideals = voters,
      competitor_headings = headings,
      dist_config = make_dist_config(),
      engine_config = make_competition_engine_config(max_rounds = max_rounds),
      num_runs = 2L
    )
  }
  expect_error(run(pos = c(NaN, 0.1, 1.9, 1.9)),
               "competitor_positions: non-finite value at index 0")
  # Before F14 a run with 0 rounds returned the NaN as a result.
  expect_error(run(pos = c(NaN, 0.1, 1.9, 1.9), max_rounds = 0L),
               "competitor_positions: non-finite value at index 0")
  expect_error(run(voters = c(0, 0, 1, Inf, 2, 0, 0.5, 1.5)),
               "voter_ideals: non-finite value at index 3")
  expect_error(run(headings = c(1, 0, NaN, 1)),
               "competitor_headings: non-finite value at index 2")
  expect_s3_class(run(), "CompetitionExperiment")
})

test_that("competition_run_experiment no longer takes retain_traces", {
  skip_without_lib()
  expect_false("retain_traces" %in% names(formals(competition_run_experiment)))
  expect_error(
    competition_run_experiment(
      competitor_positions = c(0.0, 2.0),
      strategy_kinds = c("sticker", "sticker"),
      voter_ideals = c(-0.5, 0.1, 1.8),
      num_runs = 2L,
      retain_traces = TRUE
    ),
    "unused argument"
  )
})
