"""Review package F17, with owner answers Q38 and Q65.

A list of 2D points is a flat sequence x1, y1, x2, y2, ... or a 2D array with
one row per point and 2 columns. Both mean the same points. An odd number of
values, an array that is not n by 2 and an array with 3 dimensions are errors.
Whole numbers, option names and objects are checked.

The sentences are the same as in r/tests/testthat/test_point_shapes.R, apart
from the argument names and how a rejected value is described.
"""

import numpy as np
import pytest

import socialchoicelab as scl

FIX = (
    "Supply either a flat list of numbers x1, y1, x2, y2, ... or a matrix "
    "with one row per point and 2 columns (x, y)."
)

# Five voters and three alternatives, as flat lists and as arrays.
V = [0, 0, 1, 0, 0, 1, 2, 2, -1, 3]
A = [0, 0, 2, 1, -1, 2]
VM = np.array(V, dtype=float).reshape(-1, 2)
AM = np.array(A, dtype=float).reshape(-1, 2)
W = [1, 2, 1, 1, 3]
INT_MAX = 2147483647


def _message(call) -> str:
    with pytest.raises(Exception) as info:
        call()
    return str(info.value)


def _plain(value):
    """A result in a form that == can compare."""
    if isinstance(value, dict):
        return {k: _plain(v) for k, v in value.items()}
    if isinstance(value, np.ndarray):
        return value.tolist()
    if isinstance(value, tuple):
        return list(value)
    return value


def _positive(xy):
    # The geometric mean needs positive coordinates.
    if xy is None:
        return xy
    try:
        return np.abs(np.asarray(xy, dtype=float)) + 1
    except (TypeError, ValueError):
        return xy


# Every function that takes a list of points: the names of its point
# arguments and a call that returns a comparable value.
CALLS = {
    "convex_hull_2d": (("points",), lambda points: scl.convex_hull_2d(points)),
    "majority_prefers_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.majority_prefers_2d([0, 0], [1, 1], voter_ideals),
    ),
    "weighted_majority_prefers_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.weighted_majority_prefers_2d([0, 0], [1, 1], voter_ideals, W),
    ),
    "pairwise_matrix_2d": (("alts", "voter_ideals"), scl.pairwise_matrix_2d),
    "copeland_scores_2d": (("alts", "voter_ideals"), scl.copeland_scores_2d),
    "copeland_winner_2d": (("alts", "voter_ideals"), scl.copeland_winner_2d),
    "has_condorcet_winner_2d": (("alts", "voter_ideals"), scl.has_condorcet_winner_2d),
    "condorcet_winner_2d": (("alts", "voter_ideals"), scl.condorcet_winner_2d),
    "uncovered_set_2d": (("alts", "voter_ideals"), scl.uncovered_set_2d),
    "core_2d": (("voter_ideals",), scl.core_2d),
    "uncovered_set_boundary_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.uncovered_set_boundary_2d(voter_ideals, grid_resolution=5),
    ),
    "marginal_median_2d": (("voter_ideals",), scl.marginal_median_2d),
    "centroid_2d": (("voter_ideals",), scl.centroid_2d),
    "geometric_mean_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.geometric_mean_2d(_positive(voter_ideals)),
    ),
    "winset_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.winset_2d([0.2, 0.3], voter_ideals).boundary(),
    ),
    "weighted_winset_2d": (
        ("voter_ideals",),
        lambda voter_ideals: scl.weighted_winset_2d([0.2, 0.3], voter_ideals, W).boundary(),
    ),
    "winset_with_veto_2d": (
        ("voter_ideals", "veto_ideals"),
        lambda voter_ideals, veto_ideals: scl.winset_with_veto_2d([0.2, 0.3], voter_ideals, veto_ideals=veto_ideals
        ).boundary(),
    ),
    "profile_build_spatial": (
        ("alts", "voter_ideals"),
        lambda alts, voter_ideals: scl.profile_build_spatial(alts, voter_ideals).export(),
    ),
    "approval_scores_spatial": (
        ("alts", "voter_ideals"),
        lambda alts, voter_ideals: scl.approval_scores_spatial(alts, voter_ideals, 2.0),
    ),
    "approval_all_winners_spatial": (
        ("alts", "voter_ideals"),
        lambda alts, voter_ideals: scl.approval_all_winners_spatial(
            alts, voter_ideals, 2.0
        ),
    ),
}


def _good(arg: str, as_matrix: bool):
    if arg in ("voter_ideals", "points"):
        return VM if as_matrix else V
    return AM if as_matrix else A


POINT_ARGS = [(name, arg) for name, (args, _) in CALLS.items() for arg in args]


@pytest.mark.parametrize("name", list(CALLS))
def test_a_matrix_and_a_flat_list_mean_the_same_points(name):
    args, call = CALLS[name]
    flat = call(*[_good(a, False) for a in args])
    mat = call(*[_good(a, True) for a in args])
    assert _plain(mat) == _plain(flat)
    # The memory layout of the array does not matter.
    fortran = call(*[np.asfortranarray(_good(a, True)) for a in args])
    assert _plain(fortran) == _plain(flat)


@pytest.mark.parametrize("name,arg", POINT_ARGS, ids=[f"{n}:{a}" for n, a in POINT_ARGS])
def test_a_wrong_shape_is_an_error(name, arg):
    args, call = CALLS[name]

    def with_bad(bad):
        vals = [_good(a, False) for a in args]
        vals[args.index(arg)] = bad
        return _message(lambda: call(*vals))

    def shape_msg(shape):
        return (
            f"{name}: {arg} has shape {shape}, but a matrix of 2D points must "
            f"have one row per point and 2 columns (x, y). {FIX}"
        )

    good = _good(arg, False)
    # Odd number of values: the last one used to be dropped.
    assert with_bad(good + [9]) == (
        f"{name}: {arg} has {len(good) + 1} values, but a flat list of 2D "
        f"points needs an even number (x1, y1, x2, y2, ...). {FIX}"
    )
    # n by 3: used to be read as pairs across the columns.
    assert with_bad(np.arange(12.0).reshape(4, 3)) == shape_msg("4 x 3")
    # 2 by n: the transposed array.
    assert with_bad(np.arange(8.0).reshape(4, 2).T) == shape_msg("2 x 4")
    # Three dimensions.
    assert with_bad(np.arange(12.0).reshape(3, 2, 2)) == shape_msg("3 x 2 x 2")
    # Not numbers.
    assert with_bad(["a", "b"]) == (
        f"{name}: {arg} must be numeric, but got a list of length 2. {FIX}"
    )
    assert with_bad(None if arg != "veto_ideals" else "ab") == (
        f"{name}: {arg} must be numeric, but got "
        f"{'None' if arg != 'veto_ideals' else repr('ab')}. {FIX}"
    )


def test_points_are_read_by_rows():
    assert scl.profile_build_spatial(AM, VM).get_ranking(0).tolist() == [0, 1, 2]
    assert scl.profile_build_spatial(A, V).get_ranking(0).tolist() == [0, 1, 2]
    # A list of pairs is a matrix of points.
    assert scl.centroid_2d([(0, 0), (2, 2)]) == (1.0, 1.0)
    # A result that is an array of points can be passed on as it is.
    hull = scl.convex_hull_2d(VM)
    assert np.array_equal(scl.convex_hull_2d(hull), hull)
    # A veto list may be empty.
    assert not scl.winset_with_veto_2d([0.2, 0.3], V, veto_ideals=[]).is_empty()
    assert not scl.winset_with_veto_2d([0.2, 0.3], V, veto_ideals=np.empty((0, 2))).is_empty()


def test_winset_contains_takes_one_x_and_one_y():
    ws = scl.winset_2d([0.2, 0.3], V)
    assert isinstance(ws.contains(0.3, 0.3), bool)
    assert _message(lambda: ws.contains([0.1, 0.2], [0.1, 0.2])) == (
        "contains: x must be a single number, but got [0.1, 0.2]. Supply one "
        "number, for example x = 1."
    )
    assert _message(lambda: ws.contains(0, None)) == (
        "contains: y must be a single number, but got None. Supply one "
        "number, for example y = 1."
    )


def test_competition_run_names_a_wrong_stream_manager():
    # Before F17: "'str' object has no attribute '_handle'".
    with pytest.raises(TypeError) as info:
        scl.competition_run([0, 0, 1, 1], ["sticker", "hunter"], V, stream_manager="x")
    assert str(info.value) == (
        "stream_manager must be a StreamManager object, but got 'x'. Create "
        "one with StreamManager(master_seed)."
    )


def test_calculate_distance_takes_two_flat_points():
    assert scl.calculate_distance([0, 0], [3, 4]) == 5.0
    m = np.ones((2, 3))
    # Before F17 this returned 2.449: one point in six dimensions.
    assert _message(lambda: scl.calculate_distance(m, m)) == (
        "calculate_distance: ideal must be one point given as a flat "
        "list of coordinates, but got an array of shape 2 x 3. Supply one "
        "number per dimension, for example ideal = [0, 1]."
    )
    assert _message(lambda: scl.calculate_distance([0, 0], m)).startswith(
        "calculate_distance: alt must be one point given as a flat list"
    )
    assert _message(lambda: scl.calculate_distance([0, 0], [1, 1, 1])) == (
        "calculate_distance: ideal has 2 coordinates but alt has 3. "
        "Supply two points with the same number of coordinates."
    )
    assert _message(lambda: scl.calculate_distance(None, [1, 1])).startswith(
        "calculate_distance: ideal must be one point given as a flat list "
        "of coordinates, but got None."
    )


def test_profile_from_utility_matrix_checks_the_shape():
    u = np.array([[1.0, 2.0, 3.0], [3.0, 2.0, 1.0]])
    assert scl.profile_from_utility_matrix(u, 2, 3).get_ranking(0).tolist() == [2, 1, 0]
    assert scl.profile_from_utility_matrix(u.ravel(), 2, 3).get_ranking(0).tolist() == [2, 1, 0]
    # Before F17 the transposed array ran and gave the ranking [1, 2, 0].
    assert _message(lambda: scl.profile_from_utility_matrix(u.T, 2, 3)) == (
        "profile_from_utility_matrix: utilities is a 3 by 2 matrix but "
        "n_voters = 2 and n_alts = 3. Supply a matrix with one row per voter "
        "and one column per alternative (use .T if yours is the other way "
        "round), or correct n_voters and n_alts."
    )
    assert _message(
        lambda: scl.profile_from_utility_matrix(np.ones((2, 3, 1)), 2, 3)
    ).startswith("profile_from_utility_matrix: utilities is a 2 by 3 by 1 matrix")
    assert _message(lambda: scl.profile_from_utility_matrix("abc", 1, 3)) == (
        "profile_from_utility_matrix: utilities must be a numeric vector, but "
        "got 'abc'. Supply numbers for utilities."
    )
    assert _message(lambda: scl.profile_from_utility_matrix(u, 2.5, 3)) == (
        "profile_from_utility_matrix: n_voters is 2.5, but it must be a single "
        "whole number from 1 to 2147483647."
    )


def test_pairwise_ranking_from_matrix_checks_values_before_converting():
    values = (
        "pairwise_ranking_from_matrix: every entry of the pairwise matrix must "
        "be -1 (loss), 0 (tie) or 1 (win), but other values were found. Supply "
        "the matrix that pairwise_matrix_2d() returns."
    )
    # Before F17 0.9 became 0 and the result was a full tie.
    assert _message(lambda: scl.pairwise_ranking_from_matrix([[0, 0.9], [-0.9, 0]])) == values
    # Before F17 the 64-bit value 2**33 + 1 wrapped to 1.
    wrap = np.array([[0, 2**33 + 1], [-1, 0]], dtype=np.int64)
    assert _message(lambda: scl.pairwise_ranking_from_matrix(wrap)) == values
    assert _message(lambda: scl.pairwise_ranking_from_matrix([[0, np.nan], [0, 0]])) == values
    assert _message(lambda: scl.pairwise_ranking_from_matrix("x")) == (
        "pairwise_ranking_from_matrix: pairwise_matrix must be a square numeric "
        "matrix with at least one row, but got 'x'. Supply the matrix that "
        "pairwise_matrix_2d() returns."
    )
    # Whole values stored as floats are accepted, as in R.
    assert scl.pairwise_ranking_from_matrix([[0.0, 1.0], [-1.0, 0.0]]).tolist() == [0, 1]
    assert scl.pairwise_ranking_from_matrix(scl.pairwise_matrix_2d(AM, VM)).tolist() == [0, 1, 2]


# ---------------------------------------------------------------------------
# Whole numbers
# ---------------------------------------------------------------------------


def _whole(fn, arg, shown, lo, hi=INT_MAX):
    return f"{fn}: {arg} is {shown}, but it must be a single whole number from {lo} to {hi}."


BAD_WHOLE = [(7.9, "7.9"), ("7", "'7'"), (True, "True"), (None, "None"), (3e9, "3000000000.0")]

K_CALLS = {
    "majority_prefers_2d": lambda k: scl.majority_prefers_2d([0, 0], [1, 1], V, k=k),
    "pairwise_matrix_2d": lambda k: scl.pairwise_matrix_2d(A, V, k=k),
    "copeland_scores_2d": lambda k: scl.copeland_scores_2d(A, V, k=k),
    "copeland_winner_2d": lambda k: scl.copeland_winner_2d(A, V, k=k),
    "has_condorcet_winner_2d": lambda k: scl.has_condorcet_winner_2d(A, V, k=k),
    "condorcet_winner_2d": lambda k: scl.condorcet_winner_2d(A, V, k=k),
    "core_2d": lambda k: scl.core_2d(V, k=k),
    "uncovered_set_2d": lambda k: scl.uncovered_set_2d(A, V, k=k),
    "uncovered_set_boundary_2d": lambda k: scl.uncovered_set_boundary_2d(
        V, grid_resolution=5, k=k
    ),
    "winset_2d": lambda k: scl.winset_2d([0, 0], V, k=k),
    "winset_with_veto_2d": lambda k: scl.winset_with_veto_2d([0, 0], V, k=k),
}


@pytest.mark.parametrize("name", list(K_CALLS))
def test_k_must_be_a_whole_number(name):
    call = K_CALLS[name]
    # The sentence R gives from .resolve_k. The number -1, which Python read
    # as a simple majority before F19, is refused like any other number
    # below 1, and so is "simple" in capital letters.
    for bad, shown in BAD_WHOLE + [(-1, "-1"), (0, "0"), ("Simple", "'Simple'")]:
        assert _message(lambda: call(bad)) == (
            f'{name}: k is {shown}, but it must be "simple" or a single whole '
            "number from 1 to 2147483647."
        )
    # A whole number stored as a float is the same as an int, as in R.
    call(3.0)
    call(np.int64(3))
    call("simple")


def _whole_cases():
    sm = scl.StreamManager(1, ["s"])
    prof = scl.profile_build_spatial(A, V)
    sampler = scl.make_voter_sampler("gaussian")
    ls = scl.level_set_2d(0, 0, -1)
    return [
        ("winset_2d", "num_samples", 4, INT_MAX, lambda x: scl.winset_2d([0, 0], V, num_samples=x)),
        (
            "weighted_winset_2d", "num_samples", 4, INT_MAX,
            lambda x: scl.weighted_winset_2d([0, 0], V, W, num_samples=x),
        ),
        (
            "winset_with_veto_2d", "num_samples", 4, INT_MAX,
            lambda x: scl.winset_with_veto_2d([0, 0], V, num_samples=x),
        ),
        (
            "level_set_to_polygon", "num_samples", 3, INT_MAX,
            lambda x: scl.level_set_to_polygon(ls, num_samples=x),
        ),
        (
            "level_set_polygon_2d", "num_samples", 3, INT_MAX,
            lambda x: scl.level_set_polygon_2d(0, 0, -1, num_samples=x),
        ),
        (
            "ic_polygon_2d", "num_samples", 3, INT_MAX,
            lambda x: scl.ic_polygon_2d(0, 0, 1, 1, num_samples=x),
        ),
        (
            "uncovered_set_boundary_2d", "grid_resolution", -INT_MAX, INT_MAX,
            lambda x: scl.uncovered_set_boundary_2d(V, grid_resolution=x),
        ),
        (
            "profile_impartial_culture", "n_voters", 1, INT_MAX,
            lambda x: scl.profile_impartial_culture(x, 3, sm, "s"),
        ),
        (
            "profile_impartial_culture", "n_alts", 1, INT_MAX,
            lambda x: scl.profile_impartial_culture(3, x, sm, "s"),
        ),
        (
            "profile_uniform_spatial", "n_voters", 1, INT_MAX,
            lambda x: scl.profile_uniform_spatial(x, 3, sm, "s"),
        ),
        (
            "profile_uniform_spatial", "n_alts", 1, INT_MAX,
            lambda x: scl.profile_uniform_spatial(3, x, sm, "s"),
        ),
        (
            "profile_gaussian_spatial", "n_voters", 1, INT_MAX,
            lambda x: scl.profile_gaussian_spatial(x, 3, sm, "s"),
        ),
        (
            "profile_gaussian_spatial", "n_alts", 1, INT_MAX,
            lambda x: scl.profile_gaussian_spatial(3, x, sm, "s"),
        ),
        ("approval_scores_topk", "k", 1, INT_MAX, lambda x: scl.approval_scores_topk(prof, x)),
        (
            "approval_all_winners_topk", "k", 1, INT_MAX,
            lambda x: scl.approval_all_winners_topk(prof, x),
        ),
        ("get_ranking", "voter", 0, 4, lambda x: prof.get_ranking(x)),
        ("draw_voters", "n", 1, 1073741823, lambda x: scl.draw_voters(x, sampler, sm, "s")),
        (
            "draw_voters", "n_dims", 1, INT_MAX,
            lambda x: scl.draw_voters(3, sampler, sm, "s", n_dims=x),
        ),
    ]


def test_counts_and_sample_sizes_must_be_whole_numbers():
    for fn, arg, lo, hi, call in _whole_cases():
        for bad, shown in BAD_WHOLE:
            assert _message(lambda: call(bad)) == _whole(fn, arg, shown, lo, hi), (fn, arg, bad)
    sm = scl.StreamManager(1, ["s"])
    prof = scl.profile_build_spatial(A, V)
    # Whole numbers stored as floats work, as in R.
    assert prof.get_ranking(1.0).tolist() == prof.get_ranking(1).tolist()
    assert scl.profile_impartial_culture(4.0, 3, sm, "s").dims() == (4, 3)
    assert len(scl.draw_voters(3.0, scl.make_voter_sampler("gaussian"), sm, "s")) == 6
    # The error for a voter index stays an IndexError.
    with pytest.raises(IndexError):
        prof.get_ranking(9)
    # Before F17 a negative count gave "negative array length".
    assert _message(
        lambda: scl.draw_voters(-3, scl.make_voter_sampler("gaussian"), sm, "s")
    ) == _whole("draw_voters", "n", "-3", 1, 1073741823)


@pytest.mark.parametrize(
    "name", ["is_pareto_efficient", "is_condorcet_consistent", "is_majority_consistent"]
)
def test_the_index_of_an_alternative_must_be_a_whole_number(name):
    f = getattr(scl, name)
    prof = scl.profile_build_spatial(A, V)
    for bad, shown in [(1.5, "1.5"), (None, "None"), ("1", "'1'"), (True, "True")]:
        assert _message(lambda: f(prof, bad)) == (
            f"{name}: alt_index is {shown}, but the profile has 3 alternatives. "
            "Enter a whole number from 0 to 2."
        )
    assert f(prof, 1.0) == f(prof, 1)


# ---------------------------------------------------------------------------
# Option names
# ---------------------------------------------------------------------------


def test_a_missing_or_wrong_option_name_is_named():
    dist = "Choose one of: euclidean, manhattan, chebyshev, minkowski."
    loss = "Choose one of: linear, quadratic, gaussian."
    # Before F17: "'NoneType' object has no attribute 'lower'".
    assert _message(lambda: scl.make_dist_config(None)) == (
        f"make_dist_config: unknown distance_type None. {dist}"
    )
    assert _message(lambda: scl.make_dist_config(2)) == (
        f"make_dist_config: unknown distance_type 2. {dist}"
    )
    assert _message(lambda: scl.make_dist_config("city")) == (
        f"make_dist_config: unknown distance_type 'city'. {dist}"
    )
    assert _message(lambda: scl.make_loss_config(None)) == (
        f"make_loss_config: unknown loss_type None. {loss}"
    )
    assert _message(
        lambda: scl.calculate_distance([0, 0], [1, 1], scl.DistanceConfig(distance_type=2))
    ) == f"DistanceConfig: unknown distance_type 2. {dist}"
    assert _message(
        lambda: scl.distance_to_utility(1.0, scl.LossConfig(loss_type=None))
    ) == f"LossConfig: unknown loss_type None. {loss}"
    assert _message(lambda: scl.make_voter_sampler(1)) == (
        "make_voter_sampler: unknown kind 1. Choose one of: gaussian, uniform."
    )
    assert scl.make_dist_config("chebyshev").distance_type == "chebyshev"
    assert scl.make_voter_sampler("uniform").kind == 0
    assert scl.make_voter_sampler("gaussian").kind == 1


def test_tie_break_must_be_one_of_its_two_names():
    prof = scl.profile_build_spatial(A, V)

    def tb(shown):
        return f'tie_break is {shown}, but it must be "smallest_index" or "random".'

    assert _message(lambda: scl.plurality_one_winner(prof, tie_break=5)) == tb("5")
    assert _message(lambda: scl.borda_ranking(prof, tie_break=None)) == tb("None")
    assert _message(lambda: scl.borda_one_winner(prof, tie_break="x")) == tb('"x"')
    assert _message(lambda: scl.rank_by_scores([1, 2], tie_break=None)) == tb("None")


def test_make_voter_sampler_names_a_missing_number():
    assert _message(lambda: scl.make_voter_sampler("gaussian", stddev=None)) == (
        "make_voter_sampler: stddev must be a single number, but got None. "
        "Supply one number, for example stddev = 1."
    )
    assert _message(lambda: scl.make_voter_sampler("uniform", lo="a")) == (
        "make_voter_sampler: lo must be a single number, but got 'a'. "
        "Supply one number, for example lo = 1."
    )


# ---------------------------------------------------------------------------
# Wrong objects
# ---------------------------------------------------------------------------


def test_a_wrong_object_is_named_with_the_argument_it_was_passed_as():
    prof = scl.profile_build_spatial(A, V)

    def prof_msg(got):
        return (
            f"profile must be a Profile object, but got {got}. Create one with "
            "profile_build_spatial() or another profile_ function."
        )

    # Before F17: "'list' object has no attribute 'dims'".
    for call, got in [
        (lambda: scl.is_pareto_efficient([1, 2, 3], 0), "a list of length 3"),
        (lambda: scl.is_condorcet_consistent([1, 2, 3], 0), "a list of length 3"),
        (lambda: scl.is_majority_consistent(None, 0), "None"),
        (lambda: scl.approval_scores_topk([1, 2, 3], 1), "a list of length 3"),
        (lambda: scl.borda_scores("x"), "'x'"),
        (lambda: scl.plurality_one_winner(None), "None"),
        (lambda: scl.pareto_set(3), "3"),
    ]:
        with pytest.raises(TypeError) as info:
            call()
        assert str(info.value) == prof_msg(got)

    sm_msg = (
        "stream_manager must be a StreamManager object, but got None. Create "
        "one with StreamManager(master_seed)."
    )
    sampler = scl.make_voter_sampler("gaussian")
    for call in [
        lambda: scl.profile_impartial_culture(3, 3, None, "s"),
        lambda: scl.profile_uniform_spatial(3, 3, None, "s"),
        lambda: scl.profile_gaussian_spatial(3, 3, None, "s"),
        lambda: scl.draw_voters(3, sampler, None, "s"),
    ]:
        with pytest.raises(TypeError) as info:
            call()
        assert str(info.value) == sm_msg

    ws = scl.winset_2d([0, 0], V)
    for op in ("union", "intersection", "difference", "symmetric_difference"):
        with pytest.raises(TypeError) as info:
            getattr(ws, op)(prof)
        assert str(info.value) == (
            "other must be a Winset object, but got an object of type "
            "'Profile'. Create one with winset_2d()."
        )
