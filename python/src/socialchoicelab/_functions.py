"""Stateless utility functions: version, distance, loss, level-set, geometry.

All indices are 0-based.  Array inputs accept any array-like and are
converted to numpy internally.  Array outputs are numpy ndarrays.
"""

from __future__ import annotations

import math
import numbers
from collections.abc import Mapping

import numpy as np

from socialchoicelab._checks import (
    INT_MAX,
    check_flat_point,
    check_point_2d,
    check_whole,
    resolve_k,
    describe_value as _describe_value,
)
from socialchoicelab._error import SCSError, _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab._types import (
    DistanceConfig,
    LossConfig,
    _c_double_array,
    _c_points,
    _check_weights_length,
    _to_cffi_dist,
    _to_cffi_loss,
)

__all__ = [
    "scs_version",
    "calculate_distance",
    "distance_to_utility",
    "normalize_utility",
    "level_set_1d",
    "ic_interval_1d",
    "level_set_2d",
    "level_set_to_polygon",
    "level_set_polygon_2d",
    "ic_polygon_2d",
    "convex_hull_2d",
    "majority_prefers_2d",
    "weighted_majority_prefers_2d",
    "pairwise_matrix_2d",
]

_ERR = 512

_LEVEL_SET_TYPE_NAMES = {0: "circle", 1: "ellipse", 2: "superellipse", 3: "polygon"}
_LEVEL_SET_TYPE_CODES = {name: code for code, name in _LEVEL_SET_TYPE_NAMES.items()}

# The keys each level set type needs (review finding S05c-009).
_LEVEL_SET_FIELDS = {
    "circle": ("center_x", "center_y", "param0"),
    "ellipse": ("center_x", "center_y", "param0", "param1"),
    "superellipse": ("center_x", "center_y", "param0", "param1", "exponent_p"),
    "polygon": ("center_x", "center_y", "vertices"),
}


def _level_set_field_meaning(field: str, type_name: str) -> str:
    if field == "param0":
        return "the radius" if type_name == "circle" else "the first semi-axis"
    return {
        "center_x": "the x coordinate of the centre",
        "center_y": "the y coordinate of the centre",
        "param1": "the second semi-axis",
        "exponent_p": "the exponent",
        "vertices": "the 4 corner points",
    }[field]


def _check_level_set(level_set, fn: str) -> dict:
    """Check a level set before ``level_set_to_polygon`` hands it to the library.

    The dict that :func:`level_set_2d` returns can be edited or built by hand,
    so every key the type needs is checked (review findings S05c-009 and
    S03a-003).  Returns a dict with the checked values of the keys the type
    uses.  The message texts are the same in the R binding
    (``.check_level_set``), apart from how a rejected value is described.
    """
    hint = " Pass the value returned by level_set_2d()."
    if not isinstance(level_set, Mapping):
        raise ValueError(
            f"{fn}: level_set must be the value returned by level_set_2d(), "
            f"but got {_describe_value(level_set)}.{hint}"
        )
    have_text = ", ".join(str(k) for k in level_set) or "nothing"
    if "type" not in level_set:
        raise ValueError(f'{fn}: level_set has no "type". It has: {have_text}.{hint}')
    type_name = level_set["type"]
    if not isinstance(type_name, str) or type_name not in _LEVEL_SET_FIELDS:
        raise ValueError(
            f"{fn}: level_set has type {_describe_value(type_name)}, but the type "
            f'must be "circle", "ellipse", "superellipse" or "polygon".{hint}'
        )
    out: dict = {"type": type_name}
    for field in _LEVEL_SET_FIELDS[type_name]:
        meaning = _level_set_field_meaning(field, type_name)
        value = level_set.get(field)
        if value is None:
            raise ValueError(
                f'{fn}: level_set has no "{field}" ({meaning}), which '
                f'{"an" if type_name == "ellipse" else "a"} "{type_name}" level set needs. It has: {have_text}.{hint}'
            )
        if field == "vertices":
            got = None
            try:
                arr = np.asarray(value)
                if arr.dtype.kind not in "fiu":
                    raise TypeError
                arr = arr.astype(np.float64)
            except (TypeError, ValueError):
                arr = None
                got = _describe_value(value)
            if arr is not None:
                if arr.ndim == 2 and arr.shape != (4, 2):
                    got = f"a matrix with {arr.shape[0]} rows and {arr.shape[1]} columns"
                elif arr.ndim != 2:
                    got = _describe_value(value)
                elif not np.all(np.isfinite(arr)):
                    got = "a value that is not finite"
            if got is not None:
                raise ValueError(
                    f'{fn}: "vertices" of level_set must be 4 rows of 2 finite '
                    f"numbers (x, y) for a polygon, but got {got}.{hint}"
                )
            out[field] = arr
            continue
        if (
            isinstance(value, bool)
            or not isinstance(value, numbers.Real)
            or not math.isfinite(value)
        ):
            raise ValueError(
                f'{fn}: "{field}" ({meaning}) of level_set must be a single '
                f"finite number, but got {_describe_value(value)}.{hint}"
            )
        value = float(value)
        if field in ("param0", "param1") and value < 0:
            raise ValueError(
                f'{fn}: "{field}" ({meaning}) of level_set must not be '
                f"negative, but got {value:g}.{hint}"
            )
        if field == "exponent_p" and not 1.0 <= value <= 100.0:
            raise ValueError(
                f'{fn}: "exponent_p" (the exponent) of level_set must be from 1 to '
                f"100, but got {value:g}.{hint}"
            )
        out[field] = value
    return out


# ---------------------------------------------------------------------------
# API version
# ---------------------------------------------------------------------------


def scs_version() -> dict:
    """Return the compiled C API version as a dict.

    Returns
    -------
    dict
        ``{"major": int, "minor": int, "patch": int}``
    """
    major = _ffi.new("int *")
    minor = _ffi.new("int *")
    patch = _ffi.new("int *")
    err = new_err_buf()
    _check(_lib.scs_api_version(major, minor, patch, err, _ERR), err)
    return {"major": int(major[0]), "minor": int(minor[0]), "patch": int(patch[0])}


# ---------------------------------------------------------------------------
# Distance and utility functions
# ---------------------------------------------------------------------------


def calculate_distance(
    ideal,
    alt,
    dist_config: DistanceConfig | None = None,
) -> float:
    """Compute the distance between two N-dimensional points.

    Parameters
    ----------
    ideal:
        Array of n_dims floats (voter ideal point).
    alt:
        Array of n_dims floats (alternative position).
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean with a weight
        of 1 on every dimension.  A configuration with salience weights must
        have one weight per coordinate.

    Returns
    -------
    float
    """
    ip = check_flat_point(ideal, "calculate_distance", "ideal")
    ap = check_flat_point(alt, "calculate_distance", "alt")
    n_dims = len(ip)
    if len(ap) != n_dims:
        raise ValueError(
            f"calculate_distance: ideal has {n_dims} coordinates but alt has "
            f"{len(ap)}. Supply two points with the same number of coordinates."
        )
    cfg, ka = _to_cffi_dist(dist_config, n_dims=n_dims)
    if cfg.n_weights != n_dims:
        # Same sentence as R's calculate_distance.
        raise ValueError(
            f"calculate_distance: dist_config has {cfg.n_weights} salience "
            f"weights, but the points have {n_dims} coordinates. Supply one "
            "weight per coordinate, or leave salience_weights out for a "
            "weight of 1 on every dimension."
        )
    ip_buf = _ffi.cast("double *", _ffi.from_buffer(ip))
    ap_buf = _ffi.cast("double *", _ffi.from_buffer(ap))
    out = _ffi.new("double *")
    err = new_err_buf()
    _check(_lib.scs_calculate_distance(ip_buf, ap_buf, n_dims, cfg, out, err, _ERR), err)
    return float(out[0])


def distance_to_utility(
    distance: float,
    loss_config: LossConfig | None = None,
) -> float:
    """Convert a distance value to utility using the given loss function.

    Parameters
    ----------
    distance:
        Non-negative distance value.
    loss_config:
        Loss function configuration.  ``None`` defaults to quadratic loss.

    Returns
    -------
    float
        Utility value (≤ 0 for these loss functions).
    """
    if loss_config is None:
        loss_config = LossConfig()
    cfg = _to_cffi_loss(loss_config)
    out = _ffi.new("double *")
    err = new_err_buf()
    _check(_lib.scs_distance_to_utility(float(distance), cfg, out, err, _ERR), err)
    return float(out[0])


def normalize_utility(
    utility: float,
    max_distance: float,
    loss_config: LossConfig | None = None,
) -> float:
    """Normalize utility to [0, 1] given the maximum possible distance.

    Parameters
    ----------
    utility:
        Raw utility (from :func:`distance_to_utility`).
    max_distance:
        Maximum distance used to define the worst utility.
    loss_config:
        Loss function configuration (must match how utility was computed).
        ``None`` defaults to quadratic loss.

    Returns
    -------
    float
        Normalized utility in [0, 1].
    """
    if loss_config is None:
        loss_config = LossConfig()
    cfg = _to_cffi_loss(loss_config)
    out = _ffi.new("double *")
    err = new_err_buf()
    _check(
        _lib.scs_normalize_utility(float(utility), float(max_distance), cfg, out, err, _ERR),
        err,
    )
    return float(out[0])


# ---------------------------------------------------------------------------
# Level-set functions
# ---------------------------------------------------------------------------


def level_set_1d(
    ideal: float,
    weight: float,
    utility_level: float,
    loss_config: LossConfig | None = None,
) -> np.ndarray:
    """Compute the 1D level set: up to 2 points where u(x) = utility_level.

    The result is empty only when no point has that utility: a level above 0,
    or, with Gaussian loss, a level at or below ``-max_loss``. A loss setting
    that is not valid (for example a sensitivity that is not greater than 0)
    or a weight that is not greater than 0 raises
    :class:`SCSInvalidArgumentError`; it does not give an empty result.

    Parameters
    ----------
    ideal:
        Ideal point coordinate (1D).
    weight:
        Salience weight (> 0).
    utility_level:
        Target utility level.
    loss_config:
        Loss configuration.  ``None`` defaults to quadratic.

    Returns
    -------
    numpy.ndarray
        Array of 0, 1, or 2 floats.
    """
    if loss_config is None:
        loss_config = LossConfig()
    cfg = _to_cffi_loss(loss_config)
    out_pts = _ffi.new("double[2]")
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_level_set_1d(
            float(ideal), float(weight), float(utility_level), cfg, out_pts, out_n, err, _ERR
        ),
        err,
    )
    n = int(out_n[0])
    return np.array([float(out_pts[i]) for i in range(n)], dtype=np.float64)


def ic_interval_1d(
    ideal: float,
    reference_x: float,
    loss_config: LossConfig | None = None,
    dist_config: DistanceConfig | None = None,
) -> np.ndarray:
    """1D indifference curve through a reference point.

    Returns the points that are as far from the ideal as ``reference_x`` is:
    ``reference_x`` and its mirror image about the ideal, in increasing order
    (one point when ``reference_x`` is the ideal). The curve is built from the
    distance itself, so it is exact for every loss type and every reference
    point. The loss and distance settings are still checked, and a setting
    that is not valid raises :class:`SCSInvalidArgumentError`.

    ``dist_config`` must be one-dimensional (``n_weights == 1``) with a weight
    greater than 0.
    """
    if loss_config is None:
        loss_config = LossConfig()
    if dist_config is None:
        dist_config = DistanceConfig(salience_weights=[1.0])
    lcfg = _to_cffi_loss(loss_config)
    dcfg, _ka = _to_cffi_dist(dist_config, n_dims=1)
    out_pts = _ffi.new("double[2]")
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_ic_interval_1d(
            float(ideal),
            float(reference_x),
            lcfg,
            dcfg,
            out_pts,
            out_n,
            err,
            _ERR,
        ),
        err,
    )
    n = int(out_n[0])
    return np.array([float(out_pts[i]) for i in range(n)], dtype=np.float64)


def level_set_2d(
    ideal_x: float,
    ideal_y: float,
    utility_level: float,
    loss_config: LossConfig | None = None,
    dist_config: DistanceConfig | None = None,
) -> dict:
    """Compute the 2D level set (exact shape).

    Parameters
    ----------
    ideal_x, ideal_y:
        Ideal point coordinates.
    utility_level:
        Target utility level.
    loss_config:
        Loss configuration.  ``None`` defaults to quadratic.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.

    Returns
    -------
    dict with keys:
        ``type`` — ``"circle"``, ``"ellipse"``, ``"superellipse"``, or
        ``"polygon"``.
        ``center_x``, ``center_y`` — centre of the level set: the ideal
        point, for every type.
        ``param0`` — radius (circle) or first semi-axis.
        ``param1`` — second semi-axis (ellipse / superellipse).
        ``exponent_p`` — Minkowski exponent (superellipse).
        ``vertices`` — ``ndarray`` of shape ``(n_vertices, 2)`` for
        polygon type; ``None`` otherwise.
    """
    if loss_config is None:
        loss_config = LossConfig()
    if dist_config is None:
        dist_config = DistanceConfig()
    loss_cfg = _to_cffi_loss(loss_config)
    dist_cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    out = _ffi.new("SCS_LevelSet2d *")
    err = new_err_buf()
    _check(
        _lib.scs_level_set_2d(
            float(ideal_x), float(ideal_y), float(utility_level),
            loss_cfg, dist_cfg, out, err, _ERR,
        ),
        err,
    )
    type_name = _LEVEL_SET_TYPE_NAMES.get(int(out.type), "unknown")
    verts = None
    if type_name == "polygon" and int(out.n_vertices) > 0:
        nv = int(out.n_vertices)
        verts = np.array(
            [[float(out.vertices[2 * i]), float(out.vertices[2 * i + 1])] for i in range(nv)],
            dtype=np.float64,
        )
    return {
        "type": type_name,
        "center_x": float(out.center_x),
        "center_y": float(out.center_y),
        "param0": float(out.param0),
        "param1": float(out.param1),
        "exponent_p": float(out.exponent_p),
        "vertices": verts,
    }


def level_set_to_polygon(level_set: dict, num_samples: int = 64) -> np.ndarray:
    """Sample a level set as a closed polygon.

    Parameters
    ----------
    level_set:
        Dict returned by :func:`level_set_2d`.
    num_samples:
        Number of samples for smooth shapes (circle/ellipse/superellipse).
        Ignored for polygon (exact 4 vertices are returned).

    Returns
    -------
    numpy.ndarray of shape ``(n_pts, 2)``.

    Raises
    ------
    ValueError
        If ``level_set`` is not a shape :func:`level_set_2d` could have
        returned.  A dict returned by :func:`level_set_2d` always passes.  A
        dict that was edited or built by hand must have the keys its ``type``
        needs: ``center_x`` and ``center_y`` for every type; ``param0`` for a
        circle; ``param0`` and ``param1`` for an ellipse; those two and
        ``exponent_p`` (from 1 to 100) for a superellipse; ``vertices`` (4
        rows of 2 numbers) for a polygon.  Numbers must be finite, and
        ``param0`` and ``param1`` must not be negative.  Keys a type does not
        use are ignored.
    """
    num_samples = check_whole(num_samples, "level_set_to_polygon", "num_samples", 3, INT_MAX)
    checked = _check_level_set(level_set, "level_set_to_polygon")
    ls = _ffi.new("SCS_LevelSet2d *")
    ls.type = _LEVEL_SET_TYPE_CODES[checked["type"]]
    ls.center_x = checked["center_x"]
    ls.center_y = checked["center_y"]
    ls.param0 = checked.get("param0", 0.0)
    ls.param1 = checked.get("param1", 0.0)
    ls.exponent_p = checked.get("exponent_p", 0.0)
    ls.n_vertices = 0
    if "vertices" in checked:
        ls.n_vertices = 4
        for i in range(4):
            ls.vertices[2 * i] = checked["vertices"][i, 0]
            ls.vertices[2 * i + 1] = checked["vertices"][i, 1]

    # Size query
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(_lib.scs_level_set_to_polygon(ls, int(num_samples), _ffi.NULL, 0, out_n, err, _ERR), err)
    n_pts = int(out_n[0])

    # Fill
    buf = _ffi.new("double[]", n_pts * 2)
    err = new_err_buf()
    _check(
        _lib.scs_level_set_to_polygon(ls, int(num_samples), buf, n_pts, out_n, err, _ERR), err
    )
    return np.frombuffer(_ffi.buffer(buf, n_pts * 2 * 8), dtype=np.float64).reshape(n_pts, 2).copy()


def level_set_polygon_2d(
    ideal_x: float,
    ideal_y: float,
    utility_level: float,
    loss_config: LossConfig | None = None,
    dist_config: DistanceConfig | None = None,
    num_samples: int = 64,
) -> np.ndarray:
    """Sample a 2D level set at ``utility_level`` as a polygon in one C call.

    Equivalent to :func:`level_set_2d` followed by :func:`level_set_to_polygon`,
    without building an intermediate dict in Python.
    """
    num_samples = check_whole(num_samples, "level_set_polygon_2d", "num_samples", 3, INT_MAX)
    if loss_config is None:
        loss_config = LossConfig()
    if dist_config is None:
        dist_config = DistanceConfig()
    loss_cfg = _to_cffi_loss(loss_config)
    dist_cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_level_set_polygon_2d(
            float(ideal_x),
            float(ideal_y),
            float(utility_level),
            loss_cfg,
            dist_cfg,
            int(num_samples),
            _ffi.NULL,
            0,
            out_n,
            err,
            _ERR,
        ),
        err,
    )
    n_pts = int(out_n[0])
    buf = _ffi.new("double[]", n_pts * 2)
    err = new_err_buf()
    _check(
        _lib.scs_level_set_polygon_2d(
            float(ideal_x),
            float(ideal_y),
            float(utility_level),
            loss_cfg,
            dist_cfg,
            int(num_samples),
            buf,
            n_pts,
            out_n,
            err,
            _ERR,
        ),
        err,
    )
    return np.frombuffer(_ffi.buffer(buf, n_pts * 2 * 8), dtype=np.float64).reshape(n_pts, 2).copy()


def ic_polygon_2d(
    ideal_x: float,
    ideal_y: float,
    sq_x: float,
    sq_y: float,
    loss_config: LossConfig | None = None,
    dist_config: DistanceConfig | None = None,
    num_samples: int = 64,
) -> np.ndarray:
    """Compute the indifference curve through a reference point as a polygon.

    The curve is the set of points at the same weighted distance from the
    ideal as the reference point. It is built from that distance directly, so
    it is exact for every loss type and every reference point, however far
    away. The loss settings are still checked, and a setting that is not valid
    raises :class:`SCSInvalidArgumentError`.

    Parameters
    ----------
    ideal_x, ideal_y:
        Voter's ideal point coordinates.
    sq_x, sq_y:
        Reference point coordinates (status quo or seat position).
    loss_config:
        Loss configuration. ``None`` defaults to quadratic.
    dist_config:
        Distance configuration. ``None`` defaults to Euclidean.
    num_samples:
        Number of boundary samples for smooth shapes (>= 3).
        Ignored for polygon shapes (exact 4 vertices are returned).

    Returns
    -------
    numpy.ndarray of shape ``(n_pts, 2)``.
    """
    num_samples = check_whole(num_samples, "ic_polygon_2d", "num_samples", 3, INT_MAX)
    if loss_config is None:
        loss_config = LossConfig()
    if dist_config is None:
        dist_config = DistanceConfig()
    loss_cfg = _to_cffi_loss(loss_config)
    dist_cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_ic_polygon_2d(
            float(ideal_x), float(ideal_y), float(sq_x), float(sq_y),
            loss_cfg, dist_cfg, int(num_samples),
            _ffi.NULL, 0, out_n, err, _ERR,
        ),
        err,
    )
    n_pts = int(out_n[0])
    buf = _ffi.new("double[]", n_pts * 2)
    err = new_err_buf()
    _check(
        _lib.scs_ic_polygon_2d(
            float(ideal_x), float(ideal_y), float(sq_x), float(sq_y),
            loss_cfg, dist_cfg, int(num_samples),
            buf, n_pts, out_n, err, _ERR,
        ),
        err,
    )
    return np.frombuffer(_ffi.buffer(buf, n_pts * 2 * 8), dtype=np.float64).reshape(n_pts, 2).copy()


# ---------------------------------------------------------------------------
# Geometry — convex hull and majority preference
# ---------------------------------------------------------------------------


def convex_hull_2d(points) -> np.ndarray:
    """Compute the 2D convex hull of a set of points.

    Parameters
    ----------
    points:
        Flat array ``[x0, y0, x1, y1, …]`` or array of shape ``(n, 2)``.

    Returns
    -------
    numpy.ndarray of shape ``(n_hull, 2)``
        Hull vertices in counter-clockwise order.
    """
    pts_buf, pts, n_points = _c_points(points, "convex_hull_2d", "points")
    out_xy = _ffi.new("double[]", n_points * 2)
    out_n = _ffi.new("int *")
    err = new_err_buf()
    _check(_lib.scs_convex_hull_2d(pts_buf, n_points, out_xy, out_n, err, _ERR), err)
    n_hull = int(out_n[0])
    return np.frombuffer(_ffi.buffer(out_xy, n_hull * 2 * 8), dtype=np.float64).reshape(n_hull, 2).copy()


def majority_prefers_2d(
    point_a,
    point_b,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> bool:
    """Test whether a k-majority of voters prefer point A to point B.

    Parameters
    ----------
    point_a:
        First alternative: one 2D point, exactly 2 numbers ``(x, y)``.
    point_b:
        Second alternative: one 2D point, exactly 2 numbers ``(x, y)``.
    voter_ideals:
        Flat ``[x0, y0, …]`` array of voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    k:
        Majority threshold: ``"simple"`` (default) for a simple majority, or a
        whole number of at least 1.

    Returns
    -------
    bool
        ``True`` if A defeats B under k-majority.
    """
    pa = check_point_2d(point_a, "majority_prefers_2d", "point_a")
    pb = check_point_2d(point_b, "majority_prefers_2d", "point_b")
    xy_buf, xy_arr, n_voters = _c_points(voter_ideals, "majority_prefers_2d", "voter_ideals")
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    k = resolve_k(k, "majority_prefers_2d")
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_majority_prefers_2d(
            float(pa[0]), float(pa[1]),
            float(pb[0]), float(pb[1]),
            xy_buf, n_voters, cfg, int(k), out, err, _ERR,
        ),
        err,
    )
    return bool(out[0])


def weighted_majority_prefers_2d(
    point_a,
    point_b,
    voter_ideals,
    weights,
    dist_config: DistanceConfig | None = None,
    threshold: float = 0.5,
) -> bool:
    """Test whether the weighted majority of voters prefer point A to point B.

    Parameters
    ----------
    point_a:
        First alternative: one 2D point, exactly 2 numbers ``(x, y)``.
    point_b:
        Second alternative: one 2D point, exactly 2 numbers ``(x, y)``.
    voter_ideals:
        Flat ``[x0, y0, …]`` voter ideal points.
        An array of shape ``(n, 2)``, one row per point, means the same.
    weights:
        Voter weights, exactly one per voter (all must be > 0).  Any other
        length raises ``ValueError``.
    dist_config:
        Distance configuration.  ``None`` defaults to Euclidean.
    threshold:
        Weight fraction in ``(0, 1]``.  Use 0.5 for simple weighted majority.

    Returns
    -------
    bool
    """
    pa = check_point_2d(point_a, "weighted_majority_prefers_2d", "point_a")
    pb = check_point_2d(point_b, "weighted_majority_prefers_2d", "point_b")
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    xy_buf, xy_arr, n_voters = _c_points(
        voter_ideals, "weighted_majority_prefers_2d", "voter_ideals"
    )
    w_buf, w_arr = _c_double_array(weights)
    _check_weights_length(w_arr, n_voters, "weighted_majority_prefers_2d")
    out = _ffi.new("int *")
    err = new_err_buf()
    _check(
        _lib.scs_weighted_majority_prefers_2d(
            float(pa[0]), float(pa[1]),
            float(pb[0]), float(pb[1]),
            xy_buf, n_voters, w_buf, cfg, float(threshold), out, err, _ERR,
        ),
        err,
    )
    return bool(out[0])


def pairwise_matrix_2d(
    alts,
    voter_ideals,
    dist_config: DistanceConfig | None = None,
    k: int | str = "simple",
) -> np.ndarray:
    """Compute the n_alts × n_alts pairwise preference matrix.

    Entry ``[i, j]`` is:
    - ``1``  (SCS_PAIRWISE_WIN)  if alt i is preferred by more voters than j.
    - ``0``  (SCS_PAIRWISE_TIE)  if equal numbers prefer each.
    - ``-1`` (SCS_PAIRWISE_LOSS) if alt j is preferred by more voters than i.

    The matrix is antisymmetric: ``M[i,j] = -M[j,i]``, ``M[i,i] = 0``.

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
    numpy.ndarray of shape ``(n_alts, n_alts)`` and dtype ``int32``.
    """
    k = resolve_k(k, "pairwise_matrix_2d")
    if dist_config is None:
        dist_config = DistanceConfig()
    cfg, ka = _to_cffi_dist(dist_config, n_dims=2)
    alt_buf, alt_arr, n_alts = _c_points(alts, "pairwise_matrix_2d", "alts")
    vtr_buf, vtr_arr, n_voters = _c_points(voter_ideals, "pairwise_matrix_2d", "voter_ideals")
    # C API returns row-major; numpy is also row-major, so no transposition needed.
    mat = np.zeros((n_alts, n_alts), dtype=np.int32)
    mat_buf = _ffi.cast("int *", _ffi.from_buffer(mat))
    err = new_err_buf()
    _check(
        _lib.scs_pairwise_matrix_2d(
            alt_buf, n_alts, vtr_buf, n_voters, cfg, int(k),
            mat_buf, n_alts * n_alts, err, _ERR,
        ),
        err,
    )
    return mat
