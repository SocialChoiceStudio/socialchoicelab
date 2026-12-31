"""Smoke tests for the B5 Python binding: function groups.

Covers:
- scs_version()                                    (B5)
- calculate_distance, distance_to_utility,
  normalize_utility                                (B5)
- level_set_1d, level_set_2d, level_set_to_polygon (B5)
- convex_hull_2d                                   (B5)
- majority_prefers_2d, weighted_majority_prefers_2d,
  pairwise_matrix_2d                               (B5)
- copeland_scores_2d, copeland_winner_2d,
  has_condorcet_winner_2d, condorcet_winner_2d,
  core_2d, uncovered_set_2d,
  uncovered_set_boundary_2d                        (B5)
- marginal_median_2d, centroid_2d, geometric_mean_2d (B5 centrality)
- plurality_*, borda_*, antiplurality_*,
  scoring_rule_*, approval_*                       (B5)
- rank_by_scores, pairwise_ranking_from_matrix,
  pareto_set, is_pareto_efficient,
  has_condorcet_winner_profile,
  condorcet_winner_profile,
  is_condorcet_consistent, is_majority_consistent  (B5)
"""

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab._error import SCSInvalidArgumentError

# ---------------------------------------------------------------------------
# Shared fixtures
# ---------------------------------------------------------------------------

# 3 voters in 2D: voter 0 at (-1,-1), voter 1 at (1,-1), voter 2 at (1,1)
# 3 alternatives: A=(0,0), B=(2,0), C=(-2,0)
_VOTERS_XY = [-1.0, -1.0, 1.0, -1.0, 1.0, 1.0]
_ALTS_XY = [0.0, 0.0, 2.0, 0.0, -2.0, 0.0]
_N_ALTS = 3
_N_VOTERS = 3


@pytest.fixture
def spatial_profile():
    """Profile built from a fixed spatial configuration (deterministic)."""
    alt_xy = np.array(_ALTS_XY)
    vtr_xy = np.array(_VOTERS_XY)
    return scl.profile_build_spatial(alt_xy, vtr_xy)


@pytest.fixture
def ic_profile():
    """Impartial-culture profile with 10 voters and 3 alternatives."""
    sm = scl.StreamManager(master_seed=7, stream_names=["ic"])
    return scl.profile_impartial_culture(n_voters=10, n_alts=3, stream_manager=sm, stream_name="ic")


# ---------------------------------------------------------------------------
# B5 — scs_version
# ---------------------------------------------------------------------------


def test_scs_version_keys():
    v = scl.scs_version()
    assert set(v.keys()) == {"major", "minor", "patch"}
    assert all(isinstance(v[k], int) and v[k] >= 0 for k in v)


# ---------------------------------------------------------------------------
# B5 — distance / utility
# ---------------------------------------------------------------------------


def test_calculate_distance_zero():
    d = scl.calculate_distance([0.0, 0.0], [0.0, 0.0])
    assert d == pytest.approx(0.0)


def test_calculate_distance_positive():
    d = scl.calculate_distance([0.0, 0.0], [3.0, 4.0])
    assert d == pytest.approx(5.0)


def test_distance_to_utility_default_is_quadratic():
    # The same expectation is in r/tests/testthat/test_functions.R (Q62, F28).
    assert scl.distance_to_utility(2.0) == pytest.approx(-4.0, abs=1e-12)
    assert scl.distance_to_utility(2.0) == scl.distance_to_utility(
        2.0, scl.make_loss_config("quadratic")
    )
    assert scl.distance_to_utility(
        2.0, scl.make_loss_config("linear")
    ) == pytest.approx(-2.0, abs=1e-12)


def test_distance_to_utility_monotone():
    u0 = scl.distance_to_utility(0.0)
    u1 = scl.distance_to_utility(1.0)
    u2 = scl.distance_to_utility(2.0)
    assert u0 >= u1 >= u2, "Utility must be non-increasing in distance."


def test_normalize_utility_at_zero_distance():
    u0 = scl.distance_to_utility(0.0)
    n = scl.normalize_utility(u0, max_distance=5.0)
    assert n == pytest.approx(1.0)


# ---------------------------------------------------------------------------
# B5 — level-set functions
# ---------------------------------------------------------------------------


def test_level_set_1d_returns_array():
    pts = scl.level_set_1d(ideal=0.0, weight=1.0, utility_level=-1.0)
    assert isinstance(pts, np.ndarray)
    assert pts.ndim == 1


def test_level_set_2d_circle():
    ls = scl.level_set_2d(ideal_x=0.0, ideal_y=0.0, utility_level=-1.0)
    assert isinstance(ls, dict)
    assert ls["type"] in {"circle", "ellipse", "superellipse", "polygon"}
    assert "center_x" in ls and "center_y" in ls


def test_level_set_to_polygon_shape():
    ls = scl.level_set_2d(ideal_x=0.0, ideal_y=0.0, utility_level=-1.0)
    poly = scl.level_set_to_polygon(ls, num_samples=16)
    assert isinstance(poly, np.ndarray)
    assert poly.ndim == 2 and poly.shape[1] == 2
    assert len(poly) > 0


# Fix package F11: level_set_to_polygon checks the dict it is given
# (review findings S05c-009, S03a-003, S03a-011).
def _f11_polygon():
    dm = scl.make_dist_config(distance_type="manhattan", salience_weights=[1.0, 1.0])
    return scl.level_set_2d(3.0, 4.0, -1.0, scl.make_loss_config(loss_type="linear"), dm)


def _f11_circle():
    return scl.level_set_2d(0.0, 0.0, -1.0, scl.make_loss_config(loss_type="linear"))


def _f11_superellipse(p):
    ls = _f11_circle()
    ls.update(type="superellipse", param1=1.0, exponent_p=p)
    return ls


@pytest.mark.parametrize("distance_type", ["manhattan", "chebyshev"])
def test_polygon_level_set_reports_the_ideal_point_as_its_centre(distance_type):
    dc = scl.make_dist_config(distance_type=distance_type, salience_weights=[1.0, 1.0])
    ls = scl.level_set_2d(3.0, 4.0, -1.0, scl.make_loss_config(loss_type="linear"), dc)
    assert ls["type"] == "polygon"
    assert ls["center_x"] == 3.0 and ls["center_y"] == 4.0
    np.testing.assert_allclose(ls["vertices"].mean(axis=0), [3.0, 4.0], atol=1e-12)


def test_level_set_to_polygon_needs_exactly_4_polygon_vertices():
    ls = _f11_polygon()
    np.testing.assert_array_equal(scl.level_set_to_polygon(ls), ls["vertices"])
    v = ls["vertices"]
    cases = [
        (np.vstack([v, [[9, 9], [8, 8]]]), "a matrix with 6 rows and 2 columns"),
        (np.vstack([v, [[9, 9]]]), "a matrix with 5 rows and 2 columns"),
        (v[:3], "a matrix with 3 rows and 2 columns"),
        (np.zeros((0, 2)), "a matrix with 0 rows and 2 columns"),
        ([1.0, 2.0, 3.0, 4.0], "a list of length 4"),
        ([], "a list of length 0"),
        ([[1], [2], [3], [4]], "a matrix with 4 rows and 1 columns"),
        ([[1, 2], [3]], "a list of length 2"),
        ([["a", "b"]] * 4, "a list of length 4"),
        (np.where(np.arange(8).reshape(4, 2) == 2, np.nan, v), "a value that is not finite"),
    ]
    for bad_vertices, got in cases:
        bad = dict(ls, vertices=bad_vertices)
        with pytest.raises(ValueError, match="must be 4 rows of 2 finite numbers") as e:
            scl.level_set_to_polygon(bad)
        assert got in str(e.value)
    for bad in (dict(ls, vertices=None), {k: x for k, x in ls.items() if k != "vertices"}):
        with pytest.raises(ValueError, match=r'has no "vertices" \(the 4 corner points\)'):
            scl.level_set_to_polygon(bad)


def test_level_set_to_polygon_checks_the_superellipse_exponent():
    for p in (0, -2, 0.999, 100.5, 5000):
        with pytest.raises(
            ValueError,
            match=r'"exponent_p" \(the exponent\) of level_set must be from 1 to 100',
        ):
            scl.level_set_to_polygon(_f11_superellipse(p), 8)
    for p in (float("nan"), float("inf"), "2", [2, 3], True):
        with pytest.raises(
            ValueError,
            match=r'"exponent_p" \(the exponent\) of level_set must be a single finite number',
        ):
            scl.level_set_to_polygon(_f11_superellipse(p), 8)
    for p in (1, 1.5, 100):
        poly = scl.level_set_to_polygon(_f11_superellipse(p), 8)
        assert poly.shape == (8, 2) and np.all(np.isfinite(poly))


def test_level_set_to_polygon_refuses_a_negative_radius_or_semi_axis():
    with pytest.raises(
        ValueError,
        match=r'"param0" \(the radius\) of level_set must not be negative, but got -3',
    ):
        scl.level_set_to_polygon(dict(_f11_circle(), param0=-3.0))
    ell = dict(_f11_circle(), type="ellipse", param1=-1.0)
    with pytest.raises(ValueError, match=r'"param1" \(the second semi-axis\)'):
        scl.level_set_to_polygon(ell)
    ell.update(param0=-1.0, param1=1.0)
    with pytest.raises(ValueError, match=r'"param0" \(the first semi-axis\)'):
        scl.level_set_to_polygon(ell)


def test_level_set_to_polygon_gives_an_error_for_a_broken_dict():
    ls = _f11_circle()
    with pytest.raises(
        ValueError,
        match=r'has no "center_x".*which a "circle" level set needs. It has: type, radius',
    ):
        scl.level_set_to_polygon({"type": "circle", "radius": 2})
    with pytest.raises(ValueError, match=r'has no "param0" \(the radius\)'):
        scl.level_set_to_polygon({"type": "circle", "center_x": 0.0, "center_y": 0.0})
    with pytest.raises(
        ValueError, match=r'has no "param1" \(the second semi-axis\), which an "ellipse"'
    ):
        scl.level_set_to_polygon(
            {"type": "ellipse", "center_x": 0.0, "center_y": 0.0, "param0": 2.0}
        )
    with pytest.raises(ValueError, match=r'level_set has no "type". It has: nothing'):
        scl.level_set_to_polygon({})
    with pytest.raises(ValueError, match=r'"center_x" \(the x coordinate of the centre\)'):
        scl.level_set_to_polygon(dict(ls, center_x=float("inf")))
    with pytest.raises(ValueError, match=r'has type \'square\', but the type must be "circle"'):
        scl.level_set_to_polygon(dict(ls, type="square"))
    with pytest.raises(ValueError, match="but the type must be"):
        scl.level_set_to_polygon(dict(ls, type=0))
    with pytest.raises(
        ValueError, match=r"must be the value returned by level_set_2d\(\), but got 'circle'"
    ):
        scl.level_set_to_polygon("circle")
    with pytest.raises(ValueError, match="but got a list of length 3"):
        scl.level_set_to_polygon([1, 2, 3])
    with pytest.raises(ValueError, match="but got None"):
        scl.level_set_to_polygon(None)


def test_level_set_to_polygon_ignores_keys_the_type_does_not_use():
    ls = _f11_circle()
    want = scl.level_set_to_polygon(ls, 8)
    extra = dict(ls, param1=-9.0, exponent_p=-2.0, vertices=[1, 2, 3, 4, 5, 6], note="mine")
    np.testing.assert_array_equal(scl.level_set_to_polygon(extra, 8), want)
    whole = dict(ls, param0=1, center_x=0)
    np.testing.assert_allclose(scl.level_set_to_polygon(whole, 8), want, atol=1e-12)
    minimal = {"type": "circle", "center_x": 0.0, "center_y": 0.0, "param0": ls["param0"]}
    np.testing.assert_array_equal(scl.level_set_to_polygon(minimal, 8), want)


@pytest.mark.parametrize("level", [0.0, -1.0])
@pytest.mark.parametrize(
    "dist_kwargs",
    [
        dict(distance_type="euclidean", salience_weights=[1.0, 1.0]),
        dict(distance_type="euclidean", salience_weights=[1.0, 2.0]),
        dict(distance_type="minkowski", order_p=3.0, salience_weights=[1.0, 2.0]),
        dict(distance_type="manhattan", salience_weights=[1.0, 2.0]),
        dict(distance_type="chebyshev", salience_weights=[1.0, 2.0]),
    ],
)
def test_every_level_set_from_level_set_2d_still_converts(dist_kwargs, level):
    lc = scl.make_loss_config(loss_type="linear")
    dc = scl.make_dist_config(**dist_kwargs)
    ls = scl.level_set_2d(3.0, 4.0, level, lc, dc)
    p1 = scl.level_set_to_polygon(ls, 16)
    p2 = scl.level_set_polygon_2d(3.0, 4.0, level, lc, dc, num_samples=16)
    assert np.all(np.isfinite(p1))
    np.testing.assert_allclose(p1, p2, rtol=0, atol=1e-12)


def test_level_set_polygon_2d_matches_two_step_path():
    """One-call level-set polygon matches level_set_2d → level_set_to_polygon."""
    lc = scl.make_loss_config(loss_type="linear", sensitivity=1.0)
    dc = scl.make_dist_config(distance_type="euclidean", salience_weights=[1.0, 1.0])
    n = 24
    ul = -0.5
    poly1 = scl.level_set_polygon_2d(1.0, -0.5, ul, lc, dc, num_samples=n)
    ls = scl.level_set_2d(1.0, -0.5, ul, lc, dc)
    poly2 = scl.level_set_to_polygon(ls, num_samples=n)
    np.testing.assert_allclose(poly1, poly2, rtol=0, atol=1e-12)


def test_ic_polygon_2d_matches_four_call_path():
    """Compound IC polygon matches calculate_distance → … → level_set_to_polygon."""
    lc = scl.make_loss_config(loss_type="linear", sensitivity=1.0)
    dc = scl.make_dist_config(distance_type="euclidean", salience_weights=[1.0, 1.0])
    n = 32
    poly1 = scl.ic_polygon_2d(1.0, 2.0, 4.0, 6.0, lc, dc, num_samples=n)
    d = scl.calculate_distance([1.0, 2.0], [4.0, 6.0], dc)
    ul = scl.distance_to_utility(d, lc)
    ls = scl.level_set_2d(1.0, 2.0, ul, lc, dc)
    poly4 = scl.level_set_to_polygon(ls, num_samples=n)
    np.testing.assert_allclose(poly1, poly4, rtol=0, atol=1e-12)


# Fix package F09: a bad loss setting is an error, not an empty result.
def test_level_set_1d_gives_an_error_for_a_bad_loss_setting():
    lc = scl.make_loss_config(loss_type="linear", sensitivity=-1.0)
    with pytest.raises(scl.SCSInvalidArgumentError) as excinfo:
        scl.level_set_1d(ideal=0.0, weight=1.0, utility_level=-1.0, loss_config=lc)
    assert (
        "level_set_1d: sensitivity is -1, but linear loss needs a sensitivity "
        "that is finite and greater than 0."
    ) in str(excinfo.value)
    # A level no point has is still an empty result.
    assert len(scl.level_set_1d(ideal=0.0, weight=1.0, utility_level=1.0)) == 0


# Fix package F09: Gaussian curves through far reference points.
def test_gaussian_ic_interval_1d_works_for_a_reference_point_7_away():
    lc = scl.make_loss_config(loss_type="gaussian")
    dc = scl.make_dist_config(salience_weights=[1.0])
    # Before the fix this returned no points.
    pts = scl.ic_interval_1d(0.0, 7.0, lc, dc)
    assert pts.tolist() == [-7.0, 7.0]


def test_gaussian_ic_polygon_2d_works_for_a_reference_point_7_away():
    lc = scl.make_loss_config(loss_type="gaussian")
    dc = scl.make_dist_config(distance_type="euclidean", salience_weights=[1.0, 1.0])
    # Before the fix this was an error.
    poly = scl.ic_polygon_2d(0.0, 0.0, 7.0, 0.0, lc, dc, num_samples=64)
    assert poly.shape == (64, 2)
    np.testing.assert_allclose(np.hypot(poly[:, 0], poly[:, 1]), 7.0, rtol=1e-12)
    np.testing.assert_allclose(poly[0], [7.0, 0.0], atol=1e-12)


def test_ic_interval_1d_matches_three_call_path():
    """Compound 1D IC matches calculate_distance → distance_to_utility → level_set_1d."""
    lc = scl.make_loss_config(loss_type="linear", sensitivity=1.0)
    dc = scl.make_dist_config(salience_weights=[1.0])
    ideal, ref = 0.5, 1.2
    p1 = scl.ic_interval_1d(ideal, ref, lc, dc)
    d = scl.calculate_distance([ideal], [ref], dc)
    ul = scl.distance_to_utility(d, lc)
    p3 = scl.level_set_1d(ideal, weight=1.0, utility_level=ul, loss_config=lc)
    np.testing.assert_allclose(p1, p3, rtol=0, atol=1e-12)


# ---------------------------------------------------------------------------
# B5 — convex hull
# ---------------------------------------------------------------------------


def test_convex_hull_2d_square():
    pts = [0.0, 0.0, 1.0, 0.0, 1.0, 1.0, 0.0, 1.0, 0.5, 0.5]  # 5th point interior
    hull = scl.convex_hull_2d(pts)
    assert hull.shape == (4, 2)


# ---------------------------------------------------------------------------
# B5 — majority preference
# ---------------------------------------------------------------------------


def test_majority_prefers_2d_basic():
    # Voters at (-1,-1),(1,-1),(1,1): 2 out of 3 are closer to A=(0,0) than B=(5,0)
    result = scl.majority_prefers_2d([0.0, 0.0], [5.0, 0.0], _VOTERS_XY)
    assert isinstance(result, bool)


def test_weighted_majority_prefers_2d_basic():
    weights = [1.0, 1.0, 1.0]
    result = scl.weighted_majority_prefers_2d([0.0, 0.0], [5.0, 0.0], _VOTERS_XY, weights)
    assert isinstance(result, bool)


def test_pairwise_matrix_2d_shape():
    mat = scl.pairwise_matrix_2d(_ALTS_XY, _VOTERS_XY)
    assert mat.shape == (_N_ALTS, _N_ALTS)
    assert mat.dtype == np.int32
    # Diagonal must be 0 (SCS_PAIRWISE_TIE)
    assert np.all(np.diag(mat) == 0)
    # Antisymmetry: M[i,j] == -M[j,i]
    for i in range(_N_ALTS):
        for j in range(_N_ALTS):
            assert mat[i, j] == -mat[j, i]


# ---------------------------------------------------------------------------
# B5 — Copeland
# ---------------------------------------------------------------------------


def test_copeland_scores_2d_shape():
    scores = scl.copeland_scores_2d(_ALTS_XY, _VOTERS_XY)
    assert scores.shape == (_N_ALTS,)
    assert scores.dtype == np.int32


def test_copeland_winner_2d_in_range():
    w = scl.copeland_winner_2d(_ALTS_XY, _VOTERS_XY)
    assert 0 <= w < _N_ALTS


# ---------------------------------------------------------------------------
# B5 — Condorcet and core (continuous)
# ---------------------------------------------------------------------------


def test_has_condorcet_winner_2d_bool():
    result = scl.has_condorcet_winner_2d(_ALTS_XY, _VOTERS_XY)
    assert isinstance(result, bool)


def test_condorcet_winner_2d_returns_int_or_none():
    result = scl.condorcet_winner_2d(_ALTS_XY, _VOTERS_XY)
    assert result is None or (isinstance(result, int) and 0 <= result < _N_ALTS)


def test_core_2d_returns_dict_or_none():
    result = scl.core_2d(_VOTERS_XY)
    assert result is None or (isinstance(result, dict) and "x" in result and "y" in result)


# ---------------------------------------------------------------------------
# B5 — uncovered set
# ---------------------------------------------------------------------------


def test_uncovered_set_2d_nonempty():
    uc = scl.uncovered_set_2d(_ALTS_XY, _VOTERS_XY)
    assert uc.dtype == np.int32
    assert len(uc) > 0
    assert all(0 <= idx < _N_ALTS for idx in uc)


# Review finding S03b-003: each alternative keeps its own index.
_DUP_VOTERS = [1.0, 1.0, 1.0, 1.1, 1.1, 1.0]


def test_uncovered_set_2d_reports_two_alternatives_at_one_point_separately():
    uc = scl.uncovered_set_2d([1, 1, 1, 1, 3, 3], _DUP_VOTERS)
    assert uc.tolist() == [0, 1]
    # The same two alternatives covered by alternative 0: neither is reported.
    uc = scl.uncovered_set_2d([1, 1, 3, 3, 3, 3], _DUP_VOTERS)
    assert uc.tolist() == [0]


def test_uncovered_set_2d_reports_a_winner_that_is_not_first_by_its_index():
    uc = scl.uncovered_set_2d([3, 3, 5, 5, 1, 1], _DUP_VOTERS)
    assert uc.tolist() == [2]


def test_uncovered_set_2d_reports_every_alternative_of_a_cycle_with_a_repeat():
    alts = [0, 1, 1, 0, -1, 0, 1, 0]
    voters = [0.3, 1, 1, -2, -1, 0.3]
    assert scl.uncovered_set_2d(alts, voters).tolist() == [0, 1, 2, 3]


def test_uncovered_set_boundary_2d_shape():
    pts = scl.uncovered_set_boundary_2d(_VOTERS_XY)
    assert isinstance(pts, np.ndarray)
    assert pts.ndim == 2 and pts.shape[1] == 2


# ---------------------------------------------------------------------------
# B5 — Plurality
# ---------------------------------------------------------------------------


def test_plurality_scores_shape(spatial_profile):
    scores = scl.plurality_scores(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert scores.shape == (n_alts,)
    assert scores.dtype == np.int32
    assert scores.sum() == spatial_profile.dims()[0]


def test_plurality_all_winners_nonempty(spatial_profile):
    winners = scl.plurality_all_winners(spatial_profile)
    assert winners.dtype == np.int32
    assert len(winners) >= 1


def test_plurality_one_winner_in_range(spatial_profile):
    w = scl.plurality_one_winner(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert 0 <= w < n_alts


# ---------------------------------------------------------------------------
# B5 — Borda
# ---------------------------------------------------------------------------


def test_borda_scores_shape(spatial_profile):
    scores = scl.borda_scores(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert scores.shape == (n_alts,)
    assert scores.dtype == np.int32


def test_borda_all_winners_nonempty(spatial_profile):
    winners = scl.borda_all_winners(spatial_profile)
    assert len(winners) >= 1


def test_borda_one_winner_in_range(spatial_profile):
    w = scl.borda_one_winner(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert 0 <= w < n_alts


def test_borda_ranking_permutation(spatial_profile):
    ranking = scl.borda_ranking(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert sorted(ranking.tolist()) == list(range(n_alts))


# ---------------------------------------------------------------------------
# B5 — Anti-plurality
# ---------------------------------------------------------------------------


def test_antiplurality_scores_shape(spatial_profile):
    scores = scl.antiplurality_scores(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert scores.shape == (n_alts,)


def test_antiplurality_one_winner_in_range(spatial_profile):
    w = scl.antiplurality_one_winner(spatial_profile)
    _, n_alts = spatial_profile.dims()
    assert 0 <= w < n_alts


# ---------------------------------------------------------------------------
# B5 — Scoring rule
# ---------------------------------------------------------------------------


def test_scoring_rule_scores_borda_equivalence(spatial_profile):
    """scoring_rule_scores with linear weights must equal Borda scores."""
    _, n_alts = spatial_profile.dims()
    weights = [float(n_alts - 1 - r) for r in range(n_alts)]
    sr_scores = scl.scoring_rule_scores(spatial_profile, weights)
    borda = scl.borda_scores(spatial_profile).astype(np.float64)
    np.testing.assert_array_almost_equal(sr_scores, borda)


def test_scoring_rule_one_winner_in_range(spatial_profile):
    _, n_alts = spatial_profile.dims()
    weights = [float(n_alts - 1 - r) for r in range(n_alts)]
    w = scl.scoring_rule_one_winner(spatial_profile, weights)
    assert 0 <= w < n_alts


# ---------------------------------------------------------------------------
# B5 — Approval voting
# ---------------------------------------------------------------------------


def test_approval_scores_spatial_shape():
    scores = scl.approval_scores_spatial(_ALTS_XY, _VOTERS_XY, threshold=2.0)
    assert scores.shape == (_N_ALTS,)
    assert scores.dtype == np.int32


def test_approval_all_winners_spatial_result():
    winners = scl.approval_all_winners_spatial(_ALTS_XY, _VOTERS_XY, threshold=2.0)
    assert winners.dtype == np.int32
    assert all(0 <= w < _N_ALTS for w in winners)


def test_approval_scores_topk_shape(spatial_profile):
    scores = scl.approval_scores_topk(spatial_profile, k=1)
    _, n_alts = spatial_profile.dims()
    assert scores.shape == (n_alts,)


def test_approval_all_winners_topk_nonempty(spatial_profile):
    _, n_alts = spatial_profile.dims()
    winners = scl.approval_all_winners_topk(spatial_profile, k=1)
    assert len(winners) >= 1


# ---------------------------------------------------------------------------
# B5 — Social rankings
# ---------------------------------------------------------------------------


def test_rank_by_scores_permutation():
    scores = [3.0, 1.0, 2.0]
    ranking = scl.rank_by_scores(scores)
    assert sorted(ranking.tolist()) == [0, 1, 2]
    assert ranking[0] == 0  # alt 0 has highest score


def test_pairwise_ranking_from_matrix_permutation():
    mat = scl.pairwise_matrix_2d(_ALTS_XY, _VOTERS_XY)
    ranking = scl.pairwise_ranking_from_matrix(mat)
    assert sorted(ranking.tolist()) == list(range(_N_ALTS))


# ---------------------------------------------------------------------------
# B5 — Pareto and Condorcet predicates
# ---------------------------------------------------------------------------


def test_pareto_set_nonempty(ic_profile):
    ps = scl.pareto_set(ic_profile)
    assert len(ps) >= 1


def test_is_pareto_efficient_type(ic_profile):
    result = scl.is_pareto_efficient(ic_profile, alt_index=0)
    assert isinstance(result, bool)


def test_has_condorcet_winner_profile_type(ic_profile):
    result = scl.has_condorcet_winner_profile(ic_profile)
    assert isinstance(result, bool)


def test_condorcet_winner_profile_none_or_int(ic_profile):
    result = scl.condorcet_winner_profile(ic_profile)
    n_alts = ic_profile.dims()[1]
    assert result is None or (isinstance(result, int) and 0 <= result < n_alts)


def test_is_condorcet_consistent_type(ic_profile):
    result = scl.is_condorcet_consistent(ic_profile, alt_index=0)
    assert isinstance(result, bool)


def test_is_majority_consistent_type(ic_profile):
    result = scl.is_majority_consistent(ic_profile, alt_index=0)
    assert isinstance(result, bool)


def test_condorcet_winner_is_majority_consistent(ic_profile):
    """A Condorcet winner passes both predicates (the fixture may have none)."""
    w = scl.condorcet_winner_profile(ic_profile)
    if w is not None:
        assert scl.is_condorcet_consistent(ic_profile, w)
        assert scl.is_majority_consistent(ic_profile, w)


def _cycle_profile():
    """Voter 0 A>B>C, voter 1 B>C>A, voter 2 C>A>B: no Condorcet winner."""
    return scl.profile_from_utility_matrix([3, 2, 1, 1, 3, 2, 2, 1, 3], n_voters=3, n_alts=3)


# Review finding S02c-004: an alternative that does not exist is an error, with
# the same sentence as in R apart from the argument name and numbering.
@pytest.mark.parametrize(
    "fn_name", ["is_pareto_efficient", "is_condorcet_consistent", "is_majority_consistent"]
)
@pytest.mark.parametrize("bad", [-1, 3, 99])
def test_predicates_reject_an_alternative_that_does_not_exist(spatial_profile, fn_name, bad):
    fn = getattr(scl, fn_name)
    for prof in (spatial_profile, _cycle_profile()):
        with pytest.raises(ValueError) as excinfo:
            fn(prof, bad)
        assert str(excinfo.value) == (
            f"{fn_name}: alt_index is {bad}, but the profile has 3 alternatives. "
            "Enter a whole number from 0 to 2."
        )


# The majority criterion (Felsenthal 2012, section 3.2.1.3; owner decision Q28):
# an alternative ranked first by more than half of the voters must win.


def _no_first_majority_profile():
    """2 voters B>A>C, 2 voters C>A>B, 1 voter A>B>C.

    A is the Condorcet winner and no alternative is first for more than half
    of the voters (review finding S02c-003). This profile tells the two
    predicates apart.
    """
    return scl.profile_from_utility_matrix(
        [2, 3, 1, 2, 3, 1, 2, 1, 3, 2, 1, 3, 3, 2, 1], n_voters=5, n_alts=3
    )


def test_is_majority_consistent_is_true_only_for_a_first_place_majority_alternative():
    # Voters 0 and 2 rank A first, voter 1 ranks B first: A has 2 of 3.
    prof = scl.profile_from_utility_matrix([3, 2, 1, 2, 3, 1, 3, 2, 1], n_voters=3, n_alts=3)
    assert scl.is_majority_consistent(prof, 0) is True
    assert scl.is_majority_consistent(prof, 1) is False
    assert scl.is_majority_consistent(prof, 2) is False


def test_both_predicates_pass_every_alternative_on_a_cycle():
    prof = _cycle_profile()
    assert scl.condorcet_winner_profile(prof) is None
    for alt in range(3):
        assert scl.is_condorcet_consistent(prof, alt) is True
        assert scl.is_majority_consistent(prof, alt) is True


def test_the_two_predicates_differ_when_the_condorcet_winner_has_no_first_place_majority():
    prof = _no_first_majority_profile()
    assert scl.condorcet_winner_profile(prof) == 0
    assert scl.is_condorcet_consistent(prof, 0) is True
    assert scl.is_condorcet_consistent(prof, 1) is False
    assert scl.is_condorcet_consistent(prof, 2) is False
    for alt in range(3):
        assert scl.is_majority_consistent(prof, alt) is True


def test_exactly_half_of_the_voters_is_not_a_first_place_majority():
    # Voters 0 and 1 A>B>C, voter 2 B>C>A, voter 3 C>B>A: A is first for 2 of 4.
    prof = scl.profile_from_utility_matrix(
        [3, 2, 1, 3, 2, 1, 1, 3, 2, 1, 2, 3], n_voters=4, n_alts=3
    )
    for alt in range(3):
        assert scl.is_majority_consistent(prof, alt) is True


def test_is_condorcet_consistent_implies_is_majority_consistent(spatial_profile):
    for prof in (spatial_profile, _cycle_profile(), _no_first_majority_profile()):
        for alt in range(3):
            if scl.is_condorcet_consistent(prof, alt):
                assert scl.is_majority_consistent(prof, alt)


# ---------------------------------------------------------------------------
# B5 — Invalid-argument error propagation
# ---------------------------------------------------------------------------


def test_bad_tie_break_raises():
    sm = scl.StreamManager(master_seed=1, stream_names=["x"])
    with pytest.raises(ValueError, match="tie_break"):
        scl.plurality_one_winner(
            scl.profile_impartial_culture(n_voters=4, n_alts=3, stream_manager=sm, stream_name="x"),
            tie_break="invalid",
        )


def test_random_tie_break_without_stream_raises(spatial_profile):
    with pytest.raises(ValueError, match="StreamManager"):
        scl.borda_one_winner(spatial_profile, tie_break="random")


# ---------------------------------------------------------------------------
# Centrality measures
# ---------------------------------------------------------------------------

_CV3 = np.array([-1.0, 0.0,  0.0, 0.0,  1.0, 0.0])   # three voters on x-axis
_GM2 = np.array([1.0, 2.0,  4.0, 8.0])                # two voters; geo-mean (2,4)


def test_marginal_median_2d_returns_tuple():
    result = scl.marginal_median_2d(_CV3)
    assert isinstance(result, tuple)
    assert len(result) == 2


def test_marginal_median_2d_collinear():
    x, y = scl.marginal_median_2d(_CV3)
    assert abs(x - 0.0) < 1e-10
    assert abs(y - 0.0) < 1e-10


def test_marginal_median_2d_even_n_averages_middles():
    # Four x-coords: -2,-1,1,2 → median = 0
    voters = np.array([-2.0, 0.0,  -1.0, 0.0,  1.0, 0.0,  2.0, 0.0])
    x, y = scl.marginal_median_2d(voters)
    assert abs(x - 0.0) < 1e-10


def test_marginal_median_2d_empty_raises():
    with pytest.raises(SCSInvalidArgumentError):
        scl.marginal_median_2d(np.array([]))


def test_centroid_2d_returns_tuple():
    result = scl.centroid_2d(_CV3)
    assert isinstance(result, tuple)
    assert len(result) == 2


def test_centroid_2d_collinear():
    x, y = scl.centroid_2d(_CV3)
    assert abs(x - 0.0) < 1e-10
    assert abs(y - 0.0) < 1e-10


def test_centroid_2d_single_voter():
    x, y = scl.centroid_2d(np.array([3.5, -7.2]))
    assert abs(x - 3.5) < 1e-10
    assert abs(y - (-7.2)) < 1e-10


def test_centroid_2d_empty_raises():
    with pytest.raises(SCSInvalidArgumentError):
        scl.centroid_2d(np.array([]))


def test_geometric_mean_2d_returns_tuple():
    result = scl.geometric_mean_2d(_GM2)
    assert isinstance(result, tuple)
    assert len(result) == 2


def test_geometric_mean_2d_correct_value():
    x, y = scl.geometric_mean_2d(_GM2)
    assert abs(x - 2.0) < 1e-10
    assert abs(y - 4.0) < 1e-10


def test_geometric_mean_2d_negative_coords_raises():
    with pytest.raises(SCSInvalidArgumentError, match="strictly positive"):
        scl.geometric_mean_2d(_CV3)  # _CV3 has x=-1 (non-positive)


def test_geometric_mean_2d_empty_raises():
    with pytest.raises(SCSInvalidArgumentError):
        scl.geometric_mean_2d(np.array([]))


# Fix package F12: a count of 0 is an error wherever at least 1 is needed
# (review finding S03b-009). Before F12 these calls returned None, an empty
# profile or zeros.
_F12_ALTS = [0.0, 0.0, 1.0, 0.0, 0.0, 1.0]
_F12_VOTERS = [0.0, 0.0, 1.0, 1.0, 2.0, 0.0]


@pytest.mark.parametrize(
    "call",
    [
        lambda: scl.condorcet_winner_2d([], _F12_VOTERS),
        lambda: scl.has_condorcet_winner_2d([], _F12_VOTERS),
        lambda: scl.uncovered_set_2d([], _F12_VOTERS),
        lambda: scl.copeland_scores_2d([], _F12_VOTERS),
        lambda: scl.copeland_winner_2d([], _F12_VOTERS),
        lambda: scl.profile_build_spatial([], _F12_VOTERS),
        lambda: scl.approval_scores_spatial([], _F12_VOTERS, 1.0),
        lambda: scl.approval_all_winners_spatial([], _F12_VOTERS, 1.0),
    ],
)
def test_no_alternatives_is_an_error(call):
    with pytest.raises(scl.SCSError, match=r"n_alts must be from 1 to \d+, but got 0"):
        call()


@pytest.mark.parametrize(
    "call",
    [
        lambda: scl.condorcet_winner_2d(_F12_ALTS, []),
        lambda: scl.has_condorcet_winner_2d(_F12_ALTS, []),
        lambda: scl.uncovered_set_2d(_F12_ALTS, []),
        lambda: scl.copeland_scores_2d(_F12_ALTS, []),
        lambda: scl.copeland_winner_2d(_F12_ALTS, []),
        lambda: scl.profile_build_spatial(_F12_ALTS, []),
        lambda: scl.approval_scores_spatial(_F12_ALTS, [], 1.0),
        lambda: scl.approval_all_winners_spatial(_F12_ALTS, [], 1.0),
        lambda: scl.core_2d([]),
        lambda: scl.winset_2d([0.0, 0.0], []),
        lambda: scl.majority_prefers_2d([0.0, 0.0], [1.0, 1.0], []),
    ],
)
def test_no_voters_is_an_error(call):
    with pytest.raises(scl.SCSError, match=r"n_voters must be from 1 to \d+, but got 0"):
        call()


# Fix package F13: an option that names no value is an error, never a default
# (review findings S03a-002, S03c-003).
def test_unknown_loss_type_name_is_an_error():
    lc = scl.make_loss_config(loss_type="linear")
    lc.loss_type = "bogus"
    with pytest.raises(ValueError, match="loss_type"):
        scl.distance_to_utility(2.0, lc)


def test_unknown_distance_type_name_is_an_error():
    dc = scl.make_dist_config(distance_type="euclidean", salience_weights=[1.0, 1.0])
    dc.distance_type = "bogus"
    with pytest.raises(ValueError, match="distance_type"):
        scl.level_set_2d(0.0, 0.0, -1.0, scl.make_loss_config(loss_type="linear"), dc)


def test_unknown_option_number_is_refused_by_the_library():
    """A raw number that names no option, sent straight to the C API."""
    from socialchoicelab._loader import _ffi, _lib

    lc = _ffi.new("SCS_LossConfig *")
    lc.loss_type = 99
    lc.sensitivity = 1.0
    out = _ffi.new("double *")
    err = _ffi.new("char[]", 256)
    assert _lib.scs_distance_to_utility(2.0, lc, out, err, 256) == 1
    assert _ffi.string(err).decode() == (
        "scs_distance_to_utility: loss_cfg->loss_type is 99, but it must be "
        "0 (linear), 1 (quadratic) or 2 (gaussian)."
    )
