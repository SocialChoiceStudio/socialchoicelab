"""Geometry functions: Copeland, Condorcet, core, uncovered set.

All indices are 0-based.  Array inputs accept any array-like.
"""

from __future__ import annotations

import numpy as np

from socialchoicelab._error import _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab._checks import INT_MAX, check_whole, resolve_k
from socialchoicelab._types import DistanceConfig, _c_points, _to_cffi_dist

__all__ = [
    "copeland_scores_2d",
    "copeland_winner_2d",
    "has_condorcet_winner_2d",
    "condorcet_winner_2d",
    "core_2d",
    "uncovered_set_2d",
    "uncovered_set_boundary_2d",
    "marginal_median_2d",
    "centroid_2d",
    "geometric_mean_2d",
]

_ERR = 512


def _dist2(dist_config):
    if dist_config is None:
        dist_config = DistanceConfig()
    return _to_cffi_dist(dist_config, n_dims=2)


# ---------------------------------------------------------------------------
# Copeland
# ---------------------------------------------------------------------------


def copeland_scores_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> np.ndarray:
    """Compute Copeland scores for each alternative.

    The Copeland score of an alternative is the number of alternatives it
    beats minus the number that beat it (Zwicker 2016, equation 2.2).

    With ``k="simple"``, an alternative beats another when more voters
    prefer it than prefer the other. A voter at the same distance from both
    counts for neither side (Brams and Fishburn 2002).

    With a whole number ``k``, an alternative beats another when at least
    ``k`` voters prefer it. This is an extension of this package with no
    published source. When ``k`` is at or below half the number of voters,
    both alternatives of a pair can reach ``k`` voters; the pair then counts
    as a win and a loss for each and changes neither score.

    ``k="simple"`` and the simple-majority number typed as ``k`` (for
    example ``k=5`` with 8 voters) give different scores when 4 voters
    prefer one alternative, 3 prefer the other and 1 is at the same distance
    from both: ``"simple"`` counts a win, ``k=5`` counts a tie.

    The ranking from :func:`~socialchoicelab.pairwise_ranking_from_matrix`
    applied to :func:`~socialchoicelab.pairwise_matrix_2d` is the order of
    these scores for ``k="simple"``.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, …]`` alternative positions.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default; more voters prefer the one
        alternative than the other) or a whole number of at least 1 (at
        least ``k`` voters prefer it). See above.

    Returns
    -------
    numpy.ndarray of shape ``(n_alts,)`` and dtype ``int32``.

    References
    ----------
    Zwicker, W. S. (2016). Introduction to the theory of voting. In
    *Handbook of Computational Social Choice*, chapter 2. Cambridge
    University Press.

    Brams, S. J. and Fishburn, P. C. (2002). Voting procedures. In
    *Handbook of Social Choice and Welfare*, volume 1, chapter 4. Elsevier.
    """
    k = resolve_k(k, "copeland_scores_2d")
    cfg, ka = _dist2(dist_config)
    alt_buf, alt_arr, n_alts = _c_points(alts, "copeland_scores_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, "copeland_scores_2d", "voter_ideals")
    scores = np.zeros(n_alts, dtype=np.int32)
    s_buf = _ffi.cast("int *", _ffi.from_buffer(scores))
    err = new_err_buf()
    _check(
        _lib.scs_copeland_scores_2d(alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), s_buf, n_alts, err, _ERR),
        err,
    )
    return scores


def copeland_winner_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> int:
    """Find the 0-based index of the Copeland winner.

    The Copeland winner is the alternative with the highest Copeland score;
    see :func:`~socialchoicelab.copeland_scores_2d` for the definition of
    the score and of ``k``. Ties are broken by smallest alternative index.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, …]`` alternative positions.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    int
        0-based index of the winning alternative.
    """
    k = resolve_k(k, "copeland_winner_2d")
    cfg, ka = _dist2(dist_config)
    alt_buf, alt_arr, n_alts = _c_points(alts, "copeland_winner_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, "copeland_winner_2d", "voter_ideals")
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_copeland_winner_2d(alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), out, err, _ERR),
        err,
    )
    return int(out[0])


# ---------------------------------------------------------------------------
# Condorcet and core
# ---------------------------------------------------------------------------


def has_condorcet_winner_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> bool:
    """Check whether a Condorcet winner exists in a finite alternative set.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, …]`` alternative positions.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    bool
    """
    k = resolve_k(k, "has_condorcet_winner_2d")
    cfg, ka = _dist2(dist_config)
    alt_buf, alt_arr, n_alts = _c_points(alts, "has_condorcet_winner_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(
        voter_ideals, "has_condorcet_winner_2d", "voter_ideals"
    )
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_has_condorcet_winner_2d(alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), out, err, _ERR),
        err,
    )
    return bool(out[0])


def condorcet_winner_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> int | None:
    """Find the 0-based index of the Condorcet winner, or ``None`` if none exists.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, …]`` alternative positions.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    int or None
    """
    k = resolve_k(k, "condorcet_winner_2d")
    cfg, ka = _dist2(dist_config)
    alt_buf, alt_arr, n_alts = _c_points(alts, "condorcet_winner_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(
        voter_ideals, "condorcet_winner_2d", "voter_ideals"
    )
    out_found = _ffi.new("int *")
    out_idx = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_condorcet_winner_2d(
            alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), out_found, out_idx, err, _ERR
        ),
        err,
    )
    if not out_found[0]:
        return None
    return int(out_idx[0])


def core_2d(
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> dict | None:
    """Compute the core in continuous 2D space.

    The core is non-empty only when a Condorcet point exists.

    Parameters
    ----------
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    dict or None
        ``{"x": float, "y": float}`` when a core point exists, else ``None``.
    """
    k = resolve_k(k, "core_2d")
    cfg, ka = _dist2(dist_config)
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, "core_2d", "voter_ideals")
    out_found = _ffi.new("int *")
    out_x = _ffi.new("double *")
    out_y = _ffi.new("double *")
    err = new_err_buf()
    _check(
        _lib.scs_core_2d(vtr_buf, n_voters, cfg, int(k), out_found, out_x, out_y, err, _ERR),
        err,
    )
    if not out_found[0]:
        return None
    return {"x": float(out_x[0]), "y": float(out_y[0])}


# ---------------------------------------------------------------------------
# Uncovered set
# ---------------------------------------------------------------------------


def uncovered_set_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> np.ndarray:
    """Compute the uncovered set over a finite alternative set.

    An alternative is uncovered if no other alternative beats it both
    directly and transitively (Miller 1980 covering relation).

    Two alternatives at the same point are both uncovered or both covered,
    and each is reported under its own index.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, …]`` alternative positions.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    numpy.ndarray of shape ``(n_uncovered,)`` and dtype ``int32``.
        0-based indices of uncovered alternatives, in increasing order.
    """
    k = resolve_k(k, "uncovered_set_2d")
    cfg, ka = _dist2(dist_config)
    alt_buf, alt_arr, n_alts = _c_points(alts, "uncovered_set_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, "uncovered_set_2d", "voter_ideals")

    # Size query
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_uncovered_set_2d(alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), _ffi.NULL, 0, out_n, err, _ERR),
        err,
    )
    n = int(out_n[0])

    # Fill
    idx = np.zeros(n, dtype=np.int32)
    idx_buf = _ffi.cast("int *", _ffi.from_buffer(idx))
    err = new_err_buf()
    _check(
        _lib.scs_uncovered_set_2d(alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k), idx_buf, n, out_n, err, _ERR),
        err,
    )
    return idx


def uncovered_set_boundary_2d(
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    grid_resolution: int = 15,
    k: int | str = "simple",
) -> np.ndarray:
    """Export the approximate boundary of the continuous uncovered set.

    Parameters
    ----------
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    grid_resolution:
        Grid resolution for the approximation (higher = finer).
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    numpy.ndarray of shape ``(n_pts, 2)``.
    """
    k = resolve_k(k, "uncovered_set_boundary_2d")
    grid_resolution = check_whole(
        grid_resolution, "uncovered_set_boundary_2d", "grid_resolution", -INT_MAX, INT_MAX
    )
    cfg, ka = _dist2(dist_config)
    vtr_buf, vtr_arr, n_voters = _c_points(
        voter_ideals, "uncovered_set_boundary_2d", "voter_ideals"
    )

    out_xy_ptr = _ffi.new("double **")
    out_n_pairs = _ffi.new("int *")
    err = new_err_buf()
    rc = _lib.scs_uncovered_set_boundary_2d_heap(
        vtr_buf, n_voters, cfg, int(grid_resolution), int(k),
        out_xy_ptr, out_n_pairs, err, _ERR,
    )
    if rc != 0:
        p = out_xy_ptr[0]
        if p != _ffi.NULL:
            _lib.scs_heap_free(p)
        _check(rc, err)
    n_pts = int(out_n_pairs[0])
    if n_pts == 0:
        p = out_xy_ptr[0]
        if p != _ffi.NULL:
            _lib.scs_heap_free(p)
        return np.empty((0, 2), dtype=np.float64)
    c_ptr = out_xy_ptr[0]
    try:
        flat = np.frombuffer(_ffi.buffer(c_ptr, n_pts * 2 * 8), dtype=np.float64).copy()
    finally:
        _lib.scs_heap_free(c_ptr)
    return flat.reshape(n_pts, 2)


# ---------------------------------------------------------------------------
# Centrality measures
# ---------------------------------------------------------------------------


def _centrality_call(fn_name, voter_ideals):
    """Call a scalar-output centrality C function; return (x, y) tuple."""
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, fn_name[4:], "voter_ideals")
    out_x = _ffi.new("double *")
    out_y = _ffi.new("double *")
    err = new_err_buf()
    _check(getattr(_lib, fn_name)(vtr_buf, n_voters, out_x, out_y, err, _ERR), err)
    return (float(out_x[0]), float(out_y[0]))


def marginal_median_2d(voter_ideals) -> tuple:
    """Coordinate-wise median of voter ideal points (marginal median).

    Each output coordinate is the median of the corresponding input coordinates
    computed independently — the issue-by-issue median voter (Black 1948).
    For an even number of voters the median is the average of the two middle
    values.  Not generally a majority-rule equilibrium in 2D.

    Parameters
    ----------
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.

    Returns
    -------
    tuple ``(x, y)`` of floats.
    """
    return _centrality_call("scs_marginal_median_2d", voter_ideals)


def centroid_2d(voter_ideals) -> tuple:
    """Coordinate-wise arithmetic mean (centroid) of voter ideal points.

    Each output coordinate is the arithmetic mean of the corresponding input
    coordinates (centre of mass / mean voter position).  Not generally a
    majority-rule equilibrium in 2D.

    Parameters
    ----------
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.

    Returns
    -------
    tuple ``(x, y)`` of floats.
    """
    return _centrality_call("scs_centroid_2d", voter_ideals)


def geometric_mean_2d(voter_ideals) -> tuple:
    """Coordinate-wise geometric mean of voter ideal points.

    Each output coordinate is ``exp(mean(log(xᵢ)))``.  Requires all
    coordinates to be strictly positive; raises ``ValueError`` for zero or
    negative values (e.g. NOMINATE-scale [-1, 1] data) — use
    :func:`centroid_2d` or :func:`marginal_median_2d` instead.

    Parameters
    ----------
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.  All values must be > 0.
        An array of shape ``(n, 2)``, one row per point, means the same.

    Returns
    -------
    tuple ``(x, y)`` of floats.
    """
    return _centrality_call("scs_geometric_mean_2d", voter_ideals)
