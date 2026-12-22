# test_malformed_input.R — Wrong lengths and empty settings give an error.
#
# Review package F02 (findings S05b-001 to S05b-004, S05a-003, S05c-001,
# S05d-001, S06b-004). Before the fix most of these calls crashed R or
# computed a result from memory next to the vector. Each must now stop with a
# message that says what was wrong.
#
# The Python tests in python/tests/test_malformed_input.py check the same
# cases; keep the two files in step. Where the message text is shared between
# the languages, both files compare against the same literal string.

.err <- function(expr) {
  tryCatch({
    force(expr)
    NA_character_
  }, error = function(e) conditionMessage(e))
}

# ---------------------------------------------------------------------------
# Settings constructors: a value must be one number
# ---------------------------------------------------------------------------

.cfg_cases <- list(
  loss_sensitivity_null  = function() make_loss_config(sensitivity = NULL),
  loss_sensitivity_empty = function() make_loss_config(sensitivity = numeric(0)),
  loss_sensitivity_na    = function() make_loss_config(sensitivity = NA_real_),
  loss_sensitivity_two   = function() make_loss_config(sensitivity = c(1, 2)),
  loss_steepness_null    = function() make_loss_config(steepness = NULL),
  dist_order_p_null      = function() make_dist_config(order_p = NULL),
  dist_order_p_empty     = function() make_dist_config(order_p = numeric(0)),
  step_fixed_null = function() {
    make_competition_step_config(fixed_step_size = NULL)
  },
  term_epsilon_null = function() {
    make_competition_termination_config(position_epsilon = NULL)
  }
)

for (.name in names(.cfg_cases)) {
  local({
    name <- .name
    call <- .cfg_cases[[name]]
    test_that(paste0("settings: ", name, " is rejected with a clear message"), {
      msg <- .err(call())
      expect_false(is.na(msg))
      expect_match(msg, "must be a single number, but got", fixed = TRUE)
      expect_match(msg, "Supply one number", fixed = TRUE)
    })
  })
}

test_that("settings: the message names the function, the argument and the value", {
  expect_identical(
    .err(make_loss_config(sensitivity = NULL)),
    paste0(
      "make_loss_config: sensitivity must be a single number, but got NULL. ",
      "Supply one number, for example sensitivity = 1."
    )
  )
})

test_that("settings: empty weights and a bad n_dims are rejected", {
  expect_match(.err(make_dist_config(weights = numeric(0))),
               "weights must be a numeric vector with at least one value",
               fixed = TRUE)
  expect_match(.err(make_dist_config(weights = c(1, NA))),
               "weights must be a numeric vector with at least one value",
               fixed = TRUE)
  expect_match(.err(make_dist_config(n_dims = 0L)),
               "n_dims must be a single whole number of at least 1",
               fixed = TRUE)
  expect_match(.err(make_competition_termination_config(cycle_memory = NULL)),
               "cycle_memory must be a single whole number", fixed = TRUE)
  expect_match(.err(make_competition_termination_config(stop_on_cycle = NA)),
               "stop_on_cycle must be TRUE or FALSE", fixed = TRUE)
})

test_that("settings: valid values are still accepted", {
  expect_identical(make_loss_config(sensitivity = 2L)$sensitivity, 2)
  expect_identical(make_dist_config(weights = c(2, 1))$n_weights, 2L)
  # Infinite values are left to the library, which rejects them where they
  # are not allowed and ignores them where they are not used.
  expect_identical(make_dist_config(order_p = Inf)$order_p, Inf)
})

# A settings list edited by hand skips the constructor. The glue must still
# refuse it and must not read element 0 of an empty vector.
test_that("settings lists edited by hand give an error, not a crash", {
  skip_without_lib()

  lc <- make_loss_config()
  lc$sensitivity <- numeric(0)
  expect_match(.err(distance_to_utility(1, lc)),
               "loss configuration is not valid: 'sensitivity'", fixed = TRUE)

  lc <- make_loss_config()
  lc$steepness <- NULL  # removes the element: the list is one short
  expect_match(.err(distance_to_utility(1, lc)),
               "loss configuration is not valid: it must be a list of 4",
               fixed = TRUE)

  dc <- make_dist_config()
  dc$order_p <- numeric(0)
  expect_match(.err(calculate_distance(c(0, 0), c(1, 1), dc)),
               "distance configuration is not valid: 'order_p'", fixed = TRUE)

  dc <- make_dist_config()
  dc$weights <- "a"
  expect_false(is.na(.err(majority_prefers_2d(c(0, 0), c(1, 0),
                                              c(0, 0, 1, 0, 5, 0), dc))))

  step <- make_competition_step_config()
  step$fixed_step_size <- numeric(0)
  expect_match(
    .err(competition_run(
      c(0.1, 0.9), c("sticker", "sticker"), c(0.2, 0.5, 0.8),
      engine_config = make_competition_engine_config(step_config = step)
    )),
    "competition step configuration is not valid: 'fixed_step_size'",
    fixed = TRUE
  )

  term <- make_competition_termination_config()
  term$position_epsilon <- NULL
  expect_match(
    .err(competition_run(
      c(0.1, 0.9), c("sticker", "sticker"), c(0.2, 0.5, 0.8),
      engine_config = make_competition_engine_config(termination = term)
    )),
    "competition termination configuration is not valid", fixed = TRUE
  )
})

# ---------------------------------------------------------------------------
# calculate_distance: one coordinate per weight
# ---------------------------------------------------------------------------

test_that("calculate_distance rejects points that do not match the weights", {
  skip_without_lib()
  # Default settings are two-dimensional; one-coordinate points used to read
  # a second coordinate from memory and return 3.
  msg <- .err(calculate_distance(0, 3))
  expect_match(msg, "ideal has length 1 and alt has length 1", fixed = TRUE)
  expect_match(msg, "dist_config has 2 weights", fixed = TRUE)
  expect_match(msg, "make_dist_config(n_dims = 1)", fixed = TRUE)

  expect_match(
    .err(calculate_distance(c(0, 0), c(3, 4), make_dist_config(weights = 1))),
    "dist_config has 1 weights", fixed = TRUE
  )
  expect_match(.err(calculate_distance(c(0, 0), c(3, 4, 5))),
               "alt has length 3", fixed = TRUE)
  expect_false(is.na(.err(calculate_distance(numeric(0), numeric(0)))))

  # The right lengths still work.
  expect_equal(calculate_distance(c(0, 0), c(3, 4)), 5)
  expect_equal(calculate_distance(0, 3, make_dist_config(n_dims = 1L)), 3)
})

# ---------------------------------------------------------------------------
# Weights: one per voter
# ---------------------------------------------------------------------------

.voters3 <- c(0, 0, 1, 0, 5, 0)

test_that("weighted_majority_prefers_2d needs one weight per voter", {
  skip_without_lib()
  expect_identical(
    .err(weighted_majority_prefers_2d(c(0, 0), c(1, 0), .voters3, weights = 1)),
    paste0(
      "weighted_majority_prefers_2d: weights has length 1 but there are 3 ",
      "voters. Supply exactly one weight per voter."
    )
  )
  expect_match(
    .err(weighted_majority_prefers_2d(c(0, 0), c(1, 0), .voters3,
                                      weights = c(1, 1, 1, 1))),
    "weights has length 4 but there are 3 voters", fixed = TRUE
  )
  expect_match(
    .err(weighted_majority_prefers_2d(c(0, 0), c(1, 0), .voters3,
                                      weights = numeric(0))),
    "weights has length 0 but there are 3 voters", fixed = TRUE
  )
  # With the right number of weights the answer is the known one: only the
  # voter at (0, 0) prefers A, which is 1 of 3 and less than half.
  expect_false(weighted_majority_prefers_2d(c(0, 0), c(1, 0), .voters3,
                                            weights = c(1, 1, 1)))
  expect_true(weighted_majority_prefers_2d(c(0, 0), c(1, 0), .voters3,
                                           weights = c(5, 1, 1)))
})

test_that("weighted_winset_2d needs one weight per voter", {
  skip_without_lib()
  expect_identical(
    .err(weighted_winset_2d(c(0, 0), .voters3, weights = 1)),
    paste0(
      "weighted_winset_2d: weights has length 1 but there are 3 voters. ",
      "Supply exactly one weight per voter."
    )
  )
  expect_match(
    .err(weighted_winset_2d(c(0, 0), .voters3, weights = c(1, 1, 1, 1, 1))),
    "weights has length 5 but there are 3 voters", fixed = TRUE
  )
  ws <- weighted_winset_2d(c(0, 0), c(-1, -1, 1, -1, 1, 1), c(1, 1, 1))
  expect_s3_class(ws, "Winset")
})

# ---------------------------------------------------------------------------
# profile_from_utility_matrix: n_voters * n_alts utilities
# ---------------------------------------------------------------------------

test_that("profile_from_utility_matrix needs n_voters * n_alts utilities", {
  skip_without_lib()
  expect_identical(
    .err(profile_from_utility_matrix(c(3, 2, 1, 1, 2), 2L, 3L)),
    paste0(
      "profile_from_utility_matrix: utilities has length 5 but n_voters * ",
      "n_alts = 2 * 3 = 6. Supply one utility for each voter and alternative."
    )
  )
  expect_match(.err(profile_from_utility_matrix(1:7 + 0, 2L, 3L)),
               "utilities has length 7", fixed = TRUE)
  expect_match(.err(profile_from_utility_matrix(c(1, 2, 3), NULL, 3L)),
               "n_voters must be a single whole number", fixed = TRUE)
  prof <- profile_from_utility_matrix(c(3, 2, 1, 1, 2, 3), 2L, 3L)
  expect_equal(prof$dims(), list(n_voters = 2L, n_alts = 3L))
})

# ---------------------------------------------------------------------------
# pairwise_ranking_from_matrix: a square matrix of -1, 0, 1
# ---------------------------------------------------------------------------

test_that("pairwise_ranking_from_matrix checks the matrix it is given", {
  skip_without_lib()
  good <- matrix(c(0L, -1L, 1L, 1L, 0L, 1L, -1L, -1L, 0L), 3L, 3L)
  expect_identical(pairwise_ranking_from_matrix(good), c(3L, 1L, 2L))
  # A numeric (double) matrix with the same values gives the same ranking.
  expect_identical(pairwise_ranking_from_matrix(good + 0), c(3L, 1L, 2L))

  expect_match(.err(pairwise_ranking_from_matrix(matrix(0L, 2L, 3L))),
               "must be a square numeric matrix", fixed = TRUE)
  expect_match(.err(pairwise_ranking_from_matrix(c(0L, 1L, -1L, 0L))),
               "must be a square numeric matrix", fixed = TRUE)

  bad_values <- paste0(
    "pairwise_ranking_from_matrix: every entry of the pairwise matrix must ",
    "be -1 (loss), 0 (tie) or 1 (win), but other values were found. Supply ",
    "the matrix that pairwise_matrix_2d() returns."
  )
  expect_identical(
    .err(pairwise_ranking_from_matrix(matrix(c(0L, 5L, -7L, 0L), 2L, 2L))),
    bad_values
  )
  expect_identical(
    .err(pairwise_ranking_from_matrix(matrix(c(0L, NA, 1L, 0L), 2L, 2L))),
    bad_values
  )

  # The size comes from the matrix. The old n_alts argument, which could make
  # the library read past the matrix, is gone.
  expect_false("n_alts" %in% names(formals(pairwise_ranking_from_matrix)))
})

# ---------------------------------------------------------------------------
# competition_run and competition_run_experiment
# ---------------------------------------------------------------------------

.comp_runners <- list(
  competition_run = function(...) competition_run(...),
  competition_run_experiment = function(...) {
    competition_run_experiment(..., num_runs = 2L)
  }
)

for (.name in names(.comp_runners)) {
  local({
    name <- .name
    run  <- .comp_runners[[name]]
    voters <- c(0.2, 0.5, 0.8)

    test_that(paste0(name, ": too few starting positions is an error"), {
      skip_without_lib()
      # Three strategy kinds but one position: used to return a trace whose
      # other starting positions were bytes from neighbouring memory.
      msg <- .err(run(0.1, c("sticker", "sticker", "sticker"), voters))
      expect_match(msg, paste0(name, ": competitor_positions has 1 values ",
                               "for 3 competitors"),
                   fixed = TRUE)
      expect_match(msg, "not 1 or 2 coordinates per competitor", fixed = TRUE)
      # Too many positions is refused as well.
      expect_match(
        .err(run(c(0.1, 0.5, 0.9), c("sticker", "sticker"), voters)),
        "competitor_positions has 3 values for 2 competitors", fixed = TRUE
      )
    })

    test_that(paste0(name, ": headings of the wrong length are an error"), {
      skip_without_lib()
      expect_match(
        .err(run(c(0.1, 0.9), c("hunter", "hunter"), voters,
                 competitor_headings = numeric(0))),
        "competitor_headings has 0 values", fixed = TRUE
      )
      expect_match(
        .err(run(c(0.1, 0.9), c("hunter", "hunter"), voters,
                 competitor_headings = 1)),
        "competitor_headings has 1 values", fixed = TRUE
      )
    })

    test_that(paste0(name, ": voter_ideals must hold whole voters"), {
      skip_without_lib()
      expect_match(
        .err(run(c(0, 0, 1, 1), c("sticker", "sticker"), c(0.2, 0.5, 0.8),
                 dist_config = make_dist_config(n_dims = 2L))),
        "voter_ideals has 3 values, which is not a whole number of voters",
        fixed = TRUE
      )
      expect_match(
        .err(run(c(0.1, 0.9), c("sticker", "sticker"), numeric(0))),
        "voter_ideals has 0 values", fixed = TRUE
      )
    })

    test_that(paste0(name, ": no competitors or no weights is an error"), {
      skip_without_lib()
      expect_match(.err(run(numeric(0), character(0), voters)),
                   "strategy_kinds is empty", fixed = TRUE)
      # A distance configuration with no weights cannot come from
      # make_dist_config(); built by hand it used to divide by zero.
      dc <- make_dist_config(n_dims = 1L)
      dc$weights <- numeric(0)
      expect_match(.err(run(c(0.1, 0.9), c("sticker", "sticker"), voters,
                            dist_config = dc)),
                   "dist_config has 0 weights", fixed = TRUE)
    })
  })
}

test_that("the competition glue refuses wrong lengths by itself", {
  skip_without_lib()
  # Call the glue directly, past the R checks, as a hand-written caller could.
  glue <- function(pos, headings, kinds, voters, dc) {
    .err(.Call("r_scs_competition_run", pos, headings, kinds, voters, dc,
               make_competition_engine_config(), NULL,
               PACKAGE = "socialchoicelab"))
  }
  dc1 <- make_dist_config(n_dims = 1L)
  expect_match(glue(0.1, NULL, c(0L, 0L, 0L), c(0.2, 0.5, 0.8), dc1),
               "competitor_positions must be a numeric vector of length 3",
               fixed = TRUE)
  expect_match(glue(c(0.1, 0.9), numeric(0), c(1L, 1L), c(0.2, 0.5, 0.8), dc1),
               "competitor_headings must be a numeric vector of length 2",
               fixed = TRUE)
  expect_match(glue(c(0, 0, 1, 1), NULL, c(0L, 0L), c(0.2, 0.5, 0.8),
                    make_dist_config(n_dims = 2L)),
               "voter_ideals must be a numeric vector with 2 value(s) per voter",
               fixed = TRUE)
  dc0 <- dc1
  dc0$weights <- numeric(0)
  expect_match(glue(c(0.1, 0.9), NULL, c(0L, 0L), c(0.2, 0.5, 0.8), dc0),
               "'weights' must be a numeric vector with at least one value",
               fixed = TRUE)
})

test_that("the other glue routines refuse wrong lengths by themselves", {
  skip_without_lib()
  dc <- make_dist_config()
  expect_match(
    .err(.Call("r_scs_calculate_distance", 0, 3, dc,
               PACKAGE = "socialchoicelab")),
    "ideal must be a numeric vector of length 2", fixed = TRUE
  )
  expect_match(
    .err(.Call("r_scs_weighted_majority_prefers_2d", 0, 0, 1, 0, .voters3, 1,
               dc, 0.5, PACKAGE = "socialchoicelab")),
    "weights must be a numeric vector of length 3", fixed = TRUE
  )
  expect_match(
    .err(.Call("r_scs_weighted_winset_2d", 0, 0, .voters3, 1, 0.5, 64L, dc,
               PACKAGE = "socialchoicelab")),
    "weights must be a numeric vector of length 3", fixed = TRUE
  )
  expect_match(
    .err(.Call("r_scs_profile_from_utility_matrix", c(3, 2, 1, 1, 2), 2L, 3L,
               PACKAGE = "socialchoicelab")),
    "utilities must be a numeric vector of length 6", fixed = TRUE
  )
  expect_match(
    .err(.Call("r_scs_pairwise_ranking_from_matrix", c(0L, 1L, -1L, 0L), 1L,
               NULL, character(0), PACKAGE = "socialchoicelab")),
    "matrix must be a square integer matrix", fixed = TRUE
  )
  # n_sites of length 0 used to be read at element 0.
  expect_match(
    .err(.Call("r_scs_voronoi_cells_2d", c(0, 0, 1, 1), integer(0),
               c(-1, -1, 2, 2), PACKAGE = "socialchoicelab")),
    "n_sites must be a single integer", fixed = TRUE
  )
})
