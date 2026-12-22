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
