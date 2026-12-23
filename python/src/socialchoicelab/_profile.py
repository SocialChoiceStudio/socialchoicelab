"""Profile: ordinal preference profile.

Wraps the ``SCS_Profile`` C handle. Create profiles via the factory functions
(:func:`profile_build_spatial`, :func:`profile_from_utility_matrix`, etc.)
rather than instantiating ``Profile`` directly.

All indices are 0-based throughout (no index translation; the C API is
0-indexed and the Python binding follows the same convention).
"""

from __future__ import annotations

import math

import numpy as np

from socialchoicelab._checks import (
    INT_MAX,
    _numeric_array,
    _show_value,
    check_choice,
    check_stream_manager,
    check_stream_name,
    check_whole,
    describe_value,
)
from socialchoicelab._error import SCSError, _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab._types import DistanceConfig, _c_points, _number, _to_cffi_dist

__all__ = [
    "Profile",
    "profile_build_spatial",
    "profile_from_utility_matrix",
    "profile_impartial_culture",
    "profile_uniform_spatial",
    "profile_gaussian_spatial",
    "VoterSamplerConfig",
    "make_voter_sampler",
    "draw_voters",
]

_ERR_BUF_SIZE = 512


class Profile:
    """Wraps an ``SCS_Profile`` C handle.

    Do not construct directly — use one of the factory functions.

    Implements context-manager protocol for deterministic cleanup.
    ``__del__`` provides a GC safety net.
    """

    def __init__(self, ptr) -> None:
        if ptr == _ffi.NULL:
            raise SCSError("Received a null SCS_Profile pointer.")
        self._ptr = ptr
        self._destroyed = False

    def __del__(self) -> None:
        self._destroy()

    def __enter__(self) -> "Profile":
        return self

    def __exit__(self, *_) -> None:
        self._destroy()

    def _destroy(self) -> None:
        if not self._destroyed and self._ptr != _ffi.NULL:
            _lib.scs_profile_destroy(self._ptr)
            self._ptr = _ffi.NULL
            self._destroyed = True

    # ------------------------------------------------------------------
    # Inspection
    # ------------------------------------------------------------------

    def dims(self) -> tuple[int, int]:
        """Return ``(n_voters, n_alts)``.

        Returns
        -------
        tuple[int, int]
        """
        n_voters = _ffi.new("int *")
        n_alts = _ffi.new("int *")
        err = new_err_buf()
        _check(_lib.scs_profile_dims(self._ptr, n_voters, n_alts, err, _ERR_BUF_SIZE), err)
        return int(n_voters[0]), int(n_alts[0])

    def get_ranking(self, voter: int) -> np.ndarray:
        """Return one voter's ranking as a 0-based integer array.

        Parameters
        ----------
        voter:
            0-based voter index.

        Returns
        -------
        numpy.ndarray of shape ``(n_alts,)`` and dtype ``int32``.
            ``result[r]`` is the 0-based alternative index at rank ``r``
            (rank 0 = most preferred).
        """
        n_voters, n_alts = self.dims()
        try:
            voter = check_whole(voter, "get_ranking", "voter", 0, n_voters - 1)
        except ValueError as exc:
            raise IndexError(str(exc)) from None
        buf = _ffi.new("int[]", n_alts)
        err = new_err_buf()
        _check(
            _lib.scs_profile_get_ranking(self._ptr, int(voter), buf, n_alts, err, _ERR_BUF_SIZE),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_alts * 4), dtype=np.int32).copy()

    def export(self) -> np.ndarray:
        """Export all rankings as a 2D array of shape ``(n_voters, n_alts)``.

        Returns
        -------
        numpy.ndarray of shape ``(n_voters, n_alts)`` and dtype ``int32``.
            ``result[v, r]`` is the 0-based alternative index that voter ``v``
            ranks at position ``r`` (0 = most preferred).
        """
        n_voters, n_alts = self.dims()
        buf = _ffi.new("int[]", n_voters * n_alts)
        err = new_err_buf()
        _check(
            _lib.scs_profile_export_rankings(self._ptr, buf, n_voters * n_alts, err, _ERR_BUF_SIZE),
            err,
        )
        return np.frombuffer(_ffi.buffer(buf, n_voters * n_alts * 4), dtype=np.int32).reshape(
            n_voters, n_alts
        ).copy()

    def copy(self) -> "Profile":
        """Return a copy of this profile that shares nothing with the original.

        (R: ``Profile$copy()``.)

        Returns
        -------
        Profile
        """
        err = new_err_buf()
        ptr = _lib.scs_profile_clone(self._ptr, err, _ERR_BUF_SIZE)
        if ptr == _ffi.NULL:
            from socialchoicelab._error import _ffi_string
            raise SCSError(f"scs_profile_clone failed: {_ffi_string(err)}")
        return Profile(ptr)

    # ------------------------------------------------------------------
    # Internal accessor
    # ------------------------------------------------------------------

    def _handle(self):
        return self._ptr


# ---------------------------------------------------------------------------
# Factory functions
# ---------------------------------------------------------------------------


def profile_build_spatial(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
) -> Profile:
    """Build an ordinal preference profile from a 2D spatial model.

    Each voter ranks alternatives by distance (closest = most preferred).
    Distance ties are broken by smallest alternative index.

    Parameters
    ----------
    alts:
        Flat ``[x0, y0, x1, y1, …]`` array of alternative positions,
        length ``2 * n_alts``.
        An array of shape ``(n, 2)``, one row per point, means the same.
    voter_ideals:
        Flat ``[x0, y0, …]`` array of voter ideal points,
        length ``2 * n_voters``.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.

    Returns
    -------
    Profile
    """
    if dist_config is None:
        dist_config = DistanceConfig()
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    alt_buf, alt_arr, n_alts = _c_points(alts, "profile_build_spatial", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(
        voter_ideals, "profile_build_spatial", "voter_ideals"
    )
    err = new_err_buf()
    ptr = _lib.scs_profile_build_spatial(
        alt_buf, n_alts, vtr_buf, n_voters, cfg, err, _ERR_BUF_SIZE
    )
    if ptr == _ffi.NULL:
        from socialchoicelab._error import _ffi_string
        raise SCSError(f"scs_profile_build_spatial failed: {_ffi_string(err)}")
    return Profile(ptr)


def profile_from_utility_matrix(utilities, n_voters: int, n_alts: int) -> Profile:
    """Build a profile from a utility matrix.

    Parameters
    ----------
    utilities:
        Row-major array of shape ``(n_voters, n_alts)``. Higher utility
        means the alternative is preferred. Ties are broken by smallest
        alternative index.
    n_voters:
        Number of voters.
    n_alts:
        Number of alternatives.

    Returns
    -------
    Profile
    """
    n_voters = check_whole(n_voters, "profile_from_utility_matrix", "n_voters", 1, INT_MAX)
    n_alts = check_whole(n_alts, "profile_from_utility_matrix", "n_alts", 1, INT_MAX)
    fn = "profile_from_utility_matrix"
    u = _numeric_array(utilities)
    if u is None:
        raise ValueError(
            f"{fn}: utilities must be a numeric vector, but got "
            f"{describe_value(utilities)}. Supply numbers for utilities."
        )
    if u.ndim >= 2 and u.shape != (n_voters, n_alts):
        shape = " by ".join(str(d) for d in u.shape)
        raise ValueError(
            f"{fn}: utilities is a {shape} matrix but n_voters = {n_voters} "
            f"and n_alts = {n_alts}. Supply a matrix with one row per voter "
            "and one column per alternative (use .T if yours is the other "
            "way round), or correct n_voters and n_alts."
        )
    u = np.ascontiguousarray(u).ravel()
    if len(u) != n_voters * n_alts:
        # Same message text as the R binding.
        raise ValueError(
            f"profile_from_utility_matrix: utilities has length {len(u)} but "
            f"n_voters * n_alts = {n_voters} * {n_alts} = {n_voters * n_alts}. "
            "Supply one utility for each voter and alternative."
        )
    u_buf = _ffi.cast("double *", _ffi.from_buffer(u))
    err = new_err_buf()
    ptr = _lib.scs_profile_from_utility_matrix(u_buf, int(n_voters), int(n_alts), err, _ERR_BUF_SIZE)
    if ptr == _ffi.NULL:
        from socialchoicelab._error import _ffi_string
        raise SCSError(f"scs_profile_from_utility_matrix failed: {_ffi_string(err)}")
    return Profile(ptr)


def profile_impartial_culture(
    n_voters: int,
    n_alts: int,
    stream_manager,
    stream_name: str,
) -> Profile:
    """Generate a profile under the impartial culture model.

    Each voter's ranking is drawn independently and uniformly from all
    ``n_alts!`` orderings (Fisher-Yates shuffle).

    Parameters
    ----------
    n_voters:
        Number of voters.
    n_alts:
        Number of alternatives.
    stream_manager:
        A :class:`~socialchoicelab.StreamManager` instance.
    stream_name:
        Named stream to use for randomness.

    Returns
    -------
    Profile
    """
    check_stream_manager(stream_manager)
    n_voters = check_whole(n_voters, "profile_impartial_culture", "n_voters", 1, INT_MAX)
    n_alts = check_whole(n_alts, "profile_impartial_culture", "n_alts", 1, INT_MAX)
    err = new_err_buf()
    ptr = _lib.scs_profile_impartial_culture(
        int(n_voters), int(n_alts),
        stream_manager._handle(), check_stream_name(stream_name),
        err, _ERR_BUF_SIZE,
    )
    if ptr == _ffi.NULL:
        from socialchoicelab._error import _ffi_string
        raise SCSError(f"scs_profile_impartial_culture failed: {_ffi_string(err)}")
    return Profile(ptr)


def profile_uniform_spatial(
    n_voters: int,
    n_alts: int,
    stream_manager,
    stream_name: str,
    lo: float = -1.0,
    hi: float = 1.0,
    dist_config: DistanceConfig | None = None,
) -> Profile:
    """Generate a spatial profile with voters drawn from a uniform 2D distribution.

    Both voter ideal points and alternative positions are drawn from the
    uniform distribution on ``[lo, hi]²``. Only 2D is supported.

    Parameters
    ----------
    n_voters:
        Number of voters.
    n_alts:
        Number of alternatives.
    stream_manager:
        A :class:`~socialchoicelab.StreamManager` instance.
    stream_name:
        Named stream to use for randomness.
    lo:
        Lower bound of the uniform distribution.
    hi:
        Upper bound (must satisfy lo < hi).
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.

    Returns
    -------
    Profile
    """
    check_stream_manager(stream_manager)
    n_voters = check_whole(n_voters, "profile_uniform_spatial", "n_voters", 1, INT_MAX)
    n_alts = check_whole(n_alts, "profile_uniform_spatial", "n_alts", 1, INT_MAX)
    if dist_config is None:
        dist_config = DistanceConfig()
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    err = new_err_buf()
    ptr = _lib.scs_profile_uniform_spatial(
        int(n_voters), int(n_alts), 2, float(lo), float(hi),
        cfg, stream_manager._handle(), check_stream_name(stream_name),
        err, _ERR_BUF_SIZE,
    )
    if ptr == _ffi.NULL:
        from socialchoicelab._error import _ffi_string
        raise SCSError(f"scs_profile_uniform_spatial failed: {_ffi_string(err)}")
    return Profile(ptr)


def profile_gaussian_spatial(
    n_voters: int,
    n_alts: int,
    stream_manager,
    stream_name: str,
    mean: float = 0.0,
    stddev: float = 1.0,
    dist_config: DistanceConfig | None = None,
) -> Profile:
    """Generate a spatial profile with voters drawn from a Gaussian 2D distribution.

    Both voter ideal points and alternative positions are drawn from
    N(mean, stddev²) per dimension. Only 2D is supported.

    Parameters
    ----------
    n_voters:
        Number of voters.
    n_alts:
        Number of alternatives.
    stream_manager:
        A :class:`~socialchoicelab.StreamManager` instance.
    stream_name:
        Named stream to use for randomness.
    mean:
        Normal distribution mean (per dimension).
    stddev:
        Normal distribution standard deviation (per dimension; must be > 0).
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.

    Returns
    -------
    Profile
    """
    check_stream_manager(stream_manager)
    n_voters = check_whole(n_voters, "profile_gaussian_spatial", "n_voters", 1, INT_MAX)
    n_alts = check_whole(n_alts, "profile_gaussian_spatial", "n_alts", 1, INT_MAX)
    if dist_config is None:
        dist_config = DistanceConfig()
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    err = new_err_buf()
    ptr = _lib.scs_profile_gaussian_spatial(
        int(n_voters), int(n_alts), 2, float(mean), float(stddev),
        cfg, stream_manager._handle(), check_stream_name(stream_name),
        err, _ERR_BUF_SIZE,
    )
    if ptr == _ffi.NULL:
        from socialchoicelab._error import _ffi_string
        raise SCSError(f"scs_profile_gaussian_spatial failed: {_ffi_string(err)}")
    return Profile(ptr)


# ---------------------------------------------------------------------------
# Voter sampling
# ---------------------------------------------------------------------------

from dataclasses import dataclass  # noqa: E402 (after Profile definitions)


@dataclass
class VoterSamplerConfig:
    """Configuration for standalone voter ideal-point generation.

    Create instances via :func:`make_voter_sampler` rather than directly.

    Attributes
    ----------
    kind : int
        0 = uniform, 1 = gaussian.
    param1 : float
        lo (uniform) or mean (gaussian).
    param2 : float
        hi (uniform) or stddev (gaussian).
    """
    kind: int
    param1: float
    param2: float


def make_voter_sampler(
    kind: str = "gaussian",
    mean: float = 0.0,
    stddev: float = 1.0,
    lo: float = -1.0,
    hi: float = 1.0,
) -> VoterSamplerConfig:
    """Create a voter sampler configuration.

    Parameters
    ----------
    kind:
        Distribution to draw from: ``"gaussian"`` or ``"uniform"``.
    mean:
        Mean for the Gaussian distribution (ignored for ``"uniform"``).
    stddev:
        Standard deviation for the Gaussian distribution (must be > 0).
    lo:
        Lower bound for the Uniform distribution (ignored for ``"gaussian"``).
    hi:
        Upper bound for the Uniform distribution (must be > lo).

    Returns
    -------
    VoterSamplerConfig
        Configuration object for use with :func:`draw_voters`.
    """
    fn = "make_voter_sampler"
    kind = check_choice(kind, fn, "kind", ["gaussian", "uniform"])
    # The values are checked here, when the sampler is made, with the
    # sentences R gives (review finding S06b-015).
    if kind == "gaussian":
        mean = _number(mean, "mean", fn)
        stddev = _number(stddev, "stddev", fn)
        if not math.isfinite(mean):
            raise ValueError(
                f"make_voter_sampler: mean must be a finite number, but got "
                f"{_show_value(mean)}. Supply a finite number, for example mean = 0."
            )
        if not math.isfinite(stddev) or stddev <= 0:
            raise ValueError(
                "make_voter_sampler: stddev must be a finite number greater "
                f"than 0, but got {_show_value(stddev)}. Supply for example "
                "stddev = 1."
            )
        return VoterSamplerConfig(kind=1, param1=mean, param2=stddev)
    lo = _number(lo, "lo", fn)
    hi = _number(hi, "hi", fn)
    if not math.isfinite(lo) or not math.isfinite(hi):
        raise ValueError(
            "make_voter_sampler: lo and hi must be finite numbers, but got "
            f"lo = {_show_value(lo)} and hi = {_show_value(hi)}. Supply "
            "finite bounds, for example lo = -1 and hi = 1."
        )
    if lo >= hi:
        raise ValueError(
            "make_voter_sampler: lo must be less than hi, but got "
            f"lo = {_show_value(lo)} and hi = {_show_value(hi)}. Supply bounds "
            "with lo < hi, for example lo = -1 and hi = 1."
        )
    return VoterSamplerConfig(kind=0, param1=lo, param2=hi)


def draw_voters(
    n: int,
    sampler: VoterSamplerConfig,
    stream_manager,
    stream_name: str,
    n_dims: int = 2,
) -> np.ndarray:
    """Draw voter ideal points from a spatial distribution.

    Parameters
    ----------
    n:
        Number of voters to draw (>= 1).
    sampler:
        A :class:`VoterSamplerConfig` from :func:`make_voter_sampler`.
    stream_manager:
        A :class:`~socialchoicelab.StreamManager` instance.
    stream_name:
        Named stream to use for randomness.
    n_dims:
        Number of spatial dimensions (currently only 2 is supported).

    Returns
    -------
    np.ndarray
        1-D float64 array of length ``n * n_dims`` in row-major interleaved
        order ``[x0, y0, x1, y1, ...]``, ready to pass as ``voter_ideals``
        to :func:`~socialchoicelab.competition_run` or
        :func:`profile_build_spatial`.
    """
    check_stream_manager(stream_manager)
    n = check_whole(n, "draw_voters", "n", 1, 1073741823)
    n_dims = check_whole(n_dims, "draw_voters", "n_dims", 1, INT_MAX)
    if not isinstance(sampler, VoterSamplerConfig):
        raise TypeError(
            "draw_voters: sampler must be a VoterSamplerConfig from "
            "make_voter_sampler()."
        )
    out_len = int(n) * int(n_dims)
    out = _ffi.new("double[]", out_len)
    cfg = _ffi.new("SCS_VoterSamplerConfig *")
    cfg.kind   = sampler.kind
    cfg.param1 = sampler.param1
    cfg.param2 = sampler.param2
    err = new_err_buf()
    from socialchoicelab._error import _check
    _check(
        _lib.scs_draw_voters(
            int(n), int(n_dims), cfg,
            stream_manager._handle(), check_stream_name(stream_name),
            out, out_len, err, _ERR_BUF_SIZE,
        ),
        err,
    )
    return np.array([out[i] for i in range(out_len)], dtype=np.float64)
