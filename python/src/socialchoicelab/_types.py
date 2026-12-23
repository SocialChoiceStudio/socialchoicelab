"""Distance and loss configuration types for the socialchoicelab Python binding.

These Python dataclasses are the user-facing equivalents of the C structs
``SCS_DistanceConfig`` and ``SCS_LossConfig`` defined in ``scs_api.h``.
They are converted to cffi structs immediately before each C API call.

Helper functions
----------------
``_to_cffi_dist``  — convert a ``DistanceConfig`` to a cffi struct + keepalive.
``_to_cffi_loss``  — convert a ``LossConfig``     to a cffi struct.
``_new_err_buf``   — allocate a 512-byte error buffer.
``_check``         — raise an ``SCSError`` subclass on non-zero return codes.
``_c_double_array`` — convert an array-like to a cffi ``double[]`` buffer.
``_c_int_array``    — convert an array-like to a cffi ``int[]`` buffer.
"""

from __future__ import annotations

from dataclasses import dataclass, field

import numpy as np

from socialchoicelab._checks import check_choice, check_points_2d, describe_value
from socialchoicelab._error import _check, new_err_buf  # noqa: F401  re-exported
from socialchoicelab._loader import _ffi, _lib

__all__ = [
    "DistanceConfig",
    "LossConfig",
    "make_dist_config",
    "make_loss_config",
]

# ---------------------------------------------------------------------------
# Error buffer size (must match _error.py)
# ---------------------------------------------------------------------------

_ERR_BUF_SIZE = 512

# ---------------------------------------------------------------------------
# DistanceConfig
# ---------------------------------------------------------------------------

_DIST_TYPE_MAP = {
    "euclidean": _ffi.cast("SCS_DistanceType", 0),
    "manhattan": _ffi.cast("SCS_DistanceType", 1),
    "chebyshev": _ffi.cast("SCS_DistanceType", 2),
    "minkowski": _ffi.cast("SCS_DistanceType", 3),
}

_DIST_TYPE_INT = {k: i for i, k in enumerate(["euclidean", "manhattan", "chebyshev", "minkowski"])}


@dataclass
class DistanceConfig:
    """Distance metric configuration.

    Parameters
    ----------
    distance_type:
        One of ``"euclidean"`` (L2), ``"manhattan"`` (L1),
        ``"chebyshev"`` (L∞), or ``"minkowski"`` (general Lp).
    salience_weights:
        Per-dimension salience weights.  If ``None``, uniform unit weights
        are used (the C API default behaviour).  Each weight must be finite
        and at least 0; a weight of 0 turns that dimension off in
        distance-only functions.  Functions that build a 2D shape
        (indifference curves, winsets, ``core_2d``, uncovered-set and Heart
        boundaries) need every weight to be greater than 0 and raise an error
        otherwise.
    order_p:
        Minkowski exponent (≥ 1).  Ignored for other distance types.
    """

    distance_type: str = "euclidean"
    salience_weights: list[float] | None = None
    order_p: float = 2.0


@dataclass
class LossConfig:
    """Loss / utility function configuration.

    Parameters
    ----------
    loss_type:
        One of ``"linear"``, ``"quadratic"``, ``"gaussian"``.
    sensitivity:
        Scale α for linear / quadratic loss.
    max_loss:
        Asymptote α for Gaussian loss.
    steepness:
        Rate β for Gaussian loss.
    """

    loss_type: str = "quadratic"
    sensitivity: float = 1.0
    max_loss: float = 1.0
    steepness: float = 1.0


_LOSS_TYPE_INT = {
    "linear": 0,
    "quadratic": 1,
    "gaussian": 2,
}

# ---------------------------------------------------------------------------
# Convenience constructors (mirrors R make_dist_config / make_loss_config)
# ---------------------------------------------------------------------------


def make_dist_config(
    distance_type: str = "euclidean",
    salience_weights: list[float] | None = None,
    order_p: float = 2.0,
) -> DistanceConfig:
    """Create a :class:`DistanceConfig`.

    Parameters
    ----------
    distance_type:
        ``"euclidean"`` (default), ``"manhattan"``, ``"chebyshev"``,
        or ``"minkowski"``.
    salience_weights:
        Per-dimension salience weights.  ``None`` means uniform unit weights.
        Same rules as ``DistanceConfig``: finite and at least 0, and greater
        than 0 for functions that build a 2D shape.
    order_p:
        Minkowski exponent (only used when ``distance_type="minkowski"``).

    Returns
    -------
    DistanceConfig
    """
    dt = check_choice(distance_type, "make_dist_config", "distance_type", list(_DIST_TYPE_INT))
    return DistanceConfig(distance_type=dt, salience_weights=salience_weights, order_p=order_p)


def make_loss_config(
    loss_type: str = "quadratic",
    sensitivity: float = 1.0,
    max_loss: float = 1.0,
    steepness: float = 1.0,
) -> LossConfig:
    """Create a :class:`LossConfig`.

    Parameters
    ----------
    loss_type:
        ``"linear"``, ``"quadratic"`` (default), or ``"gaussian"``.
    sensitivity:
        α for linear / quadratic.
    max_loss:
        α for Gaussian.
    steepness:
        β for Gaussian.

    Returns
    -------
    LossConfig
    """
    lt = check_choice(loss_type, "make_loss_config", "loss_type", list(_LOSS_TYPE_INT))
    return LossConfig(
        loss_type=lt,
        sensitivity=sensitivity,
        max_loss=max_loss,
        steepness=steepness,
    )


# ---------------------------------------------------------------------------
# Internal cffi conversion helpers (used by all binding modules)
# ---------------------------------------------------------------------------


def _number(value, name: str, where: str) -> float:
    """Return ``value`` as a float, or raise an end-user error.

    A configuration field must be one number that is not NaN.  ``None``, a
    list, a string or NaN is rejected here with a message that names the field
    (R gives the same message from its ``make_*_config`` constructors).
    Infinite values are left to the library, which rejects them where they
    are not allowed.
    """
    ok = isinstance(value, (int, float, np.integer, np.floating)) and not isinstance(
        value, bool
    )
    if not ok or value != value:
        raise ValueError(
            f"{where}: {name} must be a single number, but got {value!r}. "
            f"Supply one number, for example {name} = 1."
        )
    return float(value)


def _check_weights_length(weights_arr, n_voters: int, fn: str) -> None:
    """Raise if there is not exactly one weight per voter.

    The C API reads ``n_voters`` doubles from ``weights`` and cannot see the
    array's real length, so a shorter array is read past its end (review
    findings S05c-001 and S05d-001).  The message text is the same in the R
    binding (``.check_weights_length``).
    """
    if len(weights_arr) != n_voters:
        raise ValueError(
            f"{fn}: weights has length {len(weights_arr)} but there are "
            f"{n_voters} voters. Supply exactly one weight per voter."
        )


def _to_cffi_dist(dist: DistanceConfig, n_dims: int = 2) -> tuple:
    """Convert a DistanceConfig to a (cffi SCS_DistanceConfig*, keepalive) pair.

    Parameters
    ----------
    dist:
        The DistanceConfig to convert.
    n_dims:
        Spatial dimension of the problem.  Used only when
        ``dist.salience_weights is None`` to provide uniform unit weights
        of the correct length (the C API requires n_weights == n_dims).

    ``dist`` may be ``None``, which means ``DistanceConfig()``.  Anything
    else that is not a ``DistanceConfig`` is refused with the sentence R gives
    from ``.dist_cfg``.

    The ``keepalive`` list must remain alive for the duration of the C call.
    """
    if dist is None:
        dist = DistanceConfig()
    if not isinstance(dist, DistanceConfig):
        raise ValueError(
            "dist_config must be a distance configuration made with "
            f"make_dist_config(), but got {describe_value(dist)}. Build it "
            "with make_dist_config(), or leave dist_config out for Euclidean "
            "distance with a weight of 1 on every dimension."
        )
    dt_str = check_choice(
        dist.distance_type, "DistanceConfig", "distance_type", list(_DIST_TYPE_INT)
    )
    cfg = _ffi.new("SCS_DistanceConfig *")
    keepalive: list = []
    cfg.distance_type = _DIST_TYPE_INT[dt_str]
    cfg.order_p = _number(dist.order_p, "order_p", "DistanceConfig")
    if dist.salience_weights is not None:
        wbuf = _ffi.new(
            "double[]",
            [_number(w, "each salience weight", "DistanceConfig") for w in dist.salience_weights],
        )
        keepalive.append(wbuf)
        cfg.salience_weights = wbuf
        cfg.n_weights = len(dist.salience_weights)
    else:
        # Uniform unit weights: C API still requires n_weights == n_dims.
        wbuf = _ffi.new("double[]", [1.0] * n_dims)
        keepalive.append(wbuf)
        cfg.salience_weights = wbuf
        cfg.n_weights = n_dims
    return cfg, keepalive


def _to_cffi_loss(loss: LossConfig):
    """Convert a LossConfig to a cffi SCS_LossConfig*."""
    lt_str = check_choice(loss.loss_type, "LossConfig", "loss_type", list(_LOSS_TYPE_INT))
    cfg = _ffi.new("SCS_LossConfig *")
    cfg.loss_type = _LOSS_TYPE_INT[lt_str]
    cfg.sensitivity = _number(loss.sensitivity, "sensitivity", "LossConfig")
    cfg.max_loss = _number(loss.max_loss, "max_loss", "LossConfig")
    cfg.steepness = _number(loss.steepness, "steepness", "LossConfig")
    return cfg


def _c_double_array(arr) -> tuple:
    """Return (cffi double[], n_elements). Input can be any array-like."""
    a = np.asarray(arr, dtype=np.float64).ravel()
    buf = _ffi.cast("double *", _ffi.from_buffer(a))
    return buf, a  # keep `a` alive to keep `buf` valid


def _c_points(points, fn: str, arg: str) -> tuple:
    """Return (cffi double*, flat array, n_points) for a list of 2D points.

    The shape is checked by ``check_points_2d``: a flat sequence with an even
    number of values, or a 2D array with one row per point and 2 columns.
    Keep the returned array alive while the buffer is in use.
    """
    a = check_points_2d(points, fn, arg)
    buf = _ffi.cast("double *", _ffi.from_buffer(a))
    return buf, a, a.size // 2


def _c_int_array(arr) -> tuple:
    """Return (cffi int[], n_elements). Input can be any array-like."""
    a = np.asarray(arr, dtype=np.int32).ravel()
    buf = _ffi.cast("int *", _ffi.from_buffer(a))
    return buf, a
