# test_copeland_definition.R: Copeland scores, one definition (review package
# F29, owner answer Q27).
#
# The score is wins minus losses (Zwicker 2016, equation 2.2). With
# k = "simple" an alternative beats another when more voters prefer it than
# prefer the other; a voter at the same distance from both counts for neither
# side. With a whole number k an alternative beats another when at least k
# voters prefer it, and a pair in which both reach k changes neither score.
#
# The expected numbers were worked out by hand from the vote counts in the
# comments. The same cases are in python/tests/test_copeland_definition.py
# (Python indexes from 0).

# 8 voters, 5 alternatives. Voters preferring the first alternative of the
# pair : voters preferring the second (alternatives numbered from 1):
#   1-2 3:4 (one voter equidistant)   1-3 7:0   1-4 8:0   1-5 5:3
#   2-3 8:0   2-4 8:0   2-5 6:2   3-4 7:1   3-5 3:5   4-5 3:5
.f29_voters <- c(0, -2, -2, 2, -3, 1, -3, -3, -3, 3, 1, -2, -2, 2, -2, 0)
.f29_alts   <- c(0, 2, 0, 0, 2, 2, 2, 3, 1, -1)

# 4 voters at x = (0, 0), 3 at y = (2, 0), 1 at the same distance from both.
.f29_pair_alts   <- c(0, 0, 2, 0)
.f29_pair_voters <- c(0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 2, 0, 1, 5)

.f29_scores <- function(...) unname(copeland_scores_2d(...))

test_that("simple majority scores", {
  skip_without_lib()
  expect_identical(.f29_scores(.f29_alts, .f29_voters), c(2L, 4L, -2L, -4L, 0L))
  expect_identical(copeland_winner_2d(.f29_alts, .f29_voters), 2L)
})

test_that("pairwise ranking is the order of the scores", {
  skip_without_lib()
  mat     <- pairwise_matrix_2d(.f29_alts, .f29_voters)
  ranking <- pairwise_ranking_from_matrix(mat)
  expect_identical(ranking, c(2L, 1L, 5L, 3L, 4L))
  scores <- .f29_scores(.f29_alts, .f29_voters)
  # Highest score first; equal scores by smaller index.
  expect_identical(ranking, order(-scores, seq_along(scores)))
})

test_that("a whole number k needs at least k voters", {
  skip_without_lib()
  expect_identical(.f29_scores(.f29_alts, .f29_voters, k = 5), c(3L, 3L, -2L, -4L, 0L))
  expect_identical(.f29_scores(.f29_alts, .f29_voters, k = 6), c(2L, 3L, -1L, -3L, -1L))
  expect_identical(.f29_scores(.f29_alts, .f29_voters, k = 8), c(1L, 2L, -1L, -2L, 0L))
})

test_that("a pair in which both reach k changes neither score", {
  skip_without_lib()
  expect_identical(.f29_scores(.f29_alts, .f29_voters, k = 1), c(2L, 2L, -2L, -2L, 0L))
  # One voter at each alternative, k = 1, either order of the list.
  expect_identical(.f29_scores(c(0, 0, 2, 0), c(0, 0, 2, 0), k = 1), c(0L, 0L))
  expect_identical(.f29_scores(c(2, 0, 0, 0), c(0, 0, 2, 0), k = 1), c(0L, 0L))
})

test_that("an equidistant voter counts for neither side", {
  skip_without_lib()
  expect_identical(.f29_scores(.f29_pair_alts, .f29_pair_voters), c(1L, -1L))
  expect_identical(.f29_scores(.f29_pair_alts, .f29_pair_voters, k = 5), c(0L, 0L))
  expect_identical(.f29_scores(.f29_pair_alts, .f29_pair_voters, k = 4), c(1L, -1L))
  expect_identical(copeland_winner_2d(.f29_pair_alts, .f29_pair_voters), 1L)
})

test_that("the distance metric decides the pair", {
  skip_without_lib()
  # Voter at the origin; x = (1, 1), y = (1.7, 0). Euclidean: 1.414 < 1.7,
  # the voter prefers x. Manhattan: 2 > 1.7, the voter prefers y.
  alts   <- c(1, 1, 1.7, 0)
  voters <- c(0, 0)
  expect_identical(.f29_scores(alts, voters), c(1L, -1L))
  manhattan <- make_dist_config(distance_type = "manhattan")
  expect_identical(.f29_scores(alts, voters, manhattan), c(-1L, 1L))
})

test_that("the ranking scores wins minus losses when a pair ties", {
  skip_without_lib()
  # b (index 1) beats c; a (index 2) beats b; a and c tie. Scores: b = 0,
  # a = 1, c = -1, so the order is a, b, c. Counting wins only put b first.
  mat <- matrix(c(0L, -1L, 1L,
                  1L,  0L, 0L,
                 -1L,  0L, 0L), nrow = 3L, byrow = TRUE)
  expect_identical(pairwise_ranking_from_matrix(mat), c(2L, 1L, 3L))
})
