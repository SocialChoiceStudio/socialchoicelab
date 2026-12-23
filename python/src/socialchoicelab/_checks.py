"""Checks for seeds, whole numbers, flags and stream names (review packages F15, F16).

R stores numbers as doubles, which hold every whole number exactly only up
to 2**53. A seed, a skip count and the bounds of a whole-number draw are
therefore limited to that range, in Python and in R alike, so that a value
recorded in one language means the same in the other. The sentences below
are the same as in ``r/R/utils.R``.
"""

from __future__ import annotations

import math
import operator

MAX_WHOLE = 9007199254740991  # 2**53 - 1


def _show_value(x) -> str:
    """Short text form of a value for an error message."""
    s = repr(x)
    return s if len(s) <= 60 else s[:57] + "..."


def _whole_in(x, lo: int, hi: int):
    """Return *x* as an ``int`` if it is one whole number in [lo, hi], else None.

    Accepts an ``int``, a NumPy integer, or a float with a whole value (R
    cannot tell 42 from 42.0 either). A ``bool`` and a ``str`` are refused.
    """
    if isinstance(x, bool):
        return None
    try:
        v = operator.index(x)
    except TypeError:
        try:
            is_float = isinstance(x, float) or type(x).__name__.startswith("float")
            f = float(x) if is_float else None
        except (TypeError, ValueError):
            f = None
        if f is None or not math.isfinite(f) or f != math.floor(f):
            return None
        v = int(f)
    if getattr(x, "ndim", 0) != 0:
        return None
    return v if lo <= v <= hi else None


def check_seed(x, fn: str, arg: str) -> int:
    """A seed: one whole number from 0 to 2**53 - 1."""
    v = _whole_in(x, 0, MAX_WHOLE)
    if v is None:
        raise ValueError(
            f"{fn}: {arg} is {_show_value(x)}, but a seed must be a single "
            "whole number from 0 to 9007199254740991 (2^53 - 1). "
            "Pass a seed in that range, for example 42."
        )
    return v


def check_whole(x, fn: str, arg: str, lo: int, hi: int) -> int:
    """One whole number from *lo* to *hi*."""
    v = _whole_in(x, lo, hi)
    if v is None:
        raise ValueError(
            f"{fn}: {arg} is {_show_value(x)}, but it must be a single "
            f"whole number from {lo} to {hi}."
        )
    return v


INT_MAX = 2147483647


def check_count(x, where: str, name: str) -> int:
    """A whole-number setting that fits the library's 32-bit counts.

    The sentence is the one R gives from ``.check_count`` in ``r/R/utils.R``.
    A negative value is left to the library, which names the setting and the
    allowed range.
    """
    v = _whole_in(x, -INT_MAX, INT_MAX)
    if v is None:
        raise ValueError(
            f"{where}: {name} must be a single whole number, but got "
            f"{_show_value(x)}. Supply one whole number, for example "
            f"{name} = 1."
        )
    return v


def check_flag(x, where: str, name: str) -> bool:
    """A flag: ``True`` or ``False`` and nothing else.

    ``bool()`` would read ``"False"``, ``1`` or NaN as true. The sentence is
    the one R gives from ``.check_flag``, with Python's spelling of the two
    values.
    """
    if not (isinstance(x, bool) or type(x).__name__ in ("bool_", "bool")):
        raise ValueError(
            f"{where}: {name} must be True or False, but got "
            f"{_show_value(x)}. Supply {name} = True or {name} = False."
        )
    return bool(x)


def _is_name(x) -> bool:
    return isinstance(x, str) and x != "" and "\0" not in x


def check_stream_name(x) -> bytes:
    """A stream name: one non-empty string. Returns it encoded as UTF-8."""
    if not _is_name(x):
        raise ValueError(
            f"stream_name is {_show_value(x)}, but a stream name must be a "
            'single non-empty string, for example "voters".'
        )
    return x.encode("utf-8")


def check_stream_names(x) -> list[bytes]:
    """The names passed to ``register``: one or more non-empty strings.

    A single string is one name, as in R.
    """
    names = [x] if isinstance(x, str) else x
    ok = isinstance(names, (list, tuple)) and len(names) >= 1 and all(
        _is_name(n) for n in names
    )
    if not ok:
        raise ValueError(
            f"stream_names is {_show_value(x)}, but it must be one or more "
            'non-empty strings, for example ["voters", "ties"].'
        )
    return [n.encode("utf-8") for n in names]


# ---------------------------------------------------------------------------
# Lists of 2D points, option names and objects (review package F17; owner
# answers Q38 and Q65)
#
# A list of 2D points is either a flat sequence x1, y1, x2, y2, ... or a 2D
# array with one row per point and 2 columns. Both mean the same points.
# Anything else (an odd number of values, an array that is not n by 2, an
# array with 3 or more dimensions) is an error that states the shape it got.
# Before F17 such input was flattened and read as pairs, which gave wrong
# results with no message. The sentences are the same as in ``r/R/utils.R``
# (``.points_2d``), apart from how a rejected value is described.
# ---------------------------------------------------------------------------

_POINTS_FIX = (
    "Supply either a flat list of numbers x1, y1, x2, y2, ... or a matrix "
    "with one row per point and 2 columns (x, y)."
)


def describe_value(x) -> str:
    """A rejected value in a few words, for an error message."""
    import numbers

    import numpy as np

    if x is None:
        return "None"
    if isinstance(x, (str, bool, numbers.Number)):
        return repr(x)
    if isinstance(x, np.ndarray):
        return f"an array of shape {x.shape}"
    try:
        return f"a {type(x).__name__} of length {len(x)}"
    except TypeError:
        return f"an object of type '{type(x).__name__}'"


def _numeric_array(x):
    """*x* as a float64 array, or None when it does not hold plain numbers.

    Text, ``None``, booleans and ragged lists are refused, as R's
    ``is.numeric`` refuses them.
    """
    import numpy as np

    try:
        arr = np.asarray(x)
    except (TypeError, ValueError):
        return None
    if arr.size == 0 and arr.dtype.kind in "fiuO":
        return arr.astype(np.float64)
    if arr.dtype.kind not in "fiu":
        return None
    return arr.astype(np.float64)


def check_points_2d(x, fn: str, arg: str):
    """Return a list of 2D points as a flat float64 array x1, y1, x2, y2, ..."""
    import numpy as np

    arr = _numeric_array(x)
    if arr is None:
        raise ValueError(
            f"{fn}: {arg} must be numeric, but got {describe_value(x)}. "
            f"{_POINTS_FIX}"
        )
    if arr.ndim >= 2:
        if arr.ndim != 2 or arr.shape[1] != 2:
            shape = " x ".join(str(d) for d in arr.shape)
            raise ValueError(
                f"{fn}: {arg} has shape {shape}, but a matrix of 2D points "
                "must have one row per point and 2 columns (x, y). "
                f"{_POINTS_FIX}"
            )
    elif arr.size % 2 != 0:
        raise ValueError(
            f"{fn}: {arg} has {arr.size} values, but a flat list of 2D points "
            f"needs an even number (x1, y1, x2, y2, ...). {_POINTS_FIX}"
        )
    # An empty list is left to the library, which names the count that must
    # be at least 1 (review package F12).
    return np.ascontiguousarray(arr).ravel()


def check_flat_point(x, fn: str, arg: str):
    """One point in any number of dimensions, as a flat float64 array."""
    arr = _numeric_array(x)
    if arr is None or arr.ndim > 1:
        got = (
            "an array of shape " + " x ".join(str(d) for d in arr.shape)
            if arr is not None
            else describe_value(x)
        )
        raise ValueError(
            f"{fn}: {arg} must be one point given as a flat list of "
            f"coordinates, but got {got}. Supply one number per dimension, "
            f"for example {arg} = [0, 1]."
        )
    return arr.ravel()


def check_point_2d(x, fn: str, arg: str):
    """One 2D point: exactly 2 numbers. Returns them as a float64 array.

    The sentence is the one R gives from ``.point_2d``.
    """
    arr = _numeric_array(x)
    if arr is None or arr.ndim != 1 or arr.size != 2:
        raise ValueError(
            f"{fn}: {arg} must be one 2D point, which is exactly 2 numbers "
            f"(x, y), but got {describe_value(x)}. Supply for example "
            f"{arg} = [0, 0]."
        )
    return arr


def resolve_k(k, fn: str) -> int:
    """The majority threshold: ``"simple"`` gives -1, a whole number k of at
    least 1 gives k. Anything else is an error.

    The sentence is the one R gives from ``.resolve_k``. The library reads
    -1 as a simple majority; the number -1 itself is refused here, as in R
    (review finding S05c-005).
    """
    if isinstance(k, str) and k == "simple":
        return -1
    v = _whole_in(k, 1, INT_MAX)
    if v is None:
        raise ValueError(
            f'{fn}: k is {_show_value(k)}, but it must be "simple" or a '
            "single whole number from 1 to 2147483647."
        )
    return v


def check_choice(x, where: str, name: str, choices) -> str:
    """One of a fixed set of option names, spelled exactly (lower case).

    The sentence is the one R gives from ``.check_choice``. A name in
    capital letters is refused, as in R (review finding S06b-007). ``None``
    or a number used to fail with a raw ``AttributeError`` (S05d-016).
    """
    key = x if isinstance(x, str) else None
    if key not in choices:
        shown = f"'{x}'" if isinstance(x, str) else _show_value(x)
        raise ValueError(
            f"{where}: unknown {name} {shown}. Choose one of: "
            f"{', '.join(choices)}."
        )
    return key


def check_object(x, class_name: str, arg: str, hint: str):
    """An object of one of the package's classes, passed where *arg* belongs.

    The class is matched by name so that this module needs no import of the
    class. The sentence is the one R gives from ``.check_object``.
    """
    if class_name not in [c.__name__ for c in type(x).__mro__]:
        raise TypeError(
            f"{arg} must be a {class_name} object, but got "
            f"{describe_value(x)}. {hint}"
        )
    return x


def check_profile(x):
    return check_object(
        x, "Profile", "profile",
        "Create one with profile_build_spatial() or another profile_ function.",
    )


def check_stream_manager(x):
    return check_object(
        x, "StreamManager", "stream_manager",
        "Create one with StreamManager(master_seed).",
    )


def check_winset(x):
    return check_object(x, "Winset", "other", "Create one with winset_2d().")
