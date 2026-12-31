# test_voting_social.R — Tests for voting rules and social rankings/properties.

# Pure-R data — no C calls at file-load time.
.voters <- c(-1, -1,  1, -1,  1,  1)
.alts   <- c( 0,  0,  2,  0, -2,  0)

# Internal helper: build a fresh profile each time (avoids top-level C call).
.prof <- function() profile_build_spatial(.alts, .voters)

# ---------------------------------------------------------------------------
# Plurality
# ---------------------------------------------------------------------------

test_that("plurality_scores sums to n_voters", {
  skip_without_lib()
  scores <- plurality_scores(.prof())
  expect_identical(sum(scores), 3L)
  expect_identical(names(scores), c("alt1", "alt2", "alt3"))
})

test_that("plurality_all_winners returns non-empty 1-based vector", {
  skip_without_lib()
  winners <- plurality_all_winners(.prof())
  expect_type(winners, "integer")
  expect_gte(length(winners), 1L)
  expect_true(all(winners >= 1L & winners <= 3L))
})

test_that("plurality_one_winner is in plurality_all_winners", {
  skip_without_lib()
  w     <- plurality_one_winner(.prof())
  all_w <- plurality_all_winners(.prof())
  expect_true(w %in% all_w)
})

test_that("plurality_one_winner with random tie-break requires stream args", {
  skip_without_lib()
  expect_error(
    plurality_one_winner(.prof(), tie_break = "random"),
    "requires both"
  )
})

# ---------------------------------------------------------------------------
# Borda
# ---------------------------------------------------------------------------

test_that("borda_scores are non-negative integers", {
  skip_without_lib()
  scores <- borda_scores(.prof())
  expect_type(scores, "integer")
  expect_true(all(scores >= 0L))
  expect_identical(names(scores), c("alt1", "alt2", "alt3"))
})

test_that("borda_ranking is a permutation of 1:n_alts", {
  skip_without_lib()
  ranking <- borda_ranking(.prof())
  expect_identical(sort(ranking), 1:3)
})

test_that("borda_one_winner is in borda_all_winners", {
  skip_without_lib()
  w     <- borda_one_winner(.prof())
  all_w <- borda_all_winners(.prof())
  expect_true(w %in% all_w)
})

# ---------------------------------------------------------------------------
# Anti-plurality
# ---------------------------------------------------------------------------

test_that("antiplurality_scores are non-negative", {
  skip_without_lib()
  scores <- antiplurality_scores(.prof())
  expect_type(scores, "integer")
  expect_true(all(scores >= 0L))
})

test_that("antiplurality_one_winner is in antiplurality_all_winners", {
  skip_without_lib()
  w     <- antiplurality_one_winner(.prof())
  all_w <- antiplurality_all_winners(.prof())
  expect_true(w %in% all_w)
})

# ---------------------------------------------------------------------------
# Scoring rule (Borda weights equivalence)
# ---------------------------------------------------------------------------

test_that("scoring_rule_scores with Borda weights matches borda_scores", {
  skip_without_lib()
  sw    <- c(2.0, 1.0, 0.0)
  sr    <- scoring_rule_scores(.prof(), sw)
  borda <- borda_scores(.prof())
  expect_equal(unname(sr), unname(as.double(borda)), tolerance = 1e-10)
})

test_that("scoring_rule_one_winner is in scoring_rule_all_winners", {
  skip_without_lib()
  sw    <- c(2.0, 1.0, 0.0)
  w     <- scoring_rule_one_winner(.prof(), sw)
  all_w <- scoring_rule_all_winners(.prof(), sw)
  expect_true(w %in% all_w)
})

# ---------------------------------------------------------------------------
# Approval voting — spatial
# ---------------------------------------------------------------------------

test_that("approval_scores_spatial returns non-negative integer vector", {
  skip_without_lib()
  scores <- approval_scores_spatial(.alts, .voters, threshold = 1.5)
  expect_type(scores, "integer")
  expect_true(all(scores >= 0L))
})

test_that("approval_all_winners_spatial entries are 1-based and in range", {
  skip_without_lib()
  winners <- approval_all_winners_spatial(.alts, .voters, threshold = 1.5)
  expect_true(all(winners >= 1L & winners <= 3L))
})

# ---------------------------------------------------------------------------
# Approval voting — top-k
# ---------------------------------------------------------------------------

test_that("approval_scores_topk with k=n_alts gives equal scores", {
  skip_without_lib()
  scores <- approval_scores_topk(.prof(), k = 3L)
  expect_true(all(scores == scores[1]))
})

test_that("approval_scores_topk with k=1 equals plurality_scores", {
  skip_without_lib()
  topk <- approval_scores_topk(.prof(), k = 1L)
  plu  <- plurality_scores(.prof())
  expect_equal(topk, plu)
})

# ---------------------------------------------------------------------------
# rank_by_scores
# ---------------------------------------------------------------------------

test_that("rank_by_scores produces a permutation of 1:n", {
  skip_without_lib()
  scores  <- c(1.5, 0.5, 2.0)
  ranking <- rank_by_scores(scores)
  expect_identical(sort(ranking), 1:3)
  expect_identical(ranking[1], 3L)
})

# ---------------------------------------------------------------------------
# pairwise_ranking_from_matrix
# ---------------------------------------------------------------------------

test_that("pairwise_ranking_from_matrix produces a permutation", {
  skip_without_lib()
  mat     <- pairwise_matrix_2d(.alts, .voters)
  ranking <- pairwise_ranking_from_matrix(mat)
  expect_identical(sort(ranking), 1:3)
})

# ---------------------------------------------------------------------------
# Pareto
# ---------------------------------------------------------------------------

test_that("pareto_set returns non-empty 1-based vector", {
  skip_without_lib()
  ps <- pareto_set(.prof())
  expect_type(ps, "integer")
  expect_gte(length(ps), 1L)
  expect_true(all(ps >= 1L & ps <= 3L))
})

test_that("is_pareto_efficient returns logical", {
  skip_without_lib()
  expect_type(is_pareto_efficient(.prof(), 1L), "logical")
})

test_that("is_pareto_efficient errors on out-of-range alt", {
  skip_without_lib()
  expect_error(
    is_pareto_efficient(.prof(), 0L),
    "is_pareto_efficient: alt_index is 0, but the profile has 3 alternatives. Enter a whole number from 1 to 3.",
    fixed = TRUE
  )
  expect_error(is_pareto_efficient(.prof(), 4L), "alt_index is 4, but the profile has 3",
               fixed = TRUE)
})

test_that("pareto_set and is_pareto_efficient agree", {
  skip_without_lib()
  prof <- .prof()
  ps   <- pareto_set(prof)
  for (i in seq_len(3L)) {
    if (i %in% ps) {
      expect_true(is_pareto_efficient(prof, i))
    } else {
      expect_false(is_pareto_efficient(prof, i))
    }
  }
})

# ---------------------------------------------------------------------------
# Condorcet and majority-selection predicates
# ---------------------------------------------------------------------------

test_that("has_condorcet_winner_profile returns logical", {
  skip_without_lib()
  expect_type(has_condorcet_winner_profile(.prof()), "logical")
})

test_that("condorcet_winner_profile returns 1-based int or NA", {
  skip_without_lib()
  w <- condorcet_winner_profile(.prof())
  expect_true(is.na(w) || (is.integer(w) && w >= 1L && w <= 3L))
})

test_that("has/condorcet_winner_profile agree", {
  skip_without_lib()
  prof  <- .prof()
  has_w <- has_condorcet_winner_profile(prof)
  w     <- condorcet_winner_profile(prof)
  if (has_w) {
    expect_false(is.na(w))
  } else {
    expect_true(is.na(w))
  }
})

# A cycle: voter 1 A>B>C, voter 2 B>C>A, voter 3 C>A>B. No Condorcet winner.
.cycle_prof <- function() {
  profile_from_utility_matrix(c(3, 2, 1, 1, 3, 2, 2, 1, 3),
                              n_voters = 3L, n_alts = 3L)
}

# Review finding S02c-004: an alternative that does not exist is an error, with
# the same sentence as in Python apart from the argument name and numbering.
test_that("is_condorcet_consistent errors on out-of-range alt", {
  skip_without_lib()
  for (prof in list(.prof(), .cycle_prof())) {
    expect_error(
      is_condorcet_consistent(prof, 0L),
      "is_condorcet_consistent: alt_index is 0, but the profile has 3 alternatives. Enter a whole number from 1 to 3.",
      fixed = TRUE
    )
    expect_error(is_condorcet_consistent(prof, 4L),
                 "alt_index is 4, but the profile has 3", fixed = TRUE)
    expect_error(is_condorcet_consistent(prof, 100L),
                 "alt_index is 100, but the profile has 3", fixed = TRUE)
  }
})

test_that("is_majority_consistent errors on out-of-range alt", {
  skip_without_lib()
  for (prof in list(.prof(), .cycle_prof())) {
    expect_error(
      is_majority_consistent(prof, 0L),
      "is_majority_consistent: alt_index is 0, but the profile has 3 alternatives. Enter a whole number from 1 to 3.",
      fixed = TRUE
    )
    expect_error(is_majority_consistent(prof, 4L),
                 "alt_index is 4, but the profile has 3", fixed = TRUE)
    expect_error(is_majority_consistent(prof, 100L),
                 "alt_index is 100, but the profile has 3", fixed = TRUE)
  }
})

# The majority criterion (Felsenthal 2012, section 3.2.1.3; owner decision Q28):
# an alternative ranked first by more than half of the voters must win.

# 2 voters B>A>C, 2 voters C>A>B, 1 voter A>B>C. A is the Condorcet winner and
# no alternative is first for more than half of the voters (review finding
# S02c-003). This profile tells the two predicates apart.
.no_first_majority_prof <- function() {
  profile_from_utility_matrix(
    c(2, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 3, 3, 2, 1),
    n_voters = 5L, n_alts = 3L
  )
}

test_that("is_majority_consistent is TRUE only for a first-place majority alternative", {
  skip_without_lib()
  # Voters 1 and 3 rank A first, voter 2 ranks B first: A has 2 of 3.
  prof <- profile_from_utility_matrix(c(3, 2, 1, 2, 3, 1, 3, 2, 1),
                                      n_voters = 3L, n_alts = 3L)
  expect_true(is_majority_consistent(prof, 1L))
  expect_false(is_majority_consistent(prof, 2L))
  expect_false(is_majority_consistent(prof, 3L))
})

test_that("both predicates pass every alternative on a cycle", {
  skip_without_lib()
  prof <- .cycle_prof()
  expect_true(is.na(condorcet_winner_profile(prof)))
  for (i in 1:3) {
    expect_true(is_condorcet_consistent(prof, i))
    expect_true(is_majority_consistent(prof, i))
  }
})

test_that("the two predicates differ when the Condorcet winner has no first-place majority", {
  skip_without_lib()
  prof <- .no_first_majority_prof()
  expect_identical(condorcet_winner_profile(prof), 1L)
  expect_true(is_condorcet_consistent(prof, 1L))
  expect_false(is_condorcet_consistent(prof, 2L))
  expect_false(is_condorcet_consistent(prof, 3L))
  for (i in 1:3) {
    expect_true(is_majority_consistent(prof, i))
  }
})

test_that("exactly half of the voters is not a first-place majority", {
  skip_without_lib()
  # Voters 1 and 2 A>B>C, voter 3 B>C>A, voter 4 C>B>A: A is first for 2 of 4.
  prof <- profile_from_utility_matrix(c(3, 2, 1, 3, 2, 1, 1, 3, 2, 1, 2, 3),
                                      n_voters = 4L, n_alts = 3L)
  for (i in 1:3) {
    expect_true(is_majority_consistent(prof, i))
  }
})

test_that("is_condorcet_consistent implies is_majority_consistent", {
  skip_without_lib()
  for (prof in list(.prof(), .cycle_prof(), .no_first_majority_prof())) {
    for (i in 1:3) {
      if (is_condorcet_consistent(prof, i)) {
        expect_true(is_majority_consistent(prof, i))
      }
    }
  }
})

# ---------------------------------------------------------------------------
# Review package F18 (finding S02c-005): a scoring rule does not depend on
# the order of the voters. The same test is in
# python/tests/test_scoring_rule_order.py.
# ---------------------------------------------------------------------------

test_that("scoring rule winners do not change with the order of the voters", {
  skip_without_lib()
  # The three-voter cycle 1 2 3, 2 3 1, 3 1 2: each alternative is ranked
  # once in every position, so all three are exactly tied. Row i holds voter
  # i's utilities; a higher utility is a better rank.
  ballots <- rbind(c(3, 2, 1), c(1, 3, 2), c(2, 1, 3))
  weights <- c(0.3, 0.2, 0.1)
  orders <- list(c(1, 2, 3), c(1, 3, 2), c(2, 1, 3), c(2, 3, 1), c(3, 1, 2),
                 c(3, 2, 1))
  first <- NULL
  for (o in orders) {
    prof <- profile_from_utility_matrix(ballots[o, ], 3, 3)
    scores <- scoring_rule_scores(prof, weights)
    if (is.null(first)) first <- scores
    expect_identical(scores, first)
    expect_identical(unname(scores[1]), unname(scores[2]))
    expect_identical(unname(scores[2]), unname(scores[3]))
    # Before F18 the winners were 1 3, 1 2 or 2 3, depending on the order.
    expect_identical(scoring_rule_all_winners(prof, weights), 1:3)
    expect_identical(scoring_rule_one_winner(prof, weights), 1L)
  }
})

test_that("scoring rule sums that are equal as real numbers are a tie", {
  skip_without_lib()
  # Alternative 1 scores 0.2 + 0.1 and alternative 2 scores 0.3 + 0. Both are
  # 0.3 as real numbers; in floating point they differ in the last digit.
  ballots <- rbind(c(3, 4, 2, 1), c(2, 1, 3, 4))
  prof <- profile_from_utility_matrix(ballots, 2, 4)
  expect_identical(scoring_rule_all_winners(prof, c(0.3, 0.2, 0.1, 0)), 1:4)
  # A clear difference is not a tie.
  two <- profile_from_utility_matrix(rbind(c(2, 1), c(2, 1)), 2, 2)
  expect_identical(scoring_rule_all_winners(two, c(1.000001, 1)), 1L)
})
