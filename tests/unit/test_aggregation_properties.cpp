// Copyright (C) 2026 The SocialChoiceLab Authors.
// SPDX-License-Identifier: GPL-3.0-or-later

// Tests for Phases W1–W3: social rankings, Pareto efficiency, and
// Condorcet / majority consistency.

#include <gtest/gtest.h>
#include <socialchoicelab/aggregation/borda.h>
#include <socialchoicelab/aggregation/condorcet_consistency.h>
#include <socialchoicelab/aggregation/pareto.h>
#include <socialchoicelab/aggregation/plurality.h>
#include <socialchoicelab/aggregation/social_ranking.h>

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <vector>

using socialchoicelab::aggregation::borda_scores;
using socialchoicelab::aggregation::condorcet_winner_profile;
using socialchoicelab::aggregation::has_condorcet_winner_profile;
using socialchoicelab::aggregation::is_condorcet_consistent;
using socialchoicelab::aggregation::is_majority_consistent;
using socialchoicelab::aggregation::is_pareto_efficient;
using socialchoicelab::aggregation::pairwise_ranking;
using socialchoicelab::aggregation::pareto_dominates;
using socialchoicelab::aggregation::pareto_set;
using socialchoicelab::aggregation::Profile;
using socialchoicelab::aggregation::rank_by_scores;
using socialchoicelab::aggregation::TieBreak;
using socialchoicelab::core::rng::PRNG;

// ---------------------------------------------------------------------------
// Shared profiles
// ---------------------------------------------------------------------------

// A(0) is the Condorcet winner.
//   V1: A > B > C   V2: A > C > B   V3: B > A > C
static Profile make_condorcet_profile() {
  Profile p;
  p.n_voters = 3;
  p.n_alts = 3;
  p.rankings = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}};
  return p;
}

// Cycle: A > B > C > A.
static Profile make_cycle_profile() {
  Profile p;
  p.n_voters = 3;
  p.n_alts = 3;
  p.rankings = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}};
  return p;
}

// Dominated alternative: C is last for all voters.
//   V1: A > B > C   V2: B > A > C
static Profile make_dominated_profile() {
  Profile p;
  p.n_voters = 2;
  p.n_alts = 3;
  p.rankings = {{0, 1, 2}, {1, 0, 2}};
  return p;
}

// ---------------------------------------------------------------------------
// W1 — rank_by_scores
// ---------------------------------------------------------------------------

TEST(RankByScores, DescendingOrder_SmallestIndex) {
  const std::vector<double> scores = {3.0, 1.0, 2.0};
  const auto ranking = rank_by_scores(scores, TieBreak::kSmallestIndex);
  EXPECT_EQ(ranking[0], 0);  // score 3 → first
  EXPECT_EQ(ranking[1], 2);  // score 2 → second
  EXPECT_EQ(ranking[2], 1);  // score 1 → last
}

TEST(RankByScores, Ties_SmallestIndex_AscendingWithinGroup) {
  // scores: A=5, B=5, C=3 → tied group {A,B} ordered by index.
  const std::vector<double> scores = {5.0, 5.0, 3.0};
  const auto ranking = rank_by_scores(scores, TieBreak::kSmallestIndex);
  EXPECT_EQ(ranking[0], 0);
  EXPECT_EQ(ranking[1], 1);
  EXPECT_EQ(ranking[2], 2);
}

TEST(RankByScores, Random_NeedsProng) {
  EXPECT_THROW(rank_by_scores({1.0, 1.0}, TieBreak::kRandom, nullptr),
               std::invalid_argument);
}

// Review package F18 (finding S02c-006): before F18 a NaN score made
// rank_by_scores loop for ever, because NaN is not equal to itself.
TEST(RankByScores, NonFiniteScore_Throws) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();
  try {
    (void)rank_by_scores({1.0, nan, 0.5}, TieBreak::kSmallestIndex);
    FAIL() << "expected std::invalid_argument";
  } catch (const std::invalid_argument& e) {
    EXPECT_STREQ(e.what(),
                 "rank_by_scores: the score at index 1 is not a finite number "
                 "(NaN or infinite). Supply a finite score for every "
                 "alternative.");
  }
  EXPECT_THROW((void)rank_by_scores({inf, 1.0}, TieBreak::kSmallestIndex),
               std::invalid_argument);
  EXPECT_THROW((void)rank_by_scores({1.0, 2.0, -inf}, TieBreak::kSmallestIndex),
               std::invalid_argument);
}

TEST(RankByScores, Empty_ReturnsEmpty) {
  EXPECT_TRUE(rank_by_scores({}, TieBreak::kSmallestIndex).empty());
}

TEST(RankByScores, ConsistentWithBordaOneWinner) {
  const auto p = make_condorcet_profile();
  const auto scores = borda_scores(p);
  const std::vector<double> dscore(scores.begin(), scores.end());
  const auto ranking = rank_by_scores(dscore, TieBreak::kSmallestIndex);
  // First element of ranking should match borda_one_winner with kSmallestIndex.
  EXPECT_EQ(ranking[0], borda_one_winner(p, TieBreak::kSmallestIndex));
}

// W1 — pairwise_ranking tested in integration tests (needs geometry layer).

// ---------------------------------------------------------------------------
// W2 — Pareto efficiency
// ---------------------------------------------------------------------------

TEST(Pareto, Dominates_ClearlyDominated) {
  const auto p = make_dominated_profile();
  // C is ranked last by both voters; A and B are not all-last.
  // A Pareto-dominates C? V1: A>C (pos 0<2), V2: A>C (pos 1<2). Yes.
  EXPECT_TRUE(pareto_dominates(p, 0, 2));
  // B Pareto-dominates C? V1: B>C (pos 1<2), V2: B>C (pos 0<2). Yes.
  EXPECT_TRUE(pareto_dominates(p, 1, 2));
  // A does not Pareto-dominate B: V2 prefers B over A (pos 0<1).
  EXPECT_FALSE(pareto_dominates(p, 0, 1));
}

TEST(Pareto, Dominates_SameAlternative_False) {
  const auto p = make_condorcet_profile();
  EXPECT_FALSE(pareto_dominates(p, 0, 0));
}

TEST(Pareto, Dominates_OutOfRange_Throws) {
  const auto p = make_condorcet_profile();
  EXPECT_THROW(pareto_dominates(p, -1, 0), std::invalid_argument);
  EXPECT_THROW(pareto_dominates(p, 0, 99), std::invalid_argument);
}

TEST(Pareto, Set_DominatedAlternativeExcluded) {
  const auto p = make_dominated_profile();
  const auto ps = pareto_set(p);
  // C (index 2) is Pareto-dominated; A and B are not.
  EXPECT_EQ(ps, (std::vector<int>{0, 1}));
}

TEST(Pareto, Set_CycleProfile_AllEfficient) {
  // In the Condorcet cycle each voter has a different most-preferred alt,
  // so no alternative is unanimously dominated.
  const auto p = make_cycle_profile();
  const auto ps = pareto_set(p);
  EXPECT_EQ(static_cast<int>(ps.size()), 3);
}

TEST(Pareto, Set_NonEmpty) {
  // Pareto set is always non-empty.
  for (const auto& p : {make_condorcet_profile(), make_cycle_profile(),
                        make_dominated_profile()}) {
    EXPECT_FALSE(pareto_set(p).empty());
  }
}

TEST(Pareto, CondorcetWinner_IsEfficient) {
  const auto p = make_condorcet_profile();
  // A (index 0) is the Condorcet winner; must be Pareto efficient.
  EXPECT_TRUE(is_pareto_efficient(p, 0));
}

TEST(Pareto, IsEfficient_OutOfRange_Throws) {
  const auto p = make_condorcet_profile();
  EXPECT_THROW(is_pareto_efficient(p, -1), std::invalid_argument);
  EXPECT_THROW(is_pareto_efficient(p, 99), std::invalid_argument);
}

// ---------------------------------------------------------------------------
// W3 — Condorcet and majority consistency
// ---------------------------------------------------------------------------

TEST(CondorcetConsistency, HasCondorcetWinner_CondorcetProfile) {
  EXPECT_TRUE(has_condorcet_winner_profile(make_condorcet_profile()));
}

TEST(CondorcetConsistency, HasCondorcetWinner_CycleProfile_False) {
  EXPECT_FALSE(has_condorcet_winner_profile(make_cycle_profile()));
}

TEST(CondorcetConsistency, CondorcetWinnerProfile_IdentifiesCorrectWinner) {
  const auto cw = condorcet_winner_profile(make_condorcet_profile());
  ASSERT_TRUE(cw.has_value());
  EXPECT_EQ(*cw, 0);  // A is the Condorcet winner
}

TEST(CondorcetConsistency, CondorcetWinnerProfile_CycleIsNullopt) {
  EXPECT_FALSE(condorcet_winner_profile(make_cycle_profile()).has_value());
}

TEST(CondorcetConsistency, IsCondorcetConsistent_TrueForCWWinner) {
  const auto p = make_condorcet_profile();
  EXPECT_TRUE(is_condorcet_consistent(p, 0));   // A is CW
  EXPECT_FALSE(is_condorcet_consistent(p, 1));  // B is not CW
}

TEST(CondorcetConsistency, IsCondorcetConsistent_TrueForAnyone_NoCW) {
  // No Condorcet winner → vacuously consistent for any candidate.
  const auto p = make_cycle_profile();
  EXPECT_TRUE(is_condorcet_consistent(p, 0));
  EXPECT_TRUE(is_condorcet_consistent(p, 1));
  EXPECT_TRUE(is_condorcet_consistent(p, 2));
}

// The majority criterion (Felsenthal 2012, section 3.2.1.3; owner decision
// Q28): an alternative ranked first by more than half of the voters must win.
TEST(CondorcetConsistency, IsMajorityConsistent_TrueForFirstPlaceMajority) {
  // A is first for 2 of the 3 voters.
  EXPECT_TRUE(is_majority_consistent(make_condorcet_profile(), 0));
}

TEST(CondorcetConsistency, IsMajorityConsistent_FalseForOthers) {
  // A is first for 2 of the 3 voters, so B and C contradict the criterion.
  EXPECT_FALSE(is_majority_consistent(make_condorcet_profile(), 1));
  EXPECT_FALSE(is_majority_consistent(make_condorcet_profile(), 2));
}

TEST(CondorcetConsistency,
     IsMajorityConsistent_TrueForAll_NoFirstPlaceMajority) {
  // Each alternative is first for 1 of the 3 voters: no first-place majority,
  // so the criterion asks nothing and every alternative passes.
  const auto p = make_cycle_profile();
  EXPECT_TRUE(is_majority_consistent(p, 0));
  EXPECT_TRUE(is_majority_consistent(p, 1));
  EXPECT_TRUE(is_majority_consistent(p, 2));
}

TEST(CondorcetConsistency, IsMajorityConsistent_ExactlyHalfIsNotAMajority) {
  // A is first for 2 of 4 voters. Half is not more than half.
  Profile p;
  p.n_voters = 4;
  p.n_alts = 3;
  p.rankings = {{0, 1, 2}, {0, 1, 2}, {1, 2, 0}, {2, 1, 0}};
  EXPECT_TRUE(is_majority_consistent(p, 0));
  EXPECT_TRUE(is_majority_consistent(p, 1));
  EXPECT_TRUE(is_majority_consistent(p, 2));
}

// An index that names no alternative is refused, with or without a Condorcet
// winner in the profile (review findings S02c-004, S04d-006).
TEST(CondorcetConsistency, IsCondorcetConsistent_OutOfRange_Throws) {
  for (const auto& p : {make_condorcet_profile(), make_cycle_profile()}) {
    EXPECT_THROW((void)is_condorcet_consistent(p, -1), std::invalid_argument);
    EXPECT_THROW((void)is_condorcet_consistent(p, p.n_alts),
                 std::invalid_argument);
    EXPECT_THROW((void)is_condorcet_consistent(p, 99), std::invalid_argument);
  }
}

TEST(CondorcetConsistency, IsMajorityConsistent_OutOfRange_Throws) {
  for (const auto& p : {make_condorcet_profile(), make_cycle_profile()}) {
    EXPECT_THROW((void)is_majority_consistent(p, -1), std::invalid_argument);
    EXPECT_THROW((void)is_majority_consistent(p, p.n_alts),
                 std::invalid_argument);
    EXPECT_THROW((void)is_majority_consistent(p, 99), std::invalid_argument);
  }
}

TEST(CondorcetConsistency, OutOfRange_MessageNamesTheValueAndTheRange) {
  const auto p = make_condorcet_profile();
  try {
    (void)is_majority_consistent(p, 99);
    FAIL() << "expected std::invalid_argument";
  } catch (const std::invalid_argument& e) {
    EXPECT_STREQ(e.what(),
                 "is_majority_consistent: winner=99 is out of range [0, 3). "
                 "Enter a value between 0 and 2.");
  }
}

// The profile that tells the two properties apart (review finding S02c-003):
//   2 voters: B > A > C   2 voters: C > A > B   1 voter: A > B > C
// A is the Condorcet winner (A beats B 3-2 and C 3-2). No alternative is
// first for more than half of the voters (A 1, B 2, C 2).
static Profile make_condorcet_winner_without_first_place_majority() {
  Profile p;
  p.n_voters = 5;
  p.n_alts = 3;
  p.rankings = {{1, 0, 2}, {1, 0, 2}, {2, 0, 1}, {2, 0, 1}, {0, 1, 2}};
  return p;
}

TEST(CondorcetConsistency, MajorityAndCondorcetConsistency_Differ) {
  const auto p = make_condorcet_winner_without_first_place_majority();
  EXPECT_TRUE(is_condorcet_consistent(p, 0));
  EXPECT_FALSE(is_condorcet_consistent(p, 1));
  EXPECT_FALSE(is_condorcet_consistent(p, 2));
  // Plurality satisfies the majority criterion and may elect B or C here.
  EXPECT_TRUE(is_majority_consistent(p, 0));
  EXPECT_TRUE(is_majority_consistent(p, 1));
  EXPECT_TRUE(is_majority_consistent(p, 2));
}

TEST(CondorcetConsistency, CondorcetConsistency_ImpliesMajorityConsistency) {
  // An alternative first for more than half of the voters is the Condorcet
  // winner, so is_condorcet_consistent(p, w) implies
  // is_majority_consistent(p, w). The reverse fails on the third profile.
  for (const auto& p : {make_condorcet_profile(), make_cycle_profile(),
                        make_condorcet_winner_without_first_place_majority()}) {
    for (int w = 0; w < p.n_alts; ++w) {
      if (is_condorcet_consistent(p, w)) {
        EXPECT_TRUE(is_majority_consistent(p, w));
      }
    }
  }
}

TEST(CondorcetConsistency, PluralityWinner_IsMajorityConsistent) {
  // Plurality satisfies the majority criterion: its winner has the most
  // first places, so it is the first-place majority alternative when one
  // exists. Checked on a profile with a first-place majority and on two
  // without one.
  for (const auto& p : {make_condorcet_profile(), make_cycle_profile(),
                        make_condorcet_winner_without_first_place_majority()}) {
    const int plur_w = plurality_one_winner(p, TieBreak::kSmallestIndex);
    EXPECT_TRUE(is_majority_consistent(p, plur_w));
  }
}
