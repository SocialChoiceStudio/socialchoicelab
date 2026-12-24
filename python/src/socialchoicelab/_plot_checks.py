"""Input checks shared by the plot functions (review package F21).

Before F21 the plot functions did not check what they were given. A voter
with a missing value emptied the whole axis, an odd number of values gave x
and y lists of different lengths, and a wrong length stopped with a raw
``IndexError``. Each helper here raises with an end-user sentence: what
failed, what was entered, and how to fix it. The sentences are the same as
in ``r/R/plot_checks.R``, apart from how each language spells a value
(``[0, 0]`` and ``c(0, 0)``). The shared table of bad inputs is
``python/tests/plot_bad_inputs.tsv`` (copied to ``r/tests/testthat/``).
"""

from __future__ import annotations

import math
import numbers

import numpy as np

from socialchoicelab._checks import (
    INT_MAX,
    _numeric_array,
    _show_value,
    check_object,
    check_point_2d,
    check_points_2d,
    check_whole,
    describe_value,
)


def _nonfinite_name(v: float) -> str:
    """A non-finite number as it is named in a message (as R names it)."""
    if math.isnan(v):
        return "NaN"
    return "Inf" if v > 0 else "-Inf"


def _check_finite(arr, fn: str, arg: str) -> None:
    bad = np.flatnonzero(~np.isfinite(arr))
    if bad.size:
        k = int(bad[0])
        raise ValueError(
            f"{fn}: {arg} holds {_nonfinite_name(float(arr[k]))} as value "
            f"number {k + 1}, but every coordinate must be a finite number. "
            "Remove the point or fill in the missing value."
        )


def plot_points_2d(x, fn: str, arg: str):
    """A list of 2D points for a plot, as a flat float64 array.

    Accepts the shapes ``check_points_2d`` accepts (a flat list
    x1, y1, x2, y2, ... or an array with one row per point and 2 columns)
    and requires every value to be finite. An empty list stays empty.
    """
    flat = check_points_2d(x, fn, arg)
    _check_finite(flat, fn, arg)
    return flat


def plot_point_2d(x, fn: str, arg: str):
    """One 2D point for a plot: exactly 2 finite numbers."""
    pt = check_point_2d(x, fn, arg)
    _check_finite(pt, fn, arg)
    return pt


def plot_numbers(x, fn: str, arg: str):
    """The voters of a 1D run, as a flat float64 array.

    A flat list of finite numbers, or an array with one row per voter and 1
    column (the shape ``competition_run`` takes for a 1D run).
    """
    arr = _numeric_array(x)
    bad_shape = arr is not None and not (
        arr.ndim <= 1 or (arr.ndim == 2 and arr.shape[1] == 1)
    )
    if arr is None or bad_shape:
        got = (
            "an array of shape " + " x ".join(str(d) for d in arr.shape)
            if bad_shape
            else describe_value(x)
        )
        raise ValueError(
            f"{fn}: {arg} must be a flat list of numbers or a matrix with 1 "
            f"column, but got {got}. Supply one number for each voter."
        )
    arr = arr.ravel()
    _check_finite(arr, fn, arg)
    return arr


def plot_number(x, fn: str, arg: str, at_least=None) -> float:
    """One finite number, optionally of at least *at_least*."""
    ok = (
        isinstance(x, numbers.Real)
        and not isinstance(x, bool)
        and math.isfinite(x)
        and (at_least is None or x >= at_least)
    )
    if not ok:
        limit = f" of at least {at_least}" if at_least is not None else ""
        raise ValueError(
            f"{fn}: {arg} must be a single finite number{limit}, but got "
            f"{describe_value(x)}. Supply one number, for example {arg} = 1."
        )
    return float(x)


def plot_names(x, n: int, fn: str, arg: str, what: str) -> list[str]:
    """Names for *n* points. *what* is the plural noun ("voters")."""
    names = [x] if isinstance(x, str) else [str(v) for v in x]
    if len(names) != n:
        raise ValueError(
            f"{fn}: {arg} has {len(names)} names, but the number of {what} "
            f"is {n}. Supply one name for each, or leave {arg} out for the "
            "default names."
        )
    return names


def plot_dim_names(x, fn: str) -> list[str]:
    """The two axis labels."""
    ok = (
        isinstance(x, (list, tuple))
        and len(x) == 2
        and all(isinstance(v, str) for v in x)
    )
    if not ok:
        raise ValueError(
            f"{fn}: dim_names must be exactly 2 names, one for each "
            f"dimension, but got {describe_value(x)}. Supply for example "
            'dim_names = ("Dimension 1", "Dimension 2").'
        )
    return [x[0], x[1]]


def plot_limits(x, fn: str, arg: str) -> list[float]:
    """Axis limits: 2 finite numbers, the smaller first."""
    arr = _numeric_array(x)
    ok = (
        arr is not None
        and arr.ndim == 1
        and arr.size == 2
        and bool(np.all(np.isfinite(arr)))
        and arr[0] < arr[1]
    )
    if not ok:
        raise ValueError(
            f"{fn}: {arg} must be 2 finite numbers with the smaller one "
            f"first, but got {_show_value(x)}. Supply for example {arg} = "
            f"[-1, 1], or leave {arg} out to fit the data."
        )
    return [float(arr[0]), float(arr[1])]


def plot_size(x, fn: str, arg: str) -> int:
    """A width or height in pixels: a whole number of at least 1."""
    return check_whole(x, fn, arg, 1, INT_MAX)


def plot_alpha(x, fn: str) -> float:
    """An opacity from 0 (clear) to 1 (solid)."""
    ok = (
        isinstance(x, numbers.Real)
        and not isinstance(x, bool)
        and math.isfinite(x)
        and 0 <= x <= 1
    )
    if not ok:
        raise ValueError(
            f"{fn}: alpha is {_show_value(x)}, but it must be a single "
            "number from 0 to 1. Supply for example alpha = 0.5."
        )
    return float(x)


def plot_trace(x):
    """A competition trace, where the animation needs one."""
    return check_object(
        x, "CompetitionTrace", "trace",
        "Pass the trace that competition_run() returns.",
    )
