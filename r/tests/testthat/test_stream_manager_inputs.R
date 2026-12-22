# Seeds, whole numbers and stream names of the StreamManager (review package
# F15). The same cases, with the same expected numbers, are in
# python/tests/test_stream_manager_inputs.py.

SEED_MSG <- "but a seed must be a single whole number from 0 to 9007199254740991"
WHOLE_MSG <- "but it must be a single whole number from"
NAME_MSG <- "but a stream name must be a single non-empty string"
NAMES_MSG <- "but it must be one or more non-empty strings"

test_that("a seed outside 0 to 2^53 - 1 is refused and the value is stated", {
  bad <- list(-1, NaN, NA, NA_real_, Inf, -Inf, 1.5, 2^53, 2^53 + 1, 2^64,
              1e30, "7", TRUE, c(1, 2), numeric(0), NULL)
  for (s in bad) {
    expect_error(StreamManager$new(s), SEED_MSG, fixed = TRUE)
  }
  expect_error(StreamManager$new(-1), "StreamManager: master_seed is -1,",
               fixed = TRUE)
  sm <- StreamManager$new(1)
  expect_error(sm$reset_all(-1), "reset_all: master_seed is -1,", fixed = TRUE)
  expect_error(sm$reset_stream("s", 1.5), "reset_stream: seed is 1.5,",
               fixed = TRUE)
  expect_error(stream_manager(NaN), SEED_MSG, fixed = TRUE)
})

test_that("valid seeds give the same first draw as in Python", {
  first <- function(seed) StreamManager$new(seed)$uniform_real("s")
  expect_equal(first(0), 0.2673574787, tolerance = 1e-9)
  expect_equal(first(1), 0.8535213525, tolerance = 1e-9)
  expect_equal(first(7L), first(7))
  expect_equal(first(2^53 - 1), 0.0020954870277100327, tolerance = 1e-15)
})

test_that("uniform_choice returns a whole-number double and never wraps", {
  sm <- StreamManager$new(1)
  x <- sm$uniform_choice("c", 3e9)
  expect_type(x, "double")
  # No exact value is expected: until the whole-number draw is a project-owned
  # algorithm (owner's answer Q4), its values differ between Linux and macOS.
  expect_true(x >= 0 && x < 3e9 && x == floor(x))
  draws <- vapply(1:500, function(i) sm$uniform_choice("c", 3e9), numeric(1))
  expect_true(all(draws >= 0 & draws < 3e9 & draws == floor(draws)))
  for (n in list(2.7, 0, -1, NA, NaN, 2^53, "3", TRUE, c(2, 3))) {
    expect_error(sm$uniform_choice("c", n), WHOLE_MSG, fixed = TRUE)
  }
  expect_error(sm$uniform_choice("c", 2.7), "uniform_choice: n is 2.7,",
               fixed = TRUE)
})

test_that("uniform_int refuses bounds that are not whole numbers in range", {
  sm <- StreamManager$new(1)
  expect_error(sm$uniform_int("i", 1.5, 3.5), "uniform_int: min is 1.5,",
               fixed = TRUE)
  expect_error(sm$uniform_int("i", NaN, 5), WHOLE_MSG, fixed = TRUE)
  expect_error(sm$uniform_int("i", 0, NA), "uniform_int: max is NA,",
               fixed = TRUE)
  expect_error(sm$uniform_int("i", 2^70, 2^71), WHOLE_MSG, fixed = TRUE)
  x <- sm$uniform_int("i", -(2^53 - 1), 2^53 - 1)
  expect_true(x == floor(x) && abs(x) <= 2^53 - 1)
  expect_equal(sm$uniform_int("i", 4, 4), 4)
})

test_that("skip refuses a count that is not a whole number from 0", {
  sm <- StreamManager$new(1)
  for (n in list(-1, NaN, NA, 2.5, Inf, "2")) {
    expect_error(sm$skip("s", n), WHOLE_MSG, fixed = TRUE)
  }
  expect_error(sm$skip("s", -1), "skip: n is -1,", fixed = TRUE)
  # Skipping 0 values changes nothing.
  c0 <- StreamManager$new(5)
  c0$skip("s", 0)
  expect_equal(c0$uniform_real("s"), StreamManager$new(5)$uniform_real("s"))
})

test_that("a stream name gives the same stream in every encoding", {
  u <- "caf\u00e9"
  l <- iconv(u, "UTF-8", "latin1")
  expect_identical(Encoding(l), "latin1")
  a <- StreamManager$new(7)$uniform_real(u)
  b <- StreamManager$new(7)$uniform_real(l)
  expect_equal(a, 0.024791229338997384, tolerance = 1e-15)
  expect_identical(a, b)
  # A name registered in one encoding is recognised in the other.
  sm <- StreamManager$new(7, l)
  expect_identical(sm$uniform_real(u), a)
})

test_that("a stream name that is not one non-empty string is refused", {
  sm <- StreamManager$new(7)
  for (nm in list(NA_character_, NA, character(0), NULL, c("a", "b"), "", 5)) {
    expect_error(sm$uniform_real(nm), NAME_MSG, fixed = TRUE)
  }
  expect_error(sm$normal(NA_character_), NAME_MSG, fixed = TRUE)
  expect_error(sm$bernoulli(5, 0.5), NAME_MSG, fixed = TRUE)
  expect_error(sm$uniform_int("", 0, 1), NAME_MSG, fixed = TRUE)
  expect_error(sm$uniform_choice(NULL, 3), NAME_MSG, fixed = TRUE)
  expect_error(sm$skip(c("a", "b"), 1), NAME_MSG, fixed = TRUE)
  expect_error(sm$reset_stream(NA_character_, 1), NAME_MSG, fixed = TRUE)
  # The text "NA" is an ordinary name.
  expect_type(sm$uniform_real("NA"), "double")
})

test_that("functions that take a stream name apply the same rule", {
  sm <- StreamManager$new(3)
  expect_error(profile_impartial_culture(5L, 3L, sm, NA_character_),
               NAME_MSG, fixed = TRUE)
  expect_error(profile_uniform_spatial(5L, 3L, stream_manager = sm, stream_name = 5), NAME_MSG, fixed = TRUE)
  expect_error(profile_gaussian_spatial(5L, 3L, stream_manager = sm,
                                        stream_name = ""),
               NAME_MSG, fixed = TRUE)
  sampler <- make_voter_sampler("uniform", lo = -1, hi = 1)
  expect_error(draw_voters(5L, sampler, sm, c("a", "b")), NAME_MSG,
               fixed = TRUE)
  expect_error(
    rank_by_scores(c(1, 1, 2), tie_break = "random", stream_manager = sm,
                   stream_name = NA_character_),
    NAME_MSG, fixed = TRUE
  )
  prof <- profile_impartial_culture(5L, 3L, sm, "p")
  expect_error(
    plurality_one_winner(prof, tie_break = "random", stream_manager = sm,
                         stream_name = 5),
    NAME_MSG, fixed = TRUE
  )
})

test_that("register refuses an empty, missing or non-text list of names", {
  sm <- StreamManager$new(1, "a")
  expect_error(sm$register(character(0)), NAMES_MSG, fixed = TRUE)
  # The registered names are still in force after the refused call.
  expect_error(sm$uniform_real("anything"), "is not registered")
  expect_error(sm$register(c("a", NA)), NAMES_MSG, fixed = TRUE)
  expect_error(sm$register(""), NAMES_MSG, fixed = TRUE)
  expect_error(sm$register(NULL), NAMES_MSG, fixed = TRUE)
  expect_error(sm$register(1:2), NAMES_MSG, fixed = TRUE)
  expect_error(StreamManager$new(1, character(0)), NAMES_MSG, fixed = TRUE)
  sm$register(c("x", "y"))
  expect_type(sm$uniform_real("x"), "double")
  expect_error(sm$uniform_real("a"), "is not registered")
})

test_that("competition_run_experiment applies the seed rule", {
  run <- function(seed) {
    competition_run_experiment(
      competitor_positions = c(-0.5, 0.5),
      strategy_kinds = c("sticker", "sticker"),
      voter_ideals = c(-1, 0, 1),
      dist_config = make_dist_config(n_dims = 1L),
      master_seed = seed,
      num_runs = 2L
    )
  }
  for (s in list(-1, NaN, 1.5, 2^53, "7", TRUE)) {
    expect_error(run(s), SEED_MSG, fixed = TRUE)
  }
  expect_error(run(-1), "competition_run_experiment: master_seed is -1,",
               fixed = TRUE)
  expect_s3_class(run(2^53 - 1), "CompetitionExperiment")
})

test_that("the C glue refuses bad values when it is called directly", {
  expect_error(
    .Call("r_scs_stream_manager_create", -1, PACKAGE = "socialchoicelab"),
    "master_seed must be a single whole number from 0 to 9007199254740991"
  )
  expect_error(
    .Call("r_scs_stream_manager_create", NaN, PACKAGE = "socialchoicelab"),
    "master_seed must be a single whole number"
  )
  expect_error(
    .Call("r_scs_stream_manager_create", "7", PACKAGE = "socialchoicelab"),
    "type 'character'"
  )
  ptr <- .Call("r_scs_stream_manager_create", 1, PACKAGE = "socialchoicelab")
  expect_error(
    .Call("r_scs_uniform_real", ptr, NA_character_, 0, 1,
          PACKAGE = "socialchoicelab"),
    "stream_name must be a single non-empty string"
  )
  expect_error(
    .Call("r_scs_uniform_real", ptr, character(0), 0, 1,
          PACKAGE = "socialchoicelab"),
    "stream_name must be a single non-empty string"
  )
  expect_error(
    .Call("r_scs_register_streams", ptr, character(0),
          PACKAGE = "socialchoicelab"),
    "stream_names must be one or more non-empty strings"
  )
  expect_error(
    .Call("r_scs_register_streams", ptr, c("a", NA),
          PACKAGE = "socialchoicelab"),
    "stream_names\\[2\\] is NA or empty"
  )
  expect_error(
    .Call("r_scs_skip", ptr, "s", -1, PACKAGE = "socialchoicelab"),
    "skip: n must be a single whole number"
  )
  .Call("r_scs_stream_manager_destroy", ptr, PACKAGE = "socialchoicelab")
})
