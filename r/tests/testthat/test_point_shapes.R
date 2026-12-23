# test_point_shapes.R: review package F17, with owner answers Q38 and Q65.
#
# A list of 2D points is a flat vector x1, y1, x2, y2, ... or a matrix with
# one row per point and 2 columns. Both mean the same points. An odd number of
# values, a matrix that is not n by 2 and an array with 3 dimensions are
# errors. Whole numbers, option names and objects are checked. The sentences
# are the same as in python/tests/test_point_shapes.py.

.f17_err <- function(expr) {
  tryCatch({ force(expr); NA_character_ }, error = function(e) conditionMessage(e))
}

.f17_fix <- paste0(
  "Supply either a flat list of numbers x1, y1, x2, y2, ... or a matrix ",
  "with one row per point and 2 columns (x, y)."
)

# Five voters and three alternatives, as flat vectors and as matrices.
.f17_v <- c(0, 0, 1, 0, 0, 1, 2, 2, -1, 3)
.f17_a <- c(0, 0, 2, 1, -1, 2)
.f17_vm <- matrix(.f17_v, ncol = 2, byrow = TRUE)
.f17_am <- matrix(.f17_a, ncol = 2, byrow = TRUE)
.f17_w <- c(1, 2, 1, 1, 3)

# Every function that takes a list of points. Each entry: the names of its
# point arguments and a call that returns a comparable value.
.f17_calls <- list(
  convex_hull_2d = list(
    args = "points",
    call = function(points) convex_hull_2d(points)
  ),
  majority_prefers_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) majority_prefers_2d(c(0, 0), c(1, 1), voter_ideals)
  ),
  weighted_majority_prefers_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) {
      weighted_majority_prefers_2d(c(0, 0), c(1, 1), voter_ideals, .f17_w)
    }
  ),
  pairwise_matrix_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) pairwise_matrix_2d(alts, voter_ideals)
  ),
  copeland_scores_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) copeland_scores_2d(alts, voter_ideals)
  ),
  copeland_winner_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) copeland_winner_2d(alts, voter_ideals)
  ),
  has_condorcet_winner_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) has_condorcet_winner_2d(alts, voter_ideals)
  ),
  condorcet_winner_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) condorcet_winner_2d(alts, voter_ideals)
  ),
  uncovered_set_2d = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) uncovered_set_2d(alts, voter_ideals)
  ),
  core_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) core_2d(voter_ideals)
  ),
  uncovered_set_boundary_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) {
      uncovered_set_boundary_2d(voter_ideals, grid_resolution = 5L)
    }
  ),
  marginal_median_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) marginal_median_2d(voter_ideals)
  ),
  centroid_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) centroid_2d(voter_ideals)
  ),
  geometric_mean_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) {
      # The geometric mean needs positive coordinates.
      if (is.numeric(voter_ideals)) voter_ideals <- abs(voter_ideals) + 1
      geometric_mean_2d(voter_ideals)
    }
  ),
  winset_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) winset_2d(c(0.2, 0.3), voter_ideals)$boundary()
  ),
  weighted_winset_2d = list(
    args = "voter_ideals",
    call = function(voter_ideals) {
      weighted_winset_2d(c(0.2, 0.3), voter_ideals, .f17_w)$boundary()
    }
  ),
  winset_with_veto_2d = list(
    args = c("voter_ideals", "veto_ideals"),
    call = function(voter_ideals, veto_ideals) {
      winset_with_veto_2d(c(0.2, 0.3), voter_ideals,
                          veto_ideals = veto_ideals)$boundary()
    }
  ),
  profile_build_spatial = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) {
      profile_build_spatial(alts, voter_ideals)$export()
    }
  ),
  approval_scores_spatial = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) {
      approval_scores_spatial(alts, voter_ideals, threshold = 2)
    }
  ),
  approval_all_winners_spatial = list(
    args = c("alts", "voter_ideals"),
    call = function(alts, voter_ideals) {
      approval_all_winners_spatial(alts, voter_ideals, threshold = 2)
    }
  )
)

# The flat and the matrix form of a good value for one point argument.
.f17_good <- function(arg, as_matrix) {
  if (arg %in% c("voter_ideals", "points")) {
    if (as_matrix) .f17_vm else .f17_v
  } else {
    if (as_matrix) .f17_am else .f17_a
  }
}

for (.f17_name in names(.f17_calls)) {
  local({
    name <- .f17_name
    spec <- .f17_calls[[name]]

    test_that(paste0(name, ": a matrix and a flat vector mean the same points"), {
      skip_without_lib()
      flat <- do.call(spec$call, lapply(spec$args, .f17_good, as_matrix = FALSE))
      mat  <- do.call(spec$call, lapply(spec$args, .f17_good, as_matrix = TRUE))
      expect_identical(mat, flat)
    })

    for (.arg in spec$args) {
      local({
        arg <- .arg
        with_bad <- function(bad) {
          vals <- lapply(spec$args, .f17_good, as_matrix = FALSE)
          vals[[match(arg, spec$args)]] <- bad
          .f17_err(do.call(spec$call, vals))
        }

        test_that(paste0(name, ": ", arg, " with a wrong shape is an error"), {
          skip_without_lib()
          good <- .f17_good(arg, FALSE)
          # Odd number of values: the last one used to be dropped.
          expect_identical(
            with_bad(c(good, 9)),
            paste0(name, ": ", arg, " has ", length(good) + 1L, " values, but ",
                   "a flat list of 2D points needs an even number (x1, y1, ",
                   "x2, y2, ...). ", .f17_fix)
          )
          shape_msg <- function(shape) {
            paste0(name, ": ", arg, " has shape ", shape, ", but a matrix of ",
                   "2D points must have one row per point and 2 columns ",
                   "(x, y). ", .f17_fix)
          }
          # n by 3.
          expect_identical(with_bad(matrix(as.double(1:12), ncol = 3)),
                           shape_msg("4 x 3"))
          # 2 by n: the transposed matrix.
          expect_identical(with_bad(t(matrix(as.double(1:8), ncol = 2))),
                           shape_msg("2 x 4"))
          # Three dimensions.
          expect_identical(with_bad(array(as.double(1:12), c(3, 2, 2))),
                           shape_msg("3 x 2 x 2"))
          # Not numbers.
          expect_identical(
            with_bad(c("a", "b")),
            paste0(name, ": ", arg, " must be numeric, but got a character ",
                   "vector of length 2. ", .f17_fix)
          )
        })
      })
    }
  })
}

test_that("a matrix of points is read by rows, not by columns", {
  skip_without_lib()
  # Before F17 R read an n by 2 matrix column by column, which gave the
  # ranking 3 1 2 here.
  expect_identical(profile_build_spatial(.f17_am, .f17_vm)$get_ranking(1L),
                   profile_build_spatial(.f17_a, .f17_v)$get_ranking(1L))
  expect_identical(profile_build_spatial(.f17_a, .f17_v)$get_ranking(1L), 1:3)
  # A result that is a matrix of points can be passed on as it is.
  hull <- convex_hull_2d(.f17_vm)
  expect_identical(convex_hull_2d(hull), hull)
  # A veto list may be empty.
  expect_false(winset_with_veto_2d(c(0.2, 0.3), .f17_v,
                                   veto_ideals = numeric(0))$is_empty())
})

test_that("a single point must be exactly 2 numbers", {
  skip_without_lib()
  point_msg <- function(fn, arg, got) {
    paste0(fn, ": ", arg, " must be one 2D point, which is exactly 2 numbers ",
           "(x, y), but got ", got, ". Supply for example ", arg, " = c(0, 0).")
  }
  three <- "a numeric vector of length 3"
  expect_identical(.f17_err(winset_2d(c(0, 0, 1), .f17_v)),
                   point_msg("winset_2d", "status_quo", three))
  expect_identical(.f17_err(weighted_winset_2d(c(0, 0, 1), .f17_v, .f17_w)),
                   point_msg("weighted_winset_2d", "status_quo", three))
  expect_identical(.f17_err(winset_with_veto_2d(1, .f17_v)),
                   point_msg("winset_with_veto_2d", "status_quo", "1"))
  expect_identical(.f17_err(majority_prefers_2d(c(0, 0, 1), c(1, 1), .f17_v)),
                   point_msg("majority_prefers_2d", "point_a", three))
  expect_identical(.f17_err(majority_prefers_2d(c(0, 0), "x", .f17_v)),
                   point_msg("majority_prefers_2d", "point_b", "\"x\""))
  expect_identical(
    .f17_err(weighted_majority_prefers_2d(c(0, 0), c(1, 1, 1), .f17_v, .f17_w)),
    point_msg("weighted_majority_prefers_2d", "point_b", three)
  )
})

test_that("Winset$contains takes one x and one y", {
  skip_without_lib()
  ws <- winset_2d(c(0.2, 0.3), .f17_v)
  expect_true(is.logical(ws$contains(0.3, 0.3)))
  # Before F17 only the first point of each vector was tested.
  expect_identical(
    .f17_err(ws$contains(c(0.1, 0.2), c(0.1, 0.2))),
    paste0("contains: x must be a single number, but got a numeric vector ",
           "of length 2. Supply one number, for example x = 1.")
  )
  expect_identical(
    .f17_err(ws$contains(0, NA)),
    paste0("contains: y must be a single number, but got NA. Supply one ",
           "number, for example y = 1.")
  )
})

test_that("calculate_distance takes two flat points", {
  skip_without_lib()
  expect_equal(calculate_distance(c(0, 0), c(3, 4)), 5)
  m <- matrix(as.double(1:6), nrow = 2)
  expect_identical(
    .f17_err(calculate_distance(m, m, make_dist_config())),
    paste0("calculate_distance: ideal must be one point given as a flat list ",
           "of coordinates, but got an array of shape 2 x 3. Supply one ",
           "number per dimension, for example ideal = c(0, 1).")
  )
  expect_match(.f17_err(calculate_distance(c(0, 0), m)),
               "calculate_distance: alt must be one point given as a flat list",
               fixed = TRUE)
})

test_that("the competition functions read a matrix by rows", {
  skip_without_lib()
  pos <- c(-0.5, -0.5, 0.5, 0.5, 0, 1)
  kinds <- c("sticker", "hunter", "aggregator")
  run <- function(p, v, h = NULL) {
    competition_run(
      p, kinds, v, competitor_headings = h,
      stream_manager = stream_manager(7, "competition_adaptation_hunter")
    )$final_positions()
  }
  head <- c(1, 0, 0, 1, -1, 0)
  flat <- run(pos, .f17_v, head)
  mat  <- run(matrix(pos, ncol = 2, byrow = TRUE), .f17_vm,
              matrix(head, ncol = 2, byrow = TRUE))
  expect_identical(mat, flat)
  expect_identical(
    .f17_err(competition_run(t(matrix(pos, ncol = 2, byrow = TRUE)), kinds,
                             .f17_v)),
    paste0("competition_run: competitor_positions has 2 rows, but ",
           "strategy_kinds names 3 competitors. Supply one row per competitor.")
  )
  expect_identical(
    .f17_err(competition_run(pos, kinds, matrix(as.double(1:9), ncol = 3))),
    paste0("competition_run: voter_ideals has 3 columns, but the positions ",
           "have 2 dimensions. Supply 2 coordinates per voter.")
  )
  expect_identical(
    .f17_err(competition_run(pos, kinds, .f17_v,
                             competitor_headings = matrix(head, ncol = 3))),
    paste0("competition_run: competitor_headings has 2 rows and 3 columns, ",
           "but 3 competitors in 2 dimensions need 3 rows and 2 columns. ",
           "Supply one row per competitor.")
  )
  expect_identical(
    .f17_err(competition_run_experiment(array(pos, c(3, 2, 1)), kinds, .f17_v)),
    paste0("competition_run_experiment: competitor_positions must be a flat ",
           "vector or a 2D array with one row per point, but got an array ",
           "with 3 dimensions. Supply a flat vector or a 2D array.")
  )
})

# ---------------------------------------------------------------------------
# Whole numbers
# ---------------------------------------------------------------------------

test_that("k must be \"simple\" or a whole number", {
  skip_without_lib()
  k_calls <- list(
    majority_prefers_2d = function(k) majority_prefers_2d(c(0, 0), c(1, 1), .f17_v, k = k),
    pairwise_matrix_2d = function(k) pairwise_matrix_2d(.f17_a, .f17_v, k = k),
    copeland_scores_2d = function(k) copeland_scores_2d(.f17_a, .f17_v, k = k),
    copeland_winner_2d = function(k) copeland_winner_2d(.f17_a, .f17_v, k = k),
    has_condorcet_winner_2d = function(k) has_condorcet_winner_2d(.f17_a, .f17_v, k = k),
    condorcet_winner_2d = function(k) condorcet_winner_2d(.f17_a, .f17_v, k = k),
    core_2d = function(k) core_2d(.f17_v, k = k),
    uncovered_set_2d = function(k) uncovered_set_2d(.f17_a, .f17_v, k = k),
    uncovered_set_boundary_2d = function(k) {
      uncovered_set_boundary_2d(.f17_v, grid_resolution = 5L, k = k)
    },
    winset_2d = function(k) winset_2d(c(0, 0), .f17_v, k = k),
    winset_with_veto_2d = function(k) winset_with_veto_2d(c(0, 0), .f17_v, k = k)
  )
  bad <- list("2.9" = 2.9, "\"2\"" = "2", "TRUE" = TRUE, "NA" = NA,
              "NA_integer_" = NA_integer_, "0" = 0, "-1" = -1,
              "3e+09" = 3e9, "c(2, 3)" = c(2, 3))
  for (name in names(k_calls)) {
    for (shown in names(bad)) {
      expect_identical(
        .f17_err(k_calls[[name]](bad[[shown]])),
        paste0(name, ": k is ", shown, ", but it must be \"simple\" or a ",
               "single whole number from 1 to 2147483647."),
        info = paste(name, shown)
      )
    }
    # A whole number stored as a double is the same as an integer.
    expect_identical(.f17_err(k_calls[[name]](3)), NA_character_, info = name)
    expect_identical(.f17_err(k_calls[[name]]("simple")), NA_character_, info = name)
  }
})

test_that("counts and sample sizes must be whole numbers", {
  skip_without_lib()
  whole <- function(fn, arg, shown, lo, hi = 2147483647) {
    paste0(fn, ": ", arg, " is ", shown, ", but it must be a single whole ",
           "number from ", format(lo, scientific = FALSE), " to ",
           format(hi, scientific = FALSE), ".")
  }
  sm <- stream_manager(1, "s")
  prof <- profile_build_spatial(.f17_a, .f17_v)
  sampler <- make_voter_sampler("gaussian")
  ls <- level_set_2d(0, 0, -1)
  cases <- list(
    list("winset_2d", "num_samples", 4,
         function(x) winset_2d(c(0, 0), .f17_v, num_samples = x)),
    list("weighted_winset_2d", "num_samples", 4,
         function(x) weighted_winset_2d(c(0, 0), .f17_v, .f17_w, num_samples = x)),
    list("winset_with_veto_2d", "num_samples", 4,
         function(x) winset_with_veto_2d(c(0, 0), .f17_v, num_samples = x)),
    list("level_set_to_polygon", "num_samples", 3,
         function(x) level_set_to_polygon(ls, num_samples = x)),
    list("level_set_polygon_2d", "num_samples", 3,
         function(x) level_set_polygon_2d(0, 0, -1, num_samples = x)),
    list("ic_polygon_2d", "num_samples", 3,
         function(x) ic_polygon_2d(0, 0, 1, 1, num_samples = x)),
    list("uncovered_set_boundary_2d", "grid_resolution", -2147483647,
         function(x) uncovered_set_boundary_2d(.f17_v, grid_resolution = x)),
    list("profile_impartial_culture", "n_voters", 1,
         function(x) profile_impartial_culture(x, 3, sm, "s")),
    list("profile_impartial_culture", "n_alts", 1,
         function(x) profile_impartial_culture(3, x, sm, "s")),
    list("profile_uniform_spatial", "n_voters", 1,
         function(x) profile_uniform_spatial(x, 3, stream_manager = sm, stream_name = "s")),
    list("profile_uniform_spatial", "n_alts", 1,
         function(x) profile_uniform_spatial(3, x, stream_manager = sm, stream_name = "s")),
    list("profile_gaussian_spatial", "n_voters", 1,
         function(x) profile_gaussian_spatial(x, 3, stream_manager = sm, stream_name = "s")),
    list("profile_gaussian_spatial", "n_alts", 1,
         function(x) profile_gaussian_spatial(3, x, stream_manager = sm, stream_name = "s")),
    list("approval_scores_topk", "k", 1, function(x) approval_scores_topk(prof, x)),
    list("approval_all_winners_topk", "k", 1,
         function(x) approval_all_winners_topk(prof, x)),
    list("get_ranking", "voter", 1, function(x) prof$get_ranking(x), 5),
    list("draw_voters", "n", 1, function(x) draw_voters(x, sampler, sm, "s"),
         1073741823),
    list("draw_voters", "n_dims", 1,
         function(x) draw_voters(3, sampler, sm, "s", n_dims = x))
  )
  bad <- list("7.9" = 7.9, "\"7\"" = "7", "TRUE" = TRUE, "NA" = NA,
              "NULL" = NULL, "3e+09" = 3e9)
  for (case in cases) {
    hi <- if (length(case) >= 5L) case[[5L]] else 2147483647
    for (shown in c("7.9", "\"7\"", "TRUE", "NA", "NULL", "3e+09")) {
      expect_identical(
        .f17_err(case[[4L]](bad[[shown]])),
        whole(case[[1L]], case[[2L]], shown, case[[3L]], hi),
        info = paste(case[[1L]], case[[2L]], shown)
      )
    }
  }
  # Whole numbers stored as doubles work.
  expect_identical(prof$get_ranking(1), prof$get_ranking(1L))
  expect_identical(profile_impartial_culture(4, 3, sm, "s")$dims()$n_voters, 4L)
  expect_identical(length(draw_voters(3, sampler, sm, "s")), 6L)
})

test_that("the index of an alternative must be a whole number", {
  skip_without_lib()
  prof <- profile_build_spatial(.f17_a, .f17_v)
  for (fn in c("is_pareto_efficient", "is_condorcet_consistent",
               "is_majority_consistent")) {
    f <- get(fn)
    expect_identical(
      .f17_err(f(prof, 1.5)),
      paste0(fn, ": alt_index is 1.5, but the profile has 3 alternatives. Enter a ",
             "whole number from 1 to 3.")
    )
    expect_identical(
      .f17_err(f(prof, NA)),
      paste0(fn, ": alt_index is NA, but the profile has 3 alternatives. Enter a ",
             "whole number from 1 to 3.")
    )
    expect_identical(f(prof, 2), f(prof, 2L))
  }
})

# ---------------------------------------------------------------------------
# Option names
# ---------------------------------------------------------------------------

test_that("a number is not read as the position of an option name", {
  skip_without_lib()
  # Before F17 distance_type = 2 returned the Manhattan configuration.
  expect_identical(
    .f17_err(make_dist_config(distance_type = 2)),
    paste0("make_dist_config: unknown distance_type 2. Choose one of: ",
           "euclidean, manhattan, chebyshev, minkowski.")
  )
  expect_identical(
    .f17_err(make_dist_config(distance_type = "city")),
    paste0("make_dist_config: unknown distance_type 'city'. Choose one of: ",
           "euclidean, manhattan, chebyshev, minkowski.")
  )
  expect_identical(
    .f17_err(make_loss_config(loss_type = NULL)),
    "make_loss_config: unknown loss_type NULL. Choose one of: linear, quadratic, gaussian."
  )
  expect_identical(
    .f17_err(make_competition_step_config(kind = 1)),
    paste0("make_competition_step_config: unknown kind 1. Choose one of: ",
           "fixed, random_uniform, share_delta_proportional.")
  )
  expect_identical(
    .f17_err(make_competition_engine_config(seat_rule = 1)),
    paste0("make_competition_engine_config: unknown seat_rule 1. Choose one ",
           "of: plurality_top_k, hare_largest_remainder.")
  )
  expect_identical(
    .f17_err(make_competition_engine_config(boundary_policy = NA)),
    paste0("make_competition_engine_config: unknown boundary_policy NA. ",
           "Choose one of: project_to_box, stay_put, reflect.")
  )
  expect_identical(
    .f17_err(make_competition_engine_config(objective_kind = c("a", "b"))),
    paste0("make_competition_engine_config: unknown objective_kind ",
           "c(\"a\", \"b\"). Choose one of: vote_share, seat_share.")
  )
  expect_identical(
    .f17_err(make_voter_sampler(kind = 1)),
    "make_voter_sampler: unknown kind 1. Choose one of: gaussian, uniform."
  )
  # Every name still gives its own code.
  expect_identical(
    vapply(c("euclidean", "manhattan", "chebyshev", "minkowski"),
           function(x) make_dist_config(x)$distance_type, integer(1),
           USE.NAMES = FALSE),
    0:3
  )
  expect_identical(
    vapply(c("linear", "quadratic", "gaussian"),
           function(x) make_loss_config(x)$loss_type, integer(1),
           USE.NAMES = FALSE),
    0:2
  )
  expect_identical(
    vapply(c("fixed", "random_uniform", "share_delta_proportional"),
           function(x) make_competition_step_config(x)$kind, integer(1),
           USE.NAMES = FALSE),
    0:2
  )
  cfg <- make_competition_engine_config(
    seat_rule = "hare_largest_remainder", boundary_policy = "reflect",
    objective_kind = "seat_share"
  )
  expect_identical(cfg$seat_rule, 1L)
  expect_identical(cfg$boundary_policy, 2L)
  expect_identical(cfg$objective_kind, 1L)
  expect_identical(make_voter_sampler()$kind, 1L)
  expect_identical(make_voter_sampler("uniform")$kind, 0L)
})

test_that("tie_break must be one of its two names", {
  skip_without_lib()
  prof <- profile_build_spatial(.f17_a, .f17_v)
  tb <- function(shown) {
    paste0("tie_break is ", shown,
           ", but it must be \"smallest_index\" or \"random\".")
  }
  expect_identical(.f17_err(plurality_one_winner(prof, tie_break = 5)), tb("5"))
  expect_identical(.f17_err(borda_ranking(prof, tie_break = NULL)), tb("NULL"))
  expect_identical(.f17_err(borda_one_winner(prof, tie_break = "x")), tb("\"x\""))
  expect_identical(.f17_err(rank_by_scores(c(1, 2), tie_break = NA)), tb("NA"))
})

test_that("make_voter_sampler names a missing number", {
  skip_without_lib()
  expect_identical(
    .f17_err(make_voter_sampler("gaussian", stddev = NULL)),
    paste0("make_voter_sampler: stddev must be a single number, but got NULL. ",
           "Supply one number, for example stddev = 1.")
  )
  expect_identical(
    .f17_err(make_voter_sampler("uniform", lo = "a")),
    paste0("make_voter_sampler: lo must be a single number, but got \"a\". ",
           "Supply one number, for example lo = 1.")
  )
})

# ---------------------------------------------------------------------------
# Wrong objects
# ---------------------------------------------------------------------------

test_that("a wrong object is named with the argument it was passed as", {
  skip_without_lib()
  prof <- profile_build_spatial(.f17_a, .f17_v)
  prof_msg <- function(got) {
    paste0("profile must be a Profile object, but got ", got, ". Create one ",
           "with profile_build_spatial() or another profile_ function.")
  }
  ints <- "a integer vector of length 3"
  # Before F17: "$ operator is invalid for atomic vectors".
  expect_identical(.f17_err(is_pareto_efficient(1:3, 1L)), prof_msg(ints))
  expect_identical(.f17_err(is_condorcet_consistent(1:3, 1L)), prof_msg(ints))
  expect_identical(.f17_err(is_majority_consistent(NULL, 1L)), prof_msg("NULL"))
  expect_identical(.f17_err(approval_scores_topk(1:3, 1L)), prof_msg(ints))
  expect_identical(.f17_err(borda_scores("x")), prof_msg("\"x\""))
  expect_identical(
    .f17_err(profile_impartial_culture(3, 3, NULL, "s")),
    paste0("stream_manager must be a StreamManager object, but got NULL. ",
           "Create one with stream_manager(master_seed).")
  )
  expect_identical(
    .f17_err(winset_2d(c(0, 0), .f17_v)$union(prof)),
    paste0("other must be a Winset object, but got an object of class ",
           "'Profile'. Create one with winset_2d().")
  )
})

# ---------------------------------------------------------------------------
# The glue refuses what the R functions refuse
# ---------------------------------------------------------------------------

test_that("a direct .Call does not drop a value or a fraction", {
  skip_without_lib()
  expect_error(
    .Call("r_scs_centroid_2d", c(1, 2, 3), PACKAGE = "socialchoicelab"),
    "A vector of length 3 was supplied where 2 values per item are needed",
    fixed = TRUE
  )
  expect_error(
    .Call("r_scs_core_2d", .f17_v, socialchoicelab:::.dist_cfg(NULL), 2.5,
          PACKAGE = "socialchoicelab"),
    "k must be a single whole number", fixed = TRUE
  )
  expect_error(
    .Call("r_scs_winset_2d", 0, 0, .f17_v, 3L, NA_integer_, socialchoicelab:::.dist_cfg(NULL),
          PACKAGE = "socialchoicelab"),
    "num_samples must be a single whole number", fixed = TRUE
  )
})
