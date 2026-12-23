"""Review package F18 (finding S02c-005): a scoring rule does not depend on
the order of the voters.

The same tests are in r/tests/testthat/test_voting_social.R.
"""

import itertools

import numpy as np

import socialchoicelab as scl

# The three-voter cycle 0 1 2, 1 2 0, 2 0 1: each alternative is ranked once
# in every position, so all three are exactly tied. Row i holds voter i's
# utilities; a higher utility is a better rank.
BALLOTS = np.array([[3.0, 2.0, 1.0], [1.0, 3.0, 2.0], [2.0, 1.0, 3.0]])
WEIGHTS = [0.3, 0.2, 0.1]


def test_scoring_rule_winners_do_not_change_with_the_order_of_the_voters():
    first = None
    for order in itertools.permutations(range(3)):
        prof = scl.profile_from_utility_matrix(BALLOTS[list(order)], 3, 3)
        scores = scl.scoring_rule_scores(prof, WEIGHTS).tolist()
        if first is None:
            first = scores
        assert scores == first
        assert scores[0] == scores[1] == scores[2]
        # Before F18 the winners were [0, 2], [0, 1] or [1, 2], depending on
        # the order.
        assert scl.scoring_rule_all_winners(prof, WEIGHTS).tolist() == [0, 1, 2]
        assert scl.scoring_rule_one_winner(prof, WEIGHTS) == 0


def test_scoring_rule_sums_equal_as_real_numbers_are_a_tie():
    # Alternative 0 scores 0.2 + 0.1 and alternative 1 scores 0.3 + 0. Both
    # are 0.3 as real numbers; in floating point they differ in the last digit.
    ballots = np.array([[3.0, 4.0, 2.0, 1.0], [2.0, 1.0, 3.0, 4.0]])
    prof = scl.profile_from_utility_matrix(ballots, 2, 4)
    assert scl.scoring_rule_all_winners(prof, [0.3, 0.2, 0.1, 0.0]).tolist() == [0, 1, 2, 3]
    # A clear difference is not a tie.
    two = scl.profile_from_utility_matrix(np.array([[2.0, 1.0], [2.0, 1.0]]), 2, 2)
    assert scl.scoring_rule_all_winners(two, [1.000001, 1.0]).tolist() == [0]
