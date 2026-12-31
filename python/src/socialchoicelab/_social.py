"""Social rankings and consistency predicates.

All indices are 0-based.
"""

from __future__ import annotations

import numpy as np

from socialchoicelab._checks import (
    _show_value,
    _whole_in,
    check_profile,
    describe_value,
)
from socialchoicelab._error import _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab._voting_rules import _resolve_tb

__all__ = [
    "rank_by_scores",
    "pairwise_ranking_from_matrix",
    "pareto_set",
    "is_pareto_efficient",
    "has_condorcet_winner_profile",
    "condorcet_winner_profile",
    "is_condorcet_consistent",
    "is_majority_consistent",
]

_ERR = 512


def _prof_ptr(profile):
    return check_profile(profile)._handle()


def _check_alt_index(profile, alt_index, fn: str) -> int:
    """Return ``alt_index`` as an int, or raise if the profile has no such alternative.

    The message text is the same in the R binding (``.check_alt_index``),
    apart from the argument name and the numbering (review finding S02c-004).
    """
    n_alts = check_profile(profile).dims()[1]
    idx = _whole_in(alt_index, 0, n_alts - 1)
    if idx is None:
        raise ValueError(
            f"{fn}: alt_index is {_show_value(alt_index)}, but the profile has "
            f"{n_alts} alternatives. Enter a whole number from 0 to {n_alts - 1}."
        )
    return idx


# ---------------------------------------------------------------------------
# Rankings
# ---------------------------------------------------------------------------


def rank_by_scores(
    scores,
    tie_break: str = "smallest_index",
    stream_manager=None,
    stream_name: str | None = None,
) -> np.ndarray:
    """Sort alternatives by descending score with tie-breaking.

    Parameters
    ----------
    scores:
        Float array of length n_alts.
    tie_break:
        ``"smallest_index"`` (default) or ``"random"``.
    stream_manager, stream_name:
        Required when ``tie_break='random'``.

    Returns
    -------
    numpy.ndarray of shape ``(n_alts,)`` and dtype ``int32``.
        0-based alternative indices, best first.
    """
    s = np.asarray(scores, dtype=np.float64).ravel()
    n_alts = len(s)
    s_buf = _ffi.cast("double *", _ffi.from_buffer(s))
    tb, mgr, sn = _resolve_tb(tie_break, stream_manager, stream_name)
    ranking = np.zeros(n_alts, dtype=np.int32)
    r_buf = _ffi.cast("int *", _ffi.from_buffer(ranking))
    err = new_err_buf()
    _check(
        _lib.scs_rank_by_scores(s_buf, n_alts, tb, mgr, sn or _ffi.NULL, r_buf, n_alts, err, _ERR),
        err,
    )
    return ranking


def pairwise_ranking_from_matrix(
    pairwise_matrix,
    tie_break: str = "smallest_index",
    stream_manager=None,
    stream_name: str | None = None,
) -> np.ndarray:
    """Rank alternatives by Copeland score derived from a pairwise matrix.

    The Copeland score of an alternative is the number of wins in its row of
    the matrix minus the number of losses (Zwicker 2016, equation 2.2). A tie
    changes neither count. For the matrix from
    :func:`~socialchoicelab.pairwise_matrix_2d` the ranking is the order of
    the scores from :func:`~socialchoicelab.copeland_scores_2d` with
    ``k="simple"``.

    Parameters
    ----------
    pairwise_matrix:
        Array of shape ``(n_alts, n_alts)`` and dtype ``int32`` (e.g. from
        :func:`~socialchoicelab.pairwise_matrix_2d`).
    tie_break:
        ``"smallest_index"`` (default) or ``"random"``.
    stream_manager, stream_name:
        Required when ``tie_break='random'``.

    Returns
    -------
    numpy.ndarray of shape ``(n_alts,)`` and dtype ``int32``.
        0-based alternative indices, best (highest Copeland score) first.

    Raises
    ------
    ValueError
        If the matrix is not square, or holds a value other than -1, 0 or 1.

    References
    ----------
    Zwicker, W. S. (2016). Introduction to the theory of voting. In
    *Handbook of Computational Social Choice*, chapter 2. Cambridge
    University Press.
    """
    fn = "pairwise_ranking_from_matrix"
    # The values are checked before any conversion to 32-bit integers: the
    # conversion turns 0.9 into 0 and wraps 2**33 + 1 to 1 (review finding
    # S05d-009).
    try:
        mat = np.asarray(pairwise_matrix)
    except (TypeError, ValueError):
        mat = np.empty(0, dtype=object)
    numeric = mat.dtype.kind in "fiu"
    if not numeric or mat.ndim != 2 or mat.shape[0] != mat.shape[1] or mat.shape[0] < 1:
        got = f"an array of shape {mat.shape}" if numeric else describe_value(pairwise_matrix)
        raise ValueError(
            f"{fn}: pairwise_matrix must be a square numeric matrix with at "
            f"least one row, but got {got}. Supply the matrix that "
            "pairwise_matrix_2d() returns."
        )
    n_alts = mat.shape[0]
    # Same message text as the R binding.  Other values would be cast to the
    # C enum unchecked.
    if not np.isin(mat, (-1, 0, 1)).all():
        raise ValueError(
            "pairwise_ranking_from_matrix: every entry of the pairwise matrix "
            "must be -1 (loss), 0 (tie) or 1 (win), but other values were "
            "found. Supply the matrix that pairwise_matrix_2d() returns."
        )
    mat = np.ascontiguousarray(mat.astype(np.int32))
    m_buf = _ffi.cast("int *", _ffi.from_buffer(mat))
    tb, mgr, sn = _resolve_tb(tie_break, stream_manager, stream_name)
    ranking = np.zeros(n_alts, dtype=np.int32)
    r_buf = _ffi.cast("int *", _ffi.from_buffer(ranking))
    err = new_err_buf()
    _check(
        _lib.scs_pairwise_ranking_from_matrix(
            m_buf, n_alts, tb, mgr, sn or _ffi.NULL, r_buf, n_alts, err, _ERR
        ),
        err,
    )
    return ranking


# ---------------------------------------------------------------------------
# Pareto efficiency
# ---------------------------------------------------------------------------


def pareto_set(profile) -> np.ndarray:
    """Return the Pareto set: all alternatives not Pareto-dominated.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.

    Returns
    -------
    numpy.ndarray of shape ``(n_pareto,)`` and dtype ``int32``.
        0-based indices.
    """
    # Size query
    check_profile(profile)
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(_lib.scs_pareto_set(_prof_ptr(profile), _ffi.NULL, 0, out_n, err, _ERR), err)
    n = int(out_n[0])
    result = np.zeros(n, dtype=np.int32)
    r_buf = _ffi.cast("int *", _ffi.from_buffer(result))
    err = new_err_buf()
    _check(_lib.scs_pareto_set(_prof_ptr(profile), r_buf, n, out_n, err, _ERR), err)
    return result


def is_pareto_efficient(profile, alt_index: int) -> bool:
    """Check whether a single alternative is Pareto-efficient.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.
    alt_index:
        0-based index of the alternative to test.

    Returns
    -------
    bool

    Raises
    ------
    ValueError
        If ``alt_index`` is not the index of an alternative in the profile.
    """
    check_profile(profile)
    out = _ffi.new("int *")
    err = new_err_buf()
    idx = _check_alt_index(profile, alt_index, "is_pareto_efficient")
    _check(_lib.scs_is_pareto_efficient(_prof_ptr(profile), idx, out, err, _ERR), err)
    return bool(out[0])


# ---------------------------------------------------------------------------
# Condorcet and majority-selection predicates
# ---------------------------------------------------------------------------


def has_condorcet_winner_profile(profile) -> bool:
    """Check whether the profile's majority relation has a Condorcet winner.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.

    Returns
    -------
    bool
    """
    check_profile(profile)
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(_lib.scs_has_condorcet_winner_profile(_prof_ptr(profile), out, err, _ERR), err)
    return bool(out[0])


def condorcet_winner_profile(profile) -> int | None:
    """Return the Condorcet winner from the profile, or ``None`` if none exists.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.

    Returns
    -------
    int or None
        0-based index of the Condorcet winner, or ``None``.
    """
    check_profile(profile)
    out_found = _ffi.new("int *")
    out_winner = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_condorcet_winner_profile(_prof_ptr(profile), out_found, out_winner, err, _ERR),
        err,
    )
    if not out_found[0]:
        return None
    return int(out_winner[0])


def is_condorcet_consistent(profile, alt_index: int) -> bool:
    """Check whether an alternative is Condorcet-consistent.

    Returns ``True`` if no Condorcet winner exists (vacuously consistent)
    or if the alternative IS the Condorcet winner.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.
    alt_index:
        0-based index of the alternative to test.

    Returns
    -------
    bool

    Raises
    ------
    ValueError
        If ``alt_index`` is not the index of an alternative in the profile.
    """
    check_profile(profile)
    idx = _check_alt_index(profile, alt_index, "is_condorcet_consistent")
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_is_selected_by_condorcet_consistent_rules(
            _prof_ptr(profile), idx, out, err, _ERR
        ),
        err,
    )
    return bool(out[0])


def is_majority_consistent(profile, alt_index: int) -> bool:
    """Check whether an alternative is majority-consistent.

    The majority criterion says that an alternative ranked first by more
    than half of the voters must win (Felsenthal 2012, section 3.2.1.3). If
    some alternative is ranked first by more than half of the voters, the
    result is ``True`` only for that alternative. If no alternative is ranked
    first by more than half of the voters, the result is ``True`` for every
    alternative. The majority criterion is weaker than Condorcet consistency:
    every alternative for which :func:`is_condorcet_consistent` is ``True``
    also gives ``True`` here.

    Reference: Felsenthal, D. S. (2012). Review of paradoxes afflicting
    procedures for electing a single candidate. In D. S. Felsenthal and
    M. Machover (eds.), *Electoral Systems*. Springer.

    Parameters
    ----------
    profile:
        A :class:`~socialchoicelab.Profile` instance.
    alt_index:
        0-based index of the alternative to test.

    Returns
    -------
    bool

    Raises
    ------
    ValueError
        If ``alt_index`` is not the index of an alternative in the profile.
    """
    check_profile(profile)
    idx = _check_alt_index(profile, alt_index, "is_majority_consistent")
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_is_selected_by_majority_consistent_rules(
            _prof_ptr(profile), idx, out, err, _ERR
        ),
        err,
    )
    return bool(out[0])
