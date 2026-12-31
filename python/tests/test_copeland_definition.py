"""Copeland scores: one definition (review package F29, owner answer Q27).

The score is wins minus losses (Zwicker 2016, equation 2.2). With
k="simple" an alternative beats another when more voters prefer it than
prefer the other; a voter at the same distance from both counts for neither
side. With a whole number k an alternative beats another when at least k
voters prefer it, and a pair in which both reach k changes neither score.

The expected numbers were worked out by hand from the vote counts in the
comments. The same cases are in
r/tests/testthat/test_copeland_definition.R (R indexes from 1).
"""

import numpy as np

import socialchoicelab as scl

# 8 voters, 5 alternatives. Voters preferring the first alternative of the
# pair : voters preferring the second:
#   0-1 3:4 (one voter equidistant)   0-2 7:0   0-3 8:0   0-4 5:3
#   1-2 8:0   1-3 8:0   1-4 6:2   2-3 7:1   2-4 3:5   3-4 3:5
_VOTERS = [0, -2, -2, 2, -3, 1, -3, -3, -3, 3, 1, -2, -2, 2, -2, 0]
_ALTS = [0, 2, 0, 0, 2, 2, 2, 3, 1, -1]

# 4 voters at x = (0, 0), 3 at y = (2, 0), 1 at the same distance from both.
_PAIR_ALTS = [0, 0, 2, 0]
_PAIR_VOTERS = [0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 2, 0, 2, 0, 1, 5]


def test_simple_majority_scores():
    scores = scl.copeland_scores_2d(_ALTS, _VOTERS)
    assert scores.tolist() == [2, 4, -2, -4, 0]
    assert scl.copeland_winner_2d(_ALTS, _VOTERS) == 1


def test_pairwise_ranking_is_the_order_of_the_scores():
    mat = scl.pairwise_matrix_2d(_ALTS, _VOTERS)
    ranking = scl.pairwise_ranking_from_matrix(mat)
    assert ranking.tolist() == [1, 0, 4, 2, 3]
    scores = scl.copeland_scores_2d(_ALTS, _VOTERS)
    # Highest score first; equal scores by smaller index.
    order = sorted(range(5), key=lambda i: (-int(scores[i]), i))
    assert ranking.tolist() == order


def test_whole_number_k_needs_at_least_k_voters():
    assert scl.copeland_scores_2d(_ALTS, _VOTERS, k=5).tolist() == [3, 3, -2, -4, 0]
    assert scl.copeland_scores_2d(_ALTS, _VOTERS, k=6).tolist() == [2, 3, -1, -3, -1]
    assert scl.copeland_scores_2d(_ALTS, _VOTERS, k=8).tolist() == [1, 2, -1, -2, 0]


def test_pair_in_which_both_reach_k_changes_neither_score():
    assert scl.copeland_scores_2d(_ALTS, _VOTERS, k=1).tolist() == [2, 2, -2, -2, 0]
    # One voter at each alternative, k = 1, either order of the list.
    assert scl.copeland_scores_2d([0, 0, 2, 0], [0, 0, 2, 0], k=1).tolist() == [0, 0]
    assert scl.copeland_scores_2d([2, 0, 0, 0], [0, 0, 2, 0], k=1).tolist() == [0, 0]


def test_equidistant_voter_counts_for_neither_side():
    assert scl.copeland_scores_2d(_PAIR_ALTS, _PAIR_VOTERS).tolist() == [1, -1]
    assert scl.copeland_scores_2d(_PAIR_ALTS, _PAIR_VOTERS, k=5).tolist() == [0, 0]
    assert scl.copeland_scores_2d(_PAIR_ALTS, _PAIR_VOTERS, k=4).tolist() == [1, -1]
    assert scl.copeland_winner_2d(_PAIR_ALTS, _PAIR_VOTERS) == 0


def test_distance_metric_decides_the_pair():
    # Voter at the origin; x = (1, 1), y = (1.7, 0). Euclidean: 1.414 < 1.7,
    # the voter prefers x. Manhattan: 2 > 1.7, the voter prefers y.
    alts = [1, 1, 1.7, 0]
    voters = [0, 0]
    assert scl.copeland_scores_2d(alts, voters).tolist() == [1, -1]
    manhattan = scl.make_dist_config(distance_type="manhattan")
    assert scl.copeland_scores_2d(alts, voters, manhattan).tolist() == [-1, 1]


def test_ranking_scores_wins_minus_losses_when_a_pair_ties():
    # b (index 0) beats c; a (index 1) beats b; a and c tie. Scores: b = 0,
    # a = 1, c = -1, so the order is a, b, c. Counting wins only put b first.
    mat = np.array([[0, -1, 1], [1, 0, 0], [-1, 0, 0]], dtype=np.int32)
    assert scl.pairwise_ranking_from_matrix(mat).tolist() == [1, 0, 2]
