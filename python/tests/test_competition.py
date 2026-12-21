import numpy as np
import pytest

import socialchoicelab as scl


def test_competition_run_trace_exports_round_data():
    competitors = np.array([[0.0], [3.0]])
    voters = np.array([[0.1], [0.2], [2.9]])
    cfg = scl.CompetitionEngineConfig(
        seat_count=1,
        seat_rule="plurality_top_k",
        max_rounds=2,
        step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=1.0),
    )
    with scl.competition_run(
        competitors,
        ["sticker", "sticker"],
        voters,
        dist_config=scl.DistanceConfig(salience_weights=[1.0]),
        engine_config=cfg,
    ) as trace:
        assert trace.dims() == (2, 2, 1)
        term = trace.termination()
        assert term["terminated_early"] is False
        assert term["reason"] == "max_rounds"
        round0 = trace.round_positions(0)
        assert round0.shape == (2, 1)
        assert np.allclose(round0[:, 0], [0.0, 3.0])
        shares = trace.round_vote_shares(0)
        assert np.allclose(shares, [2.0 / 3.0, 1.0 / 3.0])
        assert np.array_equal(trace.round_vote_totals(0), np.array([2, 1], dtype=np.int32))
        assert np.array_equal(trace.round_seat_totals(0), np.array([1, 0], dtype=np.int32))
        assert np.allclose(trace.final_vote_shares(), [2.0 / 3.0, 1.0 / 3.0])
        assert np.allclose(trace.final_seat_shares(), [1.0, 0.0])


def test_trace_dist_config_reports_metric_actually_used():
    """trace.dist_config() must report the DistanceConfig the competition
    actually ran under, not a hardcoded Euclidean default. This is what
    animate_competition_canvas relies on for the non-Euclidean overlay guard.
    """
    competitors = np.array([[0.0, 0.0], [3.0, 3.0]])
    voters = np.array([[0.1, 0.1], [0.2, 0.2], [2.9, 2.9]])
    cfg = scl.CompetitionEngineConfig(
        seat_count=1,
        seat_rule="plurality_top_k",
        max_rounds=1,
        step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=1.0),
    )
    with scl.competition_run(
        competitors,
        ["sticker", "sticker"],
        voters,
        dist_config=scl.DistanceConfig(
            distance_type="manhattan", salience_weights=[2.0, 1.0]
        ),
        engine_config=cfg,
    ) as trace:
        dc = trace.dist_config()
        assert dc.distance_type == "manhattan"
        assert list(dc.salience_weights) == [2.0, 1.0]


def test_competition_run_experiment_exports_summary():
    competitors = np.array([[0.0], [3.0]])
    voters = np.array([[0.1], [0.2], [2.9]])
    cfg = scl.CompetitionEngineConfig(
        seat_count=1,
        seat_rule="plurality_top_k",
        max_rounds=3,
        step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=1.0),
        termination=scl.CompetitionTerminationConfig(
            stop_on_convergence=True,
            position_epsilon=1e-12,
        ),
    )
    with scl.competition_run_experiment(
        competitors,
        ["sticker", "sticker"],
        voters,
        dist_config=scl.DistanceConfig(salience_weights=[1.0]),
        engine_config=cfg,
        master_seed=2026,
        num_runs=3,
    ) as experiment:
        assert experiment.dims() == (3, 2, 1)
        summary = experiment.summary()
        assert summary["mean_rounds"] == 1.0
        assert summary["early_termination_rate"] == 1.0
        assert np.allclose(
            experiment.mean_final_vote_shares(),
            [2.0 / 3.0, 1.0 / 3.0],
        )
        assert np.all(experiment.run_round_counts() == np.array([1, 1, 1], dtype=np.int32))
        assert experiment.run_termination_reasons() == ["converged", "converged", "converged"]
        assert np.array_equal(
            experiment.run_terminated_early_flags(),
            np.array([True, True, True]),
        )
        assert np.allclose(
            experiment.run_final_vote_shares(),
            np.array([[2.0 / 3.0, 1.0 / 3.0]] * 3),
        )
        assert np.allclose(
            experiment.run_final_seat_shares(),
            np.array([[1.0, 0.0]] * 3),
        )
        assert np.allclose(
            experiment.run_final_positions(),
            np.array([[[0.0], [3.0]]] * 3),
        )


def test_run_final_positions_layout_2d():
    # Three stickers never move, so every run ends where it started.  The
    # positions are all different, so any mix-up of run, competitor or
    # dimension shows.  Same values as the R test "run_final_positions is
    # run x competitor x dimension in 2D".
    start = np.array([[0.1, 0.2], [0.3, 0.4], [0.5, 0.6]])
    with scl.competition_run_experiment(
        start,
        ["sticker", "sticker", "sticker"],
        np.array([[0.0, 0.0], [1.0, 1.0], [0.5, 0.5]]),
        dist_config=scl.DistanceConfig(salience_weights=[1.0, 1.0]),
        master_seed=7,
        num_runs=2,
    ) as experiment:
        positions = experiment.run_final_positions()
    assert positions.shape == (2, 3, 2)
    for run in range(2):
        assert np.allclose(positions[run], start)
    assert np.allclose(positions[1, 2, :], [0.5, 0.6])
    assert np.allclose(positions[:, 1, 0], [0.3, 0.3])


# ---------------------------------------------------------------------------
# hunter_sticker tests
# ---------------------------------------------------------------------------

def test_hunter_sticker_strategy_kind_roundtrips():
    """strategy_kinds() on the trace returns 'hunter_sticker'."""
    sm = scl.StreamManager(42, ["competition_adaptation_hunter"])
    with scl.competition_run(
        np.array([[-1.0], [1.0]]),
        ["hunter_sticker", "hunter_sticker"],
        np.array([[-0.5], [0.0], [0.5]]),
        dist_config=scl.DistanceConfig(salience_weights=[1.0]),
        engine_config=scl.CompetitionEngineConfig(
            seat_count=1,
            seat_rule="plurality_top_k",
            max_rounds=3,
            step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=0.1),
        ),
        stream_manager=sm,
    ) as trace:
        assert trace.strategy_kinds() == ["hunter_sticker", "hunter_sticker"]


def test_hunter_sticker_seat_winner_freezes():
    """Once a hunter_sticker wins a seat it must not move in subsequent rounds.

    Setup: voters at -0.3, 0.0, 0.3.  Competitor 0 starts at -0.5 heading
    right toward the mass of voters; competitor 1 starts at 1.5 (far right,
    loses every round with 0 voters initially close to it).  Competitor 0
    wins a seat in round 1 and must stay put from round 2 onward.
    """
    sm = scl.StreamManager(42, ["competition_adaptation_hunter"])
    voters = np.array([[-0.3], [0.0], [0.3]])
    # Competitor 0 near centre wins round 1; competitor 1 far right loses.
    with scl.competition_run(
        np.array([[-0.1], [1.5]]),
        ["hunter_sticker", "hunter_sticker"],
        voters,
        dist_config=scl.DistanceConfig(salience_weights=[1.0]),
        engine_config=scl.CompetitionEngineConfig(
            seat_count=1,
            seat_rule="plurality_top_k",
            max_rounds=5,
            step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=0.1),
        ),
        stream_manager=sm,
    ) as trace:
        seats_r1 = trace.round_seat_totals(0)
        # Competitor 0 should hold the seat in round 1.
        assert seats_r1[0] == 1, f"expected C0 to win in round 1, got {seats_r1}"

        pos_r1 = trace.round_positions(0)[:, 0]
        # Subsequent rounds: competitor 0 must not move.
        for r in range(1, trace.dims()[0]):
            pos_r = trace.round_positions(r)[:, 0]
            assert np.isclose(pos_r[0], pos_r1[0]), (
                f"hunter_sticker C0 moved after winning seat: "
                f"round 1 pos={pos_r1[0]:.6f}, round {r+1} pos={pos_r[0]:.6f}"
            )




# --- Fix package F07 of the October 2026 review -----------------------------


def _f07_run(strategies=("sticker", "sticker"), voters=(0.1, 0.2, 2.9), **engine):
    return scl.competition_run(
        np.array([[0.0], [3.0]]),
        list(strategies),
        np.array([[v] for v in voters]),
        dist_config=scl.DistanceConfig(salience_weights=[1.0]),
        engine_config=scl.CompetitionEngineConfig(**engine),
    )


def test_aggregator_moves_to_supporter_average_in_one_move():
    # Competitor 0 is supported by the voters at 0.1 and 0.2, whose average is
    # 0.15.  The step size of 1 does not apply to an aggregator.  Competitor 1
    # has no supporters and stays at 3.
    with _f07_run(
        strategies=("aggregator", "aggregator"),
        voters=(0.1, 0.2),
        max_rounds=1,
        step_config=scl.CompetitionStepConfig(fixed_step_size=1.0),
    ) as trace:
        assert np.allclose(trace.final_positions()[:, 0], [0.15, 3.0], atol=1e-12)


def test_stationary_run_stops_as_converged_under_cycle_stop():
    with _f07_run(
        max_rounds=5,
        termination=scl.CompetitionTerminationConfig(stop_on_cycle=True),
    ) as trace:
        term = trace.termination()
        assert term["terminated_early"] is True
        assert term["reason"] == "converged"


@pytest.mark.parametrize("bad", [-1.0, 0.0])
def test_signature_resolution_of_zero_or_below_is_an_error(bad):
    with pytest.raises(
        Exception, match="signature_resolution must be a finite number greater than zero"
    ):
        _f07_run(
            termination=scl.CompetitionTerminationConfig(
                stop_on_cycle=True, signature_resolution=bad
            )
        )


def test_infinite_step_size_is_an_error_also_with_reflect_boundary():
    with pytest.raises(Exception, match="fixed_step_size must be a finite number"):
        _f07_run(
            strategies=("sticker", "predator"),
            boundary_policy="reflect",
            step_config=scl.CompetitionStepConfig(fixed_step_size=float("inf")),
        )


def test_top_k_seat_count_above_number_of_competitors_is_an_error():
    with pytest.raises(Exception, match="seat_count = 3 and 2 active competitor"):
        _f07_run(seat_count=3)


# Fix package F14 (review findings S03c-001, S03c-009).
def _f14_experiment(pos=None, voters=None, headings=None, max_rounds=2):
    return scl.competition_run_experiment(
        [[0.0, 0.1], [1.9, 1.9]] if pos is None else pos,
        ["sticker", "sticker"],
        [[0.0, 0.0], [1.0, 1.0], [2.0, 0.0], [0.5, 1.5]] if voters is None else voters,
        competitor_headings=headings,
        dist_config=scl.DistanceConfig(salience_weights=[1.0, 1.0]),
        engine_config=scl.CompetitionEngineConfig(max_rounds=max_rounds),
        num_runs=2,
    )


def test_competition_run_experiment_names_the_input_that_is_not_finite():
    nan, inf = float("nan"), float("inf")
    with pytest.raises(scl.SCSError, match="competitor_positions: non-finite value at index 0"):
        _f14_experiment(pos=[[nan, 0.1], [1.9, 1.9]])
    # Before F14 a run with 0 rounds returned the NaN as a result.
    with pytest.raises(scl.SCSError, match="competitor_positions: non-finite value at index 0"):
        _f14_experiment(pos=[[nan, 0.1], [1.9, 1.9]], max_rounds=0)
    with pytest.raises(scl.SCSError, match="voter_ideals: non-finite value at index 3"):
        _f14_experiment(voters=[[0.0, 0.0], [1.0, inf], [2.0, 0.0], [0.5, 1.5]])
    with pytest.raises(scl.SCSError, match="competitor_headings: non-finite value at index 2"):
        _f14_experiment(headings=[[1.0, 0.0], [nan, 1.0]])
    _f14_experiment()


def test_competition_run_experiment_no_longer_takes_retain_traces():
    with pytest.raises(TypeError, match="retain_traces"):
        scl.competition_run_experiment(
            [[0.0], [2.0]],
            ["sticker", "sticker"],
            [[-0.5], [0.1], [1.8]],
            num_runs=2,
            retain_traces=True,
        )
