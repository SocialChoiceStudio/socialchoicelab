"""R and Python take the same arguments in the same order (review package F19).

Each test here has a twin with the same cases in
``r/tests/testthat/test_argument_parity.R``. The complete list of signatures
is checked by ``test_signature_table.py``; these tests check what a signature
cannot show: that a positional call means the same thing, that option names
are spelled the same way, and that the same values come back.
"""

from __future__ import annotations

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab.plots import animate_competition_canvas

V5 = [-1, -1, 1, -1, 1, 1, 0.2, 0.3, -0.4, 0.8]  # five voters
W5 = [3, 1, 1, 1, 1]
SQ = [0.2, 0.1]
A3 = [0, 0, 2, 0, -2, 0]
V3 = [-1, -1, 1, -1, 1, 1]


def _message(call) -> str:
    with pytest.raises(Exception) as info:
        call()
    return str(info.value)


# -- argument order -----------------------------------------------------------


def test_uncovered_set_boundary_takes_grid_resolution_before_k():
    # Before F19 Python read the third argument as k and R read it as
    # grid_resolution. With five voters k = 8 is an error, so a call that
    # runs proves the 8 was read as the grid resolution.
    by_position = scl.uncovered_set_boundary_2d(V5, None, 8)
    by_name = scl.uncovered_set_boundary_2d(V5, grid_resolution=8)
    assert np.array_equal(by_position, by_name)
    assert "k" in _message(lambda: scl.uncovered_set_boundary_2d(V5, None, 15, 8))


def test_spatial_profile_generators_take_the_stream_before_the_options():
    for make in (scl.profile_uniform_spatial, scl.profile_gaussian_spatial):
        by_position = make(10, 3, scl.StreamManager(5, ["s"]), "s")
        by_name = make(
            n_voters=10, n_alts=3, stream_manager=scl.StreamManager(5, ["s"]), stream_name="s"
        )
        assert by_position.dims() == (10, 3)
        assert np.array_equal(by_position.export(), by_name.export())
    # The fifth and sixth arguments are lo and hi, or mean and stddev.
    narrow = scl.profile_uniform_spatial(10, 3, scl.StreamManager(5, ["s"]), "s", 0.0, 0.5)
    named = scl.profile_uniform_spatial(10, 3, scl.StreamManager(5, ["s"]), "s", lo=0.0, hi=0.5)
    assert np.array_equal(narrow.export(), named.export())


def test_weighted_winset_takes_dist_config_before_threshold():
    by_position = scl.weighted_winset_2d(SQ, V5, W5, None, 0.7).bbox()
    by_name = scl.weighted_winset_2d(SQ, V5, W5, threshold=0.7).bbox()
    default = scl.weighted_winset_2d(SQ, V5, W5).bbox()
    assert by_position == by_name
    assert by_position != default
    # weighted_majority_prefers_2d has the same order.
    assert scl.weighted_majority_prefers_2d(
        [0, 0], [5, 0], V5, W5, None, 0.5
    ) == scl.weighted_majority_prefers_2d([0, 0], [5, 0], V5, W5, threshold=0.5)


def test_winset_with_veto_takes_dist_config_before_veto_ideals():
    by_position = scl.winset_with_veto_2d(SQ, V5, None, [0.5, 0.5]).bbox()
    by_name = scl.winset_with_veto_2d(SQ, V5, veto_ideals=[0.5, 0.5]).bbox()
    no_veto = scl.winset_with_veto_2d(SQ, V5).bbox()
    assert by_position == by_name
    assert by_position != no_veto
    assert no_veto == scl.winset_2d(SQ, V5).bbox()


# -- one point is one value ---------------------------------------------------


def test_a_single_point_is_one_pair_of_numbers():
    assert scl.majority_prefers_2d([0, 0], [5, 0], V3) is True
    assert scl.majority_prefers_2d(point_a=(0, 0), point_b=np.array([5.0, 0.0]), voter_ideals=V3)
    assert not scl.winset_2d(status_quo=[0.2, 0.3], voter_ideals=V3).is_empty()
    assert _message(lambda: scl.winset_2d(0.2, 0.3, V3)).startswith(
        "winset_2d: status_quo must be one 2D point, which is exactly 2 numbers (x, y)"
    )
    assert _message(lambda: scl.majority_prefers_2d([0, 0, 1], [1, 1], V3)) == (
        "majority_prefers_2d: point_a must be one 2D point, which is exactly 2 "
        "numbers (x, y), but got a list of length 3. Supply for example "
        "point_a = [0, 0]."
    )


# -- names --------------------------------------------------------------------


def test_the_renamed_arguments_work_by_name():
    prof = scl.profile_build_spatial(alts=A3, voter_ideals=V3)
    assert prof.dims() == (3, 3)
    assert scl.is_pareto_efficient(prof, alt_index=0) in (True, False)
    assert scl.calculate_distance(ideal=[0, 0], alt=[3, 4]) == 5.0
    assert scl.copeland_scores_2d(alts=A3, voter_ideals=V3).shape == (3,)
    mat = scl.pairwise_matrix_2d(A3, V3)
    assert scl.pairwise_ranking_from_matrix(pairwise_matrix=mat).shape == (3,)
    assert scl.ic_polygon_2d(0, 0, 1, 0, num_samples=16).shape[1] == 2
    sm = scl.StreamManager(1, ["s"])
    assert isinstance(sm.normal("s", mean=0.0, stddev=2.0), float)
    assert sm.bernoulli("s", probability=0.5) in (True, False)
    trace = scl.competition_run([0.0, 1.0], ["sticker", "sticker"], [0.2, 0.5, 0.8])
    assert trace.round_positions(round_index=0).shape == (2, 1)
    cfg = scl.make_dist_config("manhattan", salience_weights=[2.0, 1.0])
    assert scl.calculate_distance([0, 0], [1, 1], cfg) == 3.0


def test_level_set_1d_needs_its_weight():
    # R gave weight a default of 1 in front of a required argument.
    with pytest.raises(TypeError):
        scl.level_set_1d(0.5, -1.5)
    assert len(scl.level_set_1d(0.5, 1.0, -1.5, scl.make_loss_config("linear"))) == 2


# -- option names are spelled exactly ----------------------------------------


def _unknown(where, name, value, choices):
    return f"{where}: unknown {name} '{value}'. Choose one of: {', '.join(choices)}."


def test_an_option_name_in_capital_letters_is_refused():
    dist = ["euclidean", "manhattan", "chebyshev", "minkowski"]
    assert _message(lambda: scl.make_dist_config("EUCLIDEAN")) == _unknown(
        "make_dist_config", "distance_type", "EUCLIDEAN", dist
    )
    assert _message(lambda: scl.make_dist_config("Manhattan")) == _unknown(
        "make_dist_config", "distance_type", "Manhattan", dist
    )
    assert _message(lambda: scl.make_loss_config("LINEAR")) == _unknown(
        "make_loss_config", "loss_type", "LINEAR", ["linear", "quadratic", "gaussian"]
    )
    assert _message(lambda: scl.make_competition_step_config("FIXED")) == _unknown(
        "make_competition_step_config", "kind", "FIXED",
        ["fixed", "random_uniform"],
    )
    # The share-delta step was removed in fix package F31 (owner question Q32).
    assert _message(
        lambda: scl.make_competition_step_config("share_delta_proportional")
    ) == (
        "make_competition_step_config: unknown kind 'share_delta_proportional'. "
        "Choose one of: fixed, random_uniform."
    )
    fn = "make_competition_engine_config"
    assert _message(
        lambda: scl.make_competition_engine_config(seat_rule="PLURALITY_TOP_K")
    ) == _unknown(fn, "seat_rule", "PLURALITY_TOP_K", ["plurality_top_k", "hare_largest_remainder"])
    assert _message(
        lambda: scl.make_competition_engine_config(boundary_policy="STAY_PUT")
    ) == _unknown(fn, "boundary_policy", "STAY_PUT", ["project_to_box", "stay_put", "reflect"])
    assert _message(
        lambda: scl.make_competition_engine_config(objective_kind="Vote_Share")
    ) == _unknown(fn, "objective_kind", "Vote_Share", ["vote_share", "seat_share"])
    assert _message(lambda: scl.make_voter_sampler("Gaussian")) == _unknown(
        "make_voter_sampler", "kind", "Gaussian", ["gaussian", "uniform"]
    )
    assert _message(
        lambda: scl.competition_run([0.0, 1.0], ["Hunter", "sticker"], [0.2, 0.5, 0.8])
    ) == (
        "competition_run: unknown strategy kind 'Hunter'. Choose from: sticker, "
        "hunter, aggregator, predator, hunter_sticker."
    )
    prof = scl.profile_build_spatial(A3, V3)
    assert _message(lambda: scl.plurality_one_winner(prof, tie_break="SMALLEST_INDEX")) == (
        'tie_break is "SMALLEST_INDEX", but it must be "smallest_index" or "random".'
    )
    trace = scl.competition_run([0.0, 1.0], ["sticker", "sticker"], [0.2, 0.5, 0.8])
    assert _message(lambda: animate_competition_canvas(trace, trail="Fade")) == _unknown(
        "animate_competition_canvas", "trail", "Fade", ["fade", "full", "none"]
    )
    # The classes check the same names when they are used.
    with pytest.raises(ValueError, match="unknown distance_type 'EUCLIDEAN'"):
        scl.calculate_distance([0, 0], [1, 1], scl.DistanceConfig("EUCLIDEAN"))


# -- k ------------------------------------------------------------------------


def test_k_is_simple_or_a_whole_number_of_at_least_1():
    assert scl.winset_2d(SQ, V5).bbox() == scl.winset_2d(SQ, V5, k="simple").bbox()
    assert scl.winset_2d(SQ, V5, k=3).bbox() == scl.winset_2d(SQ, V5, k="simple").bbox()
    # Python read -1 as a simple majority before F19, and let -5 through.
    for bad in (-1, -5, 0):
        assert _message(lambda: scl.winset_2d(SQ, V5, k=bad)) == (
            f'winset_2d: k is {bad}, but it must be "simple" or a single whole '
            "number from 1 to 2147483647."
        )


# -- returned values ----------------------------------------------------------


def test_core_2d_is_a_point_or_nothing():
    assert scl.core_2d(V3) is None
    assert scl.core_2d([0.5, -1, 0.5, -1, 0.5, -1]) == {"x": 0.5, "y": -1.0}


def test_the_winset_boundary_names_its_parts():
    bnd = scl.winset_2d(SQ, V5).boundary()
    assert list(bnd) == ["xy", "path_starts", "path_is_hole"]


def test_copy_gives_an_object_of_its_own():
    ws = scl.winset_2d(SQ, V5)
    twin = ws.copy()
    assert twin is not ws and twin.bbox() == ws.bbox()
    assert not hasattr(ws, "clone")
    prof = scl.profile_build_spatial(A3, V3)
    twin = prof.copy()
    assert twin is not prof and np.array_equal(twin.export(), prof.export())
    assert not hasattr(prof, "clone")


def test_an_empty_status_quo_of_a_scenario_is_nothing():
    names = scl.list_scenarios()
    assert len(names) == 34
    empty = 0
    for name in names:
        sc = scl.load_scenario(name)
        sq = sc["status_quo"]
        if sq is None:
            empty += 1
        else:
            assert len(sq) == sc["n_dimensions"]
    assert empty == 31


# -- defaults -----------------------------------------------------------------


def test_a_distance_configuration_without_weights_follows_the_data():
    cfg = scl.make_dist_config("manhattan")
    assert scl.calculate_distance([1], [3], cfg) == 2.0
    assert scl.calculate_distance([0, 0], [1, 2], cfg) == 3.0
    assert scl.calculate_distance([0, 0, 0], [1, 2, 2], cfg) == 5.0
    assert np.allclose(scl.ic_interval_1d(0, 1, scl.make_loss_config("linear"), cfg), [-1, 1])
    assert _message(
        lambda: scl.calculate_distance([0, 0], [1, 1], scl.make_dist_config(salience_weights=[1]))
    ) == (
        "calculate_distance: dist_config has 1 salience weights, but the points "
        "have 2 coordinates. Supply one weight per coordinate, or leave "
        "salience_weights out for a weight of 1 on every dimension."
    )
    assert _message(lambda: scl.calculate_distance([0, 0], [1, 1], 3)) == (
        "dist_config must be a distance configuration made with "
        "make_dist_config(), but got 3. Build it with make_dist_config(), or "
        "leave dist_config out for Euclidean distance with a weight of 1 on "
        "every dimension."
    )


def test_make_voter_sampler_checks_its_numbers_when_it_is_made():
    # Python checked them at the first draw before F19; R at once.
    assert scl.make_voter_sampler() == scl.make_voter_sampler("gaussian", 0.0, 1.0)
    assert scl.make_voter_sampler("uniform", 0, 1, -2, 2) == scl.make_voter_sampler(
        "uniform", lo=-2, hi=2
    )
    assert _message(lambda: scl.make_voter_sampler("gaussian", stddev=0)).startswith(
        "make_voter_sampler: stddev must be a finite number greater than 0, but got 0"
    )
    assert _message(lambda: scl.make_voter_sampler("gaussian", mean=float("inf"))).startswith(
        "make_voter_sampler: mean must be a finite number, but got "
    )
    assert _message(lambda: scl.make_voter_sampler("uniform", lo=2, hi=1)).startswith(
        "make_voter_sampler: lo must be less than hi, but got lo = 2"
    )
    assert _message(lambda: scl.make_voter_sampler("uniform", hi=float("inf"))).startswith(
        "make_voter_sampler: lo and hi must be finite numbers, but got lo = -1"
    )


def test_the_competition_settings_functions_give_the_default_settings():
    assert scl.make_competition_step_config() == scl.CompetitionStepConfig()
    assert scl.make_competition_termination_config() == scl.CompetitionTerminationConfig()
    assert scl.make_competition_engine_config() == scl.CompetitionEngineConfig()
    cfg = scl.make_competition_engine_config(
        seat_count=2, max_rounds=3, step_config=scl.make_competition_step_config("fixed", 0.5)
    )
    trace = scl.competition_run(
        [0.0, 1.0, 2.0], ["sticker", "sticker", "sticker"], [0.2, 0.5, 0.8], engine_config=cfg
    )
    assert trace.dims()[0] == 3
    assert _message(lambda: scl.make_competition_engine_config(seat_count=1.5)).startswith(
        "make_competition_engine_config: seat_count must be a single whole number, but got 1.5"
    )


def test_plot_utility_surface_has_one_default_size():
    fig = scl.plot_utility_surface(0.0, 0.0, resolution=4)
    assert (fig["_width"], fig["_height"]) == (700, 580)
