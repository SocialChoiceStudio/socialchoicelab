# test_competition_shapes.R: review package F16. The number of dimensions of a
# competition run follows the data; whole numbers and round numbers are
# checked. The sentences are the same as in
# python/tests/test_competition_shapes.py.

.f16_err <- function(expr) {
  tryCatch({ force(expr); NA_character_ }, error = function(e) conditionMessage(e))
}

.f16_pos2 <- c(-0.5, -0.5, 0.5, 0.5)
.f16_vot2 <- c(-0.8, -0.2, -0.1, 0.4, 0.3, 0.9, 0.7, -0.6, 0.0, 0.1)
.f16_pos1 <- c(0.1, 0.6)
.f16_vot1 <- c(-1, -0.2, 0.1, 0.4, 0.9)
.f16_kinds <- c("sticker", "sticker")

.f16_runners <- list(
  competition_run = function(...) competition_run(...),
  competition_run_experiment = function(...) {
    competition_run_experiment(..., num_runs = 2)
  }
)

for (.f16_name in names(.f16_runners)) {
  local({
    name <- .f16_name
    run  <- .f16_runners[[name]]

    test_that(paste0(name, ": the default call follows the data"), {
      skip_without_lib()
      # Before F16 the default distance configuration had one weight, so the
      # default call could not run 2D data.
      expect_equal(run(.f16_pos2, .f16_kinds, .f16_vot2)$dims()$n_dims, 2L)
      expect_equal(run(.f16_pos1, .f16_kinds, .f16_vot1)$dims()$n_dims, 1L)
      # A configuration with the matching number of weights still works.
      expect_equal(
        run(.f16_pos2, .f16_kinds, .f16_vot2,
            dist_config = make_dist_config(n_dims = 2L))$dims()$n_dims, 2L)
      expect_equal(
        run(.f16_pos1, .f16_kinds, .f16_vot1,
            dist_config = make_dist_config(n_dims = 1L))$dims()$n_dims, 1L)
    })

    test_that(paste0(name, ": shapes that do not fit give the shared sentences"), {
      skip_without_lib()
      expect_identical(
        .f16_err(run(.f16_pos2, .f16_kinds, .f16_vot2,
                     dist_config = make_dist_config(n_dims = 1L))),
        paste0(name, ": dist_config has 1 weights, but the positions have 2 ",
               "dimensions (4 values for 2 competitors). Supply one weight ",
               "per dimension, or leave dist_config out to use a weight of 1 ",
               "on every dimension.")
      )
      for (pos in list(c(0, 0, 1), c(0, 0, 0, 1, 1, 1), numeric(0))) {
        expect_identical(
          .f16_err(run(pos, .f16_kinds, .f16_vot2)),
          paste0(name, ": competitor_positions has ", length(pos), " values ",
                 "for 2 competitors (the length of strategy_kinds), which is ",
                 "not 1 or 2 coordinates per competitor. Supply 1 coordinate ",
                 "per competitor for one dimension or 2 for two dimensions.")
        )
      }
      expect_identical(
        .f16_err(run(.f16_pos2, .f16_kinds, c(0.1, 0.2, 0.3))),
        paste0(name, ": voter_ideals has 3 values, which is not a whole ",
               "number of voters (at least one) in 2 dimensions. Supply 2 ",
               "coordinates per voter.")
      )
      expect_identical(
        .f16_err(run(.f16_pos2, c("hunter", "hunter"), .f16_vot2,
                     competitor_headings = c(1, 0))),
        paste0(name, ": competitor_headings has 2 values, but 2 competitors ",
               "in 2 dimensions need 4. Supply 2 heading coordinates per ",
               "competitor, or leave competitor_headings out.")
      )
      expect_identical(
        .f16_err(run(.f16_pos1, c("sticker", "walker"), .f16_vot1)),
        paste0(name, ": unknown strategy kind 'walker'. Choose from: ",
               "sticker, hunter, aggregator, predator",
               if (name == "competition_run") ", hunter_sticker" else "", ".")
      )
    })
  })
}

test_that("flat 2D data gives the same run with and without dist_config", {
  skip_without_lib()
  run <- function(...) {
    competition_run(.f16_pos2, c("sticker", "hunter"), .f16_vot2,
                    stream_manager = StreamManager$new(1), ...)
  }
  expect_equal(run()$final_positions(),
               run(dist_config = make_dist_config(n_dims = 2L))$final_positions())
})

test_that("num_runs must be a whole number of at least 1", {
  skip_without_lib()
  shown <- c("NA", "2.9", "\"3\"", "0", "-1", "TRUE", "c(2, 3)", "NULL", "3e+09")
  bad <- list(NA, 2.9, "3", 0, -1, TRUE, c(2, 3), NULL, 3e9)
  for (i in seq_along(bad)) {
    expect_identical(
      .f16_err(competition_run_experiment(.f16_pos1, .f16_kinds, .f16_vot1,
                                          num_runs = bad[[i]])),
      paste0("competition_run_experiment: num_runs is ", shown[i], ", but it ",
             "must be a single whole number from 1 to 2147483647.")
    )
  }
  # Before F16: 2.9 ran 2 runs, "3" ran 3, TRUE ran 1, and NA was reported
  # as -2147483648.
  expect_equal(
    competition_run_experiment(.f16_pos1, .f16_kinds, .f16_vot1,
                               num_runs = 3)$dims()$n_runs, 3L)
  # The glue refuses a bad value by itself.
  expect_match(
    .f16_err(.Call("r_scs_competition_run_experiment", .f16_pos1, NULL,
                   c(0L, 0L), .f16_vot1, make_dist_config(n_dims = 1L),
                   make_competition_engine_config(), 1, 2.9,
                   PACKAGE = "socialchoicelab")),
    "num_runs must be a single whole number from 1 to 2147483647",
    fixed = TRUE
  )
})

test_that("a round number must be a whole number inside the trace", {
  skip_without_lib()
  trace <- competition_run(.f16_pos1, .f16_kinds, .f16_vot1)
  n <- trace$dims()$n_rounds
  readers <- c("round_positions", "round_vote_shares", "round_seat_shares",
               "round_vote_totals", "round_seat_totals")
  shown <- c("NA", "1.9", "\"1\"", "0", "TRUE", "c(1, 2)")
  bad <- list(NA, 1.9, "1", 0, TRUE, c(1, 2))
  for (reader in readers) {
    for (i in seq_along(bad)) {
      expect_identical(
        .f16_err(trace[[reader]](bad[[i]])),
        paste0(reader, ": round is ", shown[i], ", but it must be a single ",
               "whole number from 1 to ", n, ".")
      )
    }
    expect_match(.f16_err(trace[[reader]](n + 1)), "whole number from 1 to",
                 fixed = TRUE)
    # Before F16 round 1.9 was read as round 1.
    expect_equal(trace[[reader]](1), trace[[reader]](1L))
  }
})

test_that("competition_run_experiment does not take hunter_sticker", {
  skip_without_lib()
  expect_match(
    .f16_err(competition_run_experiment(.f16_pos1, c("hunter_sticker", "hunter"),
                                        .f16_vot1, num_runs = 2)),
    "unknown strategy kind 'hunter_sticker'", fixed = TRUE
  )
})
