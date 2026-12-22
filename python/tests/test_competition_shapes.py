"""Review package F16: the number of dimensions of a competition run follows
the data; whole numbers, flags and round numbers are checked.

The sentences are the same as in r/tests/testthat/test_competition_shapes.R.
"""

import numpy as np
import pytest

import socialchoicelab as scl

NAN = float("nan")
POS2 = [-0.5, -0.5, 0.5, 0.5]
VOT2 = [-0.8, -0.2, -0.1, 0.4, 0.3, 0.9, 0.7, -0.6, 0.0, 0.1]
POS1 = [0.1, 0.6]
VOT1 = [-1, -0.2, 0.1, 0.4, 0.9]
KINDS = ["sticker", "sticker"]
D1 = scl.DistanceConfig(salience_weights=[1.0])
D2 = scl.DistanceConfig(salience_weights=[1.0, 1.0])


def _experiment(*args, **kwargs):
    return scl.competition_run_experiment(*args, num_runs=2, **kwargs)


RUNNERS = [("competition_run", scl.competition_run), ("competition_run_experiment", _experiment)]
IDS = [r[0] for r in RUNNERS]


def _message(call) -> str:
    with pytest.raises(ValueError) as info:
        call()
    return str(info.value)


@pytest.mark.parametrize("name,run", RUNNERS, ids=IDS)
def test_default_call_follows_the_data(name, run):
    # Before F16 the default distance configuration had one weight, so the
    # default call could not run 2D data, and flat vectors were refused.
    assert run(POS2, KINDS, VOT2).dims()[2] == 2
    assert run(POS1, KINDS, VOT1).dims()[2] == 1
    assert run(POS2, KINDS, VOT2, dist_config=D2).dims()[2] == 2
    assert run(POS1, KINDS, VOT1, dist_config=D1).dims()[2] == 1
    # 2D arrays, and a flat vector next to a 2D array.
    pos = np.array(POS2).reshape(2, 2)
    vot = np.array(VOT2).reshape(-1, 2)
    assert run(pos, KINDS, vot).dims()[2] == 2
    assert run(pos, KINDS, VOT2).dims()[2] == 2
    assert run(POS2, KINDS, vot).dims()[2] == 2
    assert run(np.array(POS1).reshape(2, 1), KINDS, VOT1).dims()[2] == 1
    # A configuration without weights follows the data too.
    assert run(POS1, KINDS, VOT1, dist_config=scl.DistanceConfig()).dims()[2] == 1


@pytest.mark.parametrize("name,run", RUNNERS, ids=IDS)
def test_shapes_that_do_not_fit_give_the_shared_sentences(name, run):
    assert _message(lambda: run(POS2, KINDS, VOT2, dist_config=D1)) == (
        f"{name}: dist_config has 1 weights, but the positions have 2 "
        "dimensions (4 values for 2 competitors). Supply one weight per "
        "dimension, or leave dist_config out to use a weight of 1 on every "
        "dimension."
    )
    for pos in ([0, 0, 1], [0, 0, 0, 1, 1, 1], [], np.zeros((2, 3))):
        assert _message(lambda: run(pos, KINDS, VOT2)) == (
            f"{name}: competitor_positions has {np.size(pos)} values for 2 "
            "competitors (the length of strategy_kinds), which is not 1 or 2 "
            "coordinates per competitor. Supply 1 coordinate per competitor "
            "for one dimension or 2 for two dimensions."
        )
    assert _message(lambda: run(POS2, KINDS, [0.1, 0.2, 0.3])) == (
        f"{name}: voter_ideals has 3 values, which is not a whole number of "
        "voters (at least one) in 2 dimensions. Supply 2 coordinates per voter."
    )
    assert _message(
        lambda: run(POS2, ["hunter", "hunter"], VOT2, competitor_headings=[1, 0])
    ) == (
        f"{name}: competitor_headings has 2 values, but 2 competitors in 2 "
        "dimensions need 4. Supply 2 heading coordinates per competitor, or "
        "leave competitor_headings out."
    )
    kinds = "sticker, hunter, aggregator, predator"
    if name == "competition_run":
        kinds += ", hunter_sticker"
    assert _message(lambda: run(POS1, ["sticker", "walker"], VOT1)) == (
        f"{name}: unknown strategy kind 'walker'. Choose from: {kinds}."
    )
    assert _message(lambda: run([], [], VOT1)).startswith(
        f"{name}: strategy_kinds is empty, so there are no competitors."
    )


@pytest.mark.parametrize("name,run", RUNNERS, ids=IDS)
def test_array_shapes_that_do_not_fit_are_refused(name, run):
    pos = np.array(POS2).reshape(2, 2)
    assert "has 4 rows, but strategy_kinds names 2 competitors" in _message(
        lambda: run(np.array(POS2).reshape(4, 1), KINDS, VOT2)
    )
    assert "voter_ideals has 1 columns, but the positions have 2 dimensions" in _message(
        lambda: run(pos, KINDS, np.array(VOT2).reshape(-1, 1))
    )
    assert "competitor_headings has 4 rows and 1 columns" in _message(
        lambda: run(pos, KINDS, VOT2, competitor_headings=np.ones((4, 1)))
    )
    assert "must be a flat vector or a 2D array" in _message(
        lambda: run(np.zeros((2, 1, 2)), KINDS, VOT2)
    )


def test_flat_vectors_and_arrays_give_the_same_run():
    def final(pos, vot, **kwargs):
        with scl.competition_run(
            pos, ["sticker", "hunter"], vot, stream_manager=scl.StreamManager(1), **kwargs
        ) as trace:
            return trace.final_positions()

    flat = final(POS2, VOT2)
    np.testing.assert_array_equal(flat, final(POS2, VOT2, dist_config=D2))
    np.testing.assert_array_equal(
        flat, final(np.array(POS2).reshape(2, 2), np.array(VOT2).reshape(-1, 2))
    )


BAD_WHOLE = [None, 2.9, "3", True, [2, 3], NAN, 2**40]


@pytest.mark.parametrize("value", [None, 2.9, "3", 0, -1, True, [2, 3], NAN, 3e9])
def test_num_runs_must_be_a_whole_number_of_at_least_1(value):
    # Before F16: 2.9 ran 2 runs, "3" ran 3, True ran 1, and the rest raised
    # TypeError or OverflowError without naming the argument.
    assert _message(
        lambda: scl.competition_run_experiment(POS1, KINDS, VOT1, num_runs=value)
    ) == (
        f"competition_run_experiment: num_runs is {value!r}, but it must be a "
        "single whole number from 1 to 2147483647."
    )


def test_num_runs_accepts_whole_numbers():
    assert scl.competition_run_experiment(POS1, KINDS, VOT1, num_runs=3).dims()[0] == 3
    assert scl.competition_run_experiment(POS1, KINDS, VOT1, num_runs=3.0).dims()[0] == 3


@pytest.mark.parametrize("field", ["seat_count", "max_rounds"])
@pytest.mark.parametrize("value", BAD_WHOLE)
def test_engine_whole_numbers_are_checked(field, value):
    cfg = scl.CompetitionEngineConfig(**{field: value})
    assert _message(lambda: scl.competition_run(POS1, KINDS, VOT1, engine_config=cfg)) == (
        f"CompetitionEngineConfig: {field} must be a single whole number, but "
        f"got {value!r}. Supply one whole number, for example {field} = 1."
    )


@pytest.mark.parametrize("field", ["cycle_memory", "no_improvement_window"])
@pytest.mark.parametrize("value", BAD_WHOLE)
def test_termination_whole_numbers_are_checked(field, value):
    cfg = scl.CompetitionEngineConfig(
        termination=scl.CompetitionTerminationConfig(**{field: value})
    )
    assert _message(lambda: scl.competition_run(POS1, KINDS, VOT1, engine_config=cfg)) == (
        f"CompetitionTerminationConfig: {field} must be a single whole number, "
        f"but got {value!r}. Supply one whole number, for example {field} = 1."
    )


@pytest.mark.parametrize(
    "field", ["stop_on_convergence", "stop_on_cycle", "stop_on_no_improvement"]
)
@pytest.mark.parametrize("value", [None, "False", "x", 1, 0, NAN, []])
def test_stop_flags_must_be_true_or_false(field, value):
    # Before F16 "False", "x", 1 and NaN all counted as True.
    cfg = scl.CompetitionEngineConfig(
        termination=scl.CompetitionTerminationConfig(**{field: value})
    )
    assert _message(lambda: scl.competition_run(POS1, KINDS, VOT1, engine_config=cfg)) == (
        f"CompetitionTerminationConfig: {field} must be True or False, but got "
        f"{value!r}. Supply {field} = True or {field} = False."
    )


def test_stop_flag_values_do_what_they_say():
    def rounds(flag):
        cfg = scl.CompetitionEngineConfig(
            max_rounds=20,
            termination=scl.CompetitionTerminationConfig(stop_on_convergence=flag),
        )
        return scl.competition_run(POS1, KINDS, VOT1, engine_config=cfg).dims()[0]

    assert rounds(True) == 1
    assert rounds(np.True_) == 1
    assert rounds(False) == 20


READERS = [
    "round_positions",
    "round_vote_shares",
    "round_seat_shares",
    "round_vote_totals",
    "round_seat_totals",
]


@pytest.mark.parametrize("reader", READERS)
def test_round_index_must_be_a_whole_number_inside_the_trace(reader):
    with scl.competition_run(POS1, KINDS, VOT1) as trace:
        n_rounds = trace.dims()[0]
        read = getattr(trace, reader)
        # Before F16 round 0.9 was read as round 0 and True as round 1.
        for value in [None, 0.9, "0", True, [0, 1], -1, n_rounds]:
            with pytest.raises(IndexError) as info:
                read(value)
            assert str(info.value) == (
                f"{reader}: round_index is {value!r}, but it must be a single "
                f"whole number from 0 to {n_rounds - 1}."
            )
        np.testing.assert_array_equal(read(0), read(0.0))


def test_experiment_does_not_take_hunter_sticker():
    with pytest.raises(ValueError, match="unknown strategy kind 'hunter_sticker'"):
        scl.competition_run_experiment(POS1, ["hunter_sticker", "hunter"], VOT1, num_runs=2)


def test_trace_reports_plain_values():
    with scl.competition_run(
        POS2, ["hunter_sticker", "hunter"], VOT2, stream_manager=scl.StreamManager(1)
    ) as trace:
        weights = trace.dist_config().salience_weights
        assert weights == [1.0, 1.0]
        assert all(type(w) is float for w in weights)
        assert trace.strategy_kinds() == ["hunter_sticker", "hunter"]


def test_both_run_functions_have_help():
    for fn in (scl.competition_run, scl.competition_run_experiment):
        assert "competitor_positions" in fn.__doc__
        assert "must be 1 or 2" in fn.__doc__
