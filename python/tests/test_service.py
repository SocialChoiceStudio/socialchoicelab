"""test_service.py — Tests for the nontechnical-user-release application service layer."""

import json

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab import service


def test_scenario_mode_returns_json_serializable_result():
    result = scl.run_spatial_voting_mvp({
        "scenario_name": "laing_olmsted_bear",
    })
    assert set(result.keys()) == {"canvas", "summary"}
    # The whole result must be JSON round-trippable: this is the
    # contract a hosted web front end relies on.
    json.dumps(result)
    assert result["summary"]["n_voters"] == 5
    assert result["summary"]["decision_rule"]["kind"] == "majority"
    assert result["canvas"]["_scs_spatial_canvas"] is True
    assert "winset_paths" in result["canvas"]["layers"]


def test_manual_mode_computes_winset_without_a_bundled_scenario():
    result = scl.run_spatial_voting_mvp({
        "manual_voters": [[0.0, 0.0], [2.0, 0.0], [1.0, 2.0]],
        "manual_status_quo": [0.0, 0.0],
        "decision_rule": {"kind": "majority"},
    })
    assert result["summary"]["n_voters"] == 3
    assert result["summary"]["source"] == "Manual entry"
    json.dumps(result)


def test_supermajority_decision_rule_reports_k_and_fraction():
    result = scl.run_spatial_voting_mvp({
        "scenario_name": "laing_olmsted_bear",
        "decision_rule": {"kind": "supermajority", "fraction": 0.8},
    })
    rule = result["summary"]["decision_rule"]
    assert rule["kind"] == "supermajority"
    assert rule["fraction"] == 0.8
    assert rule["k"] == 4  # ceil(0.8 * 5)


def test_overlays_add_expected_canvas_layers():
    result = scl.run_spatial_voting_mvp({
        "scenario_name": "laing_olmsted_bear",
        "overlays": {
            "pareto": True,
            "indifference_curves": True,
            "preferred_regions": True,
        },
    })
    layers = result["canvas"]["layers"]
    assert "convex_hull_xy" in layers
    assert "ic_curves" in layers
    assert "preferred_regions" in layers


def test_rejects_both_scenario_and_manual_voters():
    with pytest.raises(ValueError, match="not both"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "manual_voters": [[0.0, 0.0], [1.0, 1.0]],
        })


def test_rejects_neither_scenario_nor_manual_voters():
    with pytest.raises(ValueError, match="neither"):
        scl.run_spatial_voting_mvp({})


def test_rejects_unknown_scenario_name_with_available_list():
    with pytest.raises(ValueError, match="unknown scenario"):
        scl.run_spatial_voting_mvp({"scenario_name": "not_a_real_scenario"})


def test_manual_voters_require_status_quo():
    with pytest.raises(ValueError, match="manual_status_quo"):
        scl.run_spatial_voting_mvp({
            "manual_voters": [[0.0, 0.0], [1.0, 1.0]],
        })


def test_manual_voters_require_at_least_two_voters():
    with pytest.raises(ValueError, match="at least"):
        scl.run_spatial_voting_mvp({
            "manual_voters": [[0.0, 0.0]],
            "manual_status_quo": [0.0, 0.0],
        })


def test_rejects_supermajority_fraction_out_of_range():
    with pytest.raises(ValueError, match="fraction"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "decision_rule": {"kind": "supermajority", "fraction": 0.3},
        })


def test_rejects_unknown_overlay_key():
    with pytest.raises(ValueError, match="unknown overlay"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "overlays": {"yolk": True},
        })


def test_rejects_non_dict_request():
    with pytest.raises(ValueError, match="dict"):
        scl.run_spatial_voting_mvp("not a dict")


# --- F25: exact supermajority count, reported k, strict request checks ---


def _square_voters(n):
    """n voters on a 5-wide grid, as [[x, y], ...]."""
    return [[float(i % 5), float(i // 5)] for i in range(n)]


def test_supermajority_count_is_exact_for_056_of_25_voters():
    # 0.56 * 25 is 14.000000000000002 in floating point; the count is 14.
    result = scl.run_spatial_voting_mvp({
        "manual_voters": _square_voters(25),
        "manual_status_quo": [2.0, 2.0],
        "decision_rule": {"kind": "supermajority", "fraction": 0.56},
    })
    assert result["summary"]["decision_rule"]["k"] == 14


def test_supermajority_count_matches_exact_arithmetic_on_a_grid():
    # Every slider value 0.51 to 1.00 (step 0.01) with 2 to 5,000 voters.
    # The exact count is ceil(hundredths * n / 100) in whole numbers.
    wrong = []
    for hundredths in range(51, 101):
        fraction = hundredths / 100
        for n in range(2, 5001):
            expected = -(-hundredths * n // 100)
            got = service._supermajority_count(fraction, n)
            if got != expected:
                wrong.append((fraction, n, got, expected))
    assert wrong == []


@pytest.mark.parametrize("fraction, n, expected", [
    (1, 7, 7),          # a whole number 1 is allowed
    (1.0, 7, 7),
    (2 / 3, 3, 2),      # 0.6666666666666666 of 3 is 2, not 3
    (0.75, 4, 3),
    (0.501, 1000, 501),
])
def test_supermajority_count_named_cases(fraction, n, expected):
    assert service._supermajority_count(fraction, n) == expected


@pytest.mark.parametrize("rule, n", [
    ({"kind": "majority"}, 4),
    ({"kind": "majority"}, 5),
    ({"kind": "supermajority", "fraction": 0.56}, 25),
    ({"kind": "supermajority", "fraction": 1.0}, 6),
])
def test_reported_k_is_the_k_passed_to_the_library(monkeypatch, rule, n):
    seen = []
    real_winset_2d = service.winset_2d

    def recording_winset_2d(*args, **kwargs):
        seen.append(kwargs["k"])
        return real_winset_2d(*args, **kwargs)

    monkeypatch.setattr(service, "winset_2d", recording_winset_2d)
    result = scl.run_spatial_voting_mvp({
        "manual_voters": _square_voters(n),
        "manual_status_quo": [0.5, 0.5],
        "decision_rule": rule,
    })
    assert len(seen) == 1
    assert isinstance(seen[0], int) and not isinstance(seen[0], bool)
    assert result["summary"]["decision_rule"]["k"] == seen[0]


@pytest.mark.parametrize("n", [2, 3, 4, 5, 10, 11])
def test_majority_count_gives_the_library_simple_majority_winset(n):
    voters = _square_voters(n)
    sq = [0.5, 0.5]
    result = scl.run_spatial_voting_mvp({
        "manual_voters": voters,
        "manual_status_quo": sq,
    })
    k = result["summary"]["decision_rule"]["k"]
    assert k == n // 2 + 1
    flat = np.asarray(voters, dtype=float).ravel()
    with scl.winset_2d(sq, flat, k="simple") as simple, \
            scl.winset_2d(sq, flat, k=k) as counted:
        assert simple.is_empty() == counted.is_empty()
        assert simple.is_empty() == result["summary"]["winset_is_empty"]
        if not simple.is_empty():
            assert simple.bbox() == pytest.approx(counted.bbox())


def test_rejects_misspelled_top_level_key():
    with pytest.raises(ValueError) as err:
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "decison_rule": {"kind": "supermajority", "fraction": 1.0},
        })
    message = str(err.value)
    assert "unknown key(s) ['decison_rule'] in the request" in message
    assert "decision_rule" in message and "overlays" in message


def test_rejects_unknown_decision_rule_key():
    with pytest.raises(ValueError, match=r"unknown key\(s\) \['fracton'\] in 'decision_rule'"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "decision_rule": {"kind": "supermajority", "fracton": 0.8},
        })


def test_rejects_fraction_with_majority():
    with pytest.raises(ValueError, match="fraction 0.9 with kind 'majority'"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "decision_rule": {"kind": "majority", "fraction": 0.9},
        })


def test_rejects_manual_status_quo_with_scenario():
    with pytest.raises(ValueError, match="'manual_status_quo' cannot be used with 'scenario_name'"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "manual_status_quo": [0.0, 0.0],
        })


@pytest.mark.parametrize("value", ["False", "true", 1, 0, None, 1.0])
def test_rejects_overlay_value_that_is_not_a_boolean(value):
    with pytest.raises(ValueError, match="overlay 'pareto' must be True or False"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "overlays": {"pareto": value},
        })


@pytest.mark.parametrize("value", [True, False, "0.8", None])
def test_rejects_fraction_that_is_not_a_number(value):
    with pytest.raises(ValueError, match="decision_rule.fraction must be a number"):
        scl.run_spatial_voting_mvp({
            "scenario_name": "laing_olmsted_bear",
            "decision_rule": {"kind": "supermajority", "fraction": value},
        })


# --- F26: the service result is checked against numbers known in advance ---


def test_unanimity_winset_of_two_voters_is_the_lens_between_their_circles():
    # Voters at (0, 0) and (2, 0), status quo at (1, 1), both must agree.
    # Each voter prefers the points closer than the status quo, a disc of
    # radius sqrt(2) around the voter. The winset is where the two discs
    # overlap: a lens with corners (1, 1) and (1, -1) that reaches from
    # x = 2 - sqrt(2) to x = sqrt(2).
    result = scl.run_spatial_voting_mvp({
        "manual_voters": [[0.0, 0.0], [2.0, 0.0]],
        "manual_status_quo": [1.0, 1.0],
        "decision_rule": {"kind": "supermajority", "fraction": 1.0},
        "overlays": {"pareto": True},
    })
    assert result["summary"]["decision_rule"]["k"] == 2
    assert result["summary"]["winset_is_empty"] is False

    paths = result["canvas"]["layers"]["winset_paths"]
    assert len(paths) == 1
    xy = np.asarray(paths[0]["xy"], dtype=float).reshape(-1, 2)
    radius = np.sqrt(2.0)
    # The drawn boundary is a list of sampled points, so its extremes sit a
    # little inside the exact lens.
    assert xy[:, 0].min() == pytest.approx(2.0 - radius, abs=0.02)
    assert xy[:, 0].max() == pytest.approx(radius, abs=0.02)
    assert xy[:, 1].min() == pytest.approx(-1.0, abs=0.02)
    assert xy[:, 1].max() == pytest.approx(1.0, abs=0.02)
    # No boundary point is farther from a voter than the status quo is.
    for voter in ([0.0, 0.0], [2.0, 0.0]):
        distance = np.hypot(xy[:, 0] - voter[0], xy[:, 1] - voter[1])
        assert distance.max() <= radius + 1e-9


def test_pareto_overlay_of_a_triangle_is_the_triangle_of_voters():
    voters = [[0.0, 0.0], [2.0, 0.0], [1.0, 2.0]]
    result = scl.run_spatial_voting_mvp({
        "manual_voters": voters,
        "manual_status_quo": [1.0, 1.0],
        "overlays": {"pareto": True},
    })
    hull = np.asarray(
        result["canvas"]["layers"]["convex_hull_xy"]["xy"], dtype=float
    ).reshape(-1, 2)
    assert {tuple(point) for point in hull.tolist()} == {tuple(v) for v in voters}
