"""Wrong lengths and empty settings give an error.

Review package F02 (findings S05b-001 to S05b-004, S05a-003, S05c-001,
S05d-001, S06b-004).  Before the fix the weighted functions read ``weights``
past its end when it was shorter than the number of voters, and returned a
result computed from memory next to the array.  Each call must now raise an
error that says what was wrong.

The R tests in ``r/tests/testthat/test_malformed_input.R`` check the same
cases; keep the two files in step.  Where the message text is shared between
the languages, both files compare against the same literal string.
"""

from __future__ import annotations

import math

import re

import numpy as np
import pytest

import socialchoicelab as scl

# ---------------------------------------------------------------------------
# Settings: a value must be one number
# ---------------------------------------------------------------------------

_CFG_CASES = [
    ("loss_sensitivity_none",
     lambda: scl.distance_to_utility(1.0, scl.LossConfig(sensitivity=None))),
    ("loss_sensitivity_empty",
     lambda: scl.distance_to_utility(1.0, scl.LossConfig(sensitivity=[]))),
    ("loss_sensitivity_nan",
     lambda: scl.distance_to_utility(1.0, scl.LossConfig(sensitivity=math.nan))),
    ("loss_sensitivity_two",
     lambda: scl.distance_to_utility(1.0, scl.LossConfig(sensitivity=[1.0, 2.0]))),
    ("loss_steepness_none",
     lambda: scl.distance_to_utility(1.0, scl.LossConfig(steepness=None))),
    ("dist_order_p_none",
     lambda: scl.calculate_distance([0, 0], [1, 1], scl.DistanceConfig(order_p=None))),
    ("dist_order_p_empty",
     lambda: scl.calculate_distance([0, 0], [1, 1], scl.DistanceConfig(order_p=[]))),
    ("step_fixed_none",
     lambda: _run(engine_config=scl.CompetitionEngineConfig(
         step_config=scl.CompetitionStepConfig(fixed_step_size=None)))),
    ("term_epsilon_none",
     lambda: _run(engine_config=scl.CompetitionEngineConfig(
         termination=scl.CompetitionTerminationConfig(position_epsilon=None)))),
]

_VOTERS_1D = np.array([[0.2], [0.5], [0.8]])


def _run(positions=None, kinds=("sticker", "sticker"), voters=_VOTERS_1D, **kwargs):
    if positions is None:
        positions = np.array([[0.1], [0.9]])
    return scl.competition_run(positions, list(kinds), voters, **kwargs)


def _run_experiment(positions=None, kinds=("sticker", "sticker"), voters=_VOTERS_1D, **kwargs):
    if positions is None:
        positions = np.array([[0.1], [0.9]])
    return scl.competition_run_experiment(positions, list(kinds), voters, num_runs=2, **kwargs)


@pytest.mark.parametrize("name,call", _CFG_CASES, ids=[c[0] for c in _CFG_CASES])
def test_settings_value_is_rejected_with_a_clear_message(name, call):
    with pytest.raises(ValueError) as info:
        call()
    msg = str(info.value)
    assert "must be a single number, but got" in msg
    assert "Supply one number" in msg


def test_settings_message_names_the_class_the_field_and_the_value():
    with pytest.raises(ValueError) as info:
        scl.distance_to_utility(1.0, scl.LossConfig(sensitivity=None))
    # R gives the same sentence with "make_loss_config" and "NULL".
    assert str(info.value) == (
        "LossConfig: sensitivity must be a single number, but got None. "
        "Supply one number, for example sensitivity = 1."
    )


def test_settings_empty_or_bad_weights_are_rejected():
    with pytest.raises(ValueError, match="dist_config has 0 salience weights"):
        scl.calculate_distance([0.0, 0.0], [3.0, 4.0], scl.DistanceConfig(salience_weights=[]))
    with pytest.raises(ValueError, match="each salience weight must be a single number"):
        scl.calculate_distance(
            [0.0, 0.0], [3.0, 4.0], scl.DistanceConfig(salience_weights=[1.0, None])
        )


def test_settings_valid_values_are_still_accepted():
    assert scl.distance_to_utility(2.0, scl.LossConfig("linear", sensitivity=2)) == -4.0
    assert scl.distance_to_utility(2.0, scl.LossConfig("linear", sensitivity=np.float64(2))) == -4.0
    # Infinite values are left to the library, which rejects them where they
    # are not allowed and ignores them where they are not used.
    assert scl.calculate_distance([0, 0], [3, 4], scl.DistanceConfig(order_p=math.inf)) == 5.0


# ---------------------------------------------------------------------------
# calculate_distance: one coordinate per weight
# ---------------------------------------------------------------------------


def test_calculate_distance_rejects_points_that_do_not_match():
    with pytest.raises(ValueError, match="alt has 3"):
        scl.calculate_distance([0.0, 0.0], [3.0, 4.0, 5.0])
    with pytest.raises(
        ValueError,
        match="dist_config has 1 salience weights, but the points have 2 coordinates",
    ):
        scl.calculate_distance(
            [0.0, 0.0], [3.0, 4.0], scl.DistanceConfig(salience_weights=[1.0])
        )
    with pytest.raises(scl.SCSError):
        scl.calculate_distance([], [])
    # The right lengths still work.  Python takes the dimension from the
    # points, so one-coordinate points are a valid 1D distance.
    assert scl.calculate_distance([0.0, 0.0], [3.0, 4.0]) == 5.0
    assert scl.calculate_distance([0.0], [3.0]) == 3.0


# ---------------------------------------------------------------------------
# Weights: one per voter
# ---------------------------------------------------------------------------

_VOTERS3 = [0.0, 0.0, 1.0, 0.0, 5.0, 0.0]


def test_weighted_majority_prefers_2d_needs_one_weight_per_voter():
    with pytest.raises(ValueError) as info:
        scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, [1.0])
    assert str(info.value) == (
        "weighted_majority_prefers_2d: weights has length 1 but there are 3 "
        "voters. Supply exactly one weight per voter."
    )
    with pytest.raises(ValueError, match="weights has length 4 but there are 3 voters"):
        scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, [1.0, 1.0, 1.0, 1.0])
    with pytest.raises(ValueError, match="weights has length 0 but there are 3 voters"):
        scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, [])
    # With the right number of weights the answer is the known one: only the
    # voter at (0, 0) prefers A, which is 1 of 3 and less than half.
    assert scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, [1.0, 1.0, 1.0]) is False
    assert scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, [5.0, 1.0, 1.0]) is True


def test_weighted_majority_prefers_2d_does_not_read_past_a_short_view():
    # A one-element view into a longer array: before the fix the library read
    # the next two values of `big` as weights and returned True.
    big = np.array([5.0, 1.0, 1.0, 9.0, 9.0])
    with pytest.raises(ValueError, match="weights has length 1 but there are 3 voters"):
        scl.weighted_majority_prefers_2d([0, 0], [1, 0], _VOTERS3, big[:1])


def test_weighted_winset_2d_needs_one_weight_per_voter():
    with pytest.raises(ValueError) as info:
        scl.weighted_winset_2d([0.0, 0.0], _VOTERS3, [1.0])
    assert str(info.value) == (
        "weighted_winset_2d: weights has length 1 but there are 3 voters. "
        "Supply exactly one weight per voter."
    )
    with pytest.raises(ValueError, match="weights has length 5 but there are 3 voters"):
        scl.weighted_winset_2d([0.0, 0.0], _VOTERS3, [1.0] * 5)
    ws = scl.weighted_winset_2d([0.0, 0.0], [-1, -1, 1, -1, 1, 1], [1.0, 1.0, 1.0])
    assert isinstance(ws, scl.Winset)


# ---------------------------------------------------------------------------
# profile_from_utility_matrix: n_voters * n_alts utilities
# ---------------------------------------------------------------------------


def test_profile_from_utility_matrix_needs_n_voters_times_n_alts_utilities():
    with pytest.raises(ValueError) as info:
        scl.profile_from_utility_matrix([3, 2, 1, 1, 2], 2, 3)
    assert str(info.value) == (
        "profile_from_utility_matrix: utilities has length 5 but n_voters * "
        "n_alts = 2 * 3 = 6. Supply one utility for each voter and alternative."
    )
    with pytest.raises(ValueError, match="utilities has length 7"):
        scl.profile_from_utility_matrix([1, 2, 3, 4, 5, 6, 7], 2, 3)
    prof = scl.profile_from_utility_matrix([3, 2, 1, 1, 2, 3], 2, 3)
    assert prof.dims() == (2, 3)


# ---------------------------------------------------------------------------
# pairwise_ranking_from_matrix: a square matrix of -1, 0, 1
# ---------------------------------------------------------------------------


def test_pairwise_ranking_from_matrix_checks_the_matrix_it_is_given():
    # Same matrix as the R test (R fills by column, so this is its row view).
    good = np.array([[0, 1, -1], [-1, 0, -1], [1, 1, 0]])
    assert scl.pairwise_ranking_from_matrix(good).tolist() == [2, 0, 1]

    shape = (
        "pairwise_ranking_from_matrix: pairwise_matrix must be a square numeric "
        "matrix with at least one row, but got an array of shape {}. Supply the "
        "matrix that pairwise_matrix_2d() returns."
    )
    with pytest.raises(ValueError, match=re.escape(shape.format("(2, 3)"))):
        scl.pairwise_ranking_from_matrix(np.zeros((2, 3), dtype=int))
    with pytest.raises(ValueError, match=re.escape(shape.format("(4,)"))):
        scl.pairwise_ranking_from_matrix([0, 1, -1, 0])

    bad_values = (
        "pairwise_ranking_from_matrix: every entry of the pairwise matrix must "
        "be -1 (loss), 0 (tie) or 1 (win), but other values were found. Supply "
        "the matrix that pairwise_matrix_2d() returns."
    )
    with pytest.raises(ValueError) as info:
        scl.pairwise_ranking_from_matrix(np.array([[0, -7], [5, 0]]))
    assert str(info.value) == bad_values


# ---------------------------------------------------------------------------
# competition_run and competition_run_experiment
# ---------------------------------------------------------------------------

_RUNNERS = [("competition_run", _run), ("competition_run_experiment", _run_experiment)]
_RUNNER_IDS = [r[0] for r in _RUNNERS]


@pytest.mark.parametrize("name,run", _RUNNERS, ids=_RUNNER_IDS)
def test_competition_wrong_number_of_starting_positions_is_an_error(name, run):
    with pytest.raises(ValueError, match="has 1 rows, but strategy_kinds names 3 competitors"):
        run(positions=np.array([[0.1]]), kinds=("sticker", "sticker", "sticker"))
    with pytest.raises(ValueError, match="has 3 rows, but strategy_kinds names 2 competitors"):
        run(positions=np.array([[0.1], [0.5], [0.9]]), kinds=("sticker", "sticker"))


@pytest.mark.parametrize("name,run", _RUNNERS, ids=_RUNNER_IDS)
def test_competition_headings_of_the_wrong_length_are_an_error(name, run):
    with pytest.raises(ValueError):
        run(kinds=("hunter", "hunter"), competitor_headings=np.array([]))
    with pytest.raises(ValueError, match="competitor_headings has 1 values"):
        run(kinds=("hunter", "hunter"), competitor_headings=np.array([[1.0]]))


@pytest.mark.parametrize("name,run", _RUNNERS, ids=_RUNNER_IDS)
def test_competition_voter_ideals_must_match_the_dimension(name, run):
    with pytest.raises(ValueError, match="voter_ideals has 1 columns"):
        run(positions=np.array([[0.0, 0.0], [1.0, 1.0]]), voters=_VOTERS_1D)
    with pytest.raises((ValueError, scl.SCSError)):
        run(voters=np.empty((0, 1)))


@pytest.mark.parametrize("name,run", _RUNNERS, ids=_RUNNER_IDS)
def test_competition_no_competitors_or_no_weights_is_an_error(name, run):
    with pytest.raises((ValueError, scl.SCSError)):
        run(positions=np.empty((0, 1)), kinds=())
    with pytest.raises((ValueError, scl.SCSError)):
        run(dist_config=scl.DistanceConfig(salience_weights=[]))
