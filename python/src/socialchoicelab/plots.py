"""Spatial voting visualization helpers (C10/C13).

Static 2D spatial plots use a canvas payload dict from :func:`plot_spatial_voting`
and :func:`layer_*` functions; :func:`save_plot` writes standalone HTML.

Competition animations use :func:`animate_competition_canvas` (self-contained HTML).

Layers compose by passing the dict from one function into the next::

    import socialchoicelab.plots as sclp
    import numpy as np

    voters = np.array([-1.0, -0.5, 0.0, 0.0, 0.8, 0.6, -0.4, 0.8, 0.5, -0.7])
    sq = np.array([0.0, 0.0])
    fig = sclp.plot_spatial_voting(voters, sq=sq, theme="dark2")
    fig = sclp.layer_ic(fig, voters, sq, theme="dark2")
    _ = sclp.save_plot(fig, "/tmp/p.html")  # writes HTML
"""

from __future__ import annotations

import json
import math
import warnings
from pathlib import Path

import numpy as np

_PACKAGE_DIR = Path(__file__).parent
_CORE_JS_PATH = _PACKAGE_DIR / "scs_canvas_core.js"
_COMPETITION_JS_PATH = _PACKAGE_DIR / "competition_canvas.js"
_SPATIAL_JS_PATH = _PACKAGE_DIR / "spatial_voting_canvas.js"
_THREE_JS_PATH = _PACKAGE_DIR / "three.min.js"
_UTILITY_SURFACE_JS_PATH = _PACKAGE_DIR / "utility_surface_canvas.js"

from socialchoicelab._functions import (
    ic_interval_1d,
    ic_polygon_2d,
    level_set_to_polygon,
)
from socialchoicelab._geometry import centroid_2d, marginal_median_2d
from socialchoicelab._winset import winset_2d
from socialchoicelab._types import DistanceConfig, LossConfig, _to_cffi_dist
from socialchoicelab._checks import (
    INT_MAX,
    _show_value,
    check_choice,
    check_whole,
)
from socialchoicelab._plot_checks import (
    plot_dim_names,
    plot_limits,
    plot_names,
    plot_number,
    plot_numbers,
    plot_point_2d,
    plot_points_2d,
    plot_size,
    plot_trace,
)
from socialchoicelab._error import _check, new_err_buf
from socialchoicelab._loader import _ffi, _lib
from socialchoicelab.palette import (
    scl_palette,
    scl_theme_colors,
    _layer_fill_color,
    _layer_line_color,
    _voter_point_color,
    _alt_point_color,
    _candidate_colors_1d,
    _centroid_overlay_color,
    _marginal_median_overlay_color,
    _overlay_triangle_outline_color,
    _ic_uniform_line,
    _preferred_uniform_fill,
    _preferred_uniform_line,
)

__all__ = [
    "plot_spatial_voting",
    "animate_competition_canvas",
    "load_competition_canvas",
    "layer_ic",
    "layer_preferred_regions",
    "layer_winset",
    "layer_yolk",
    "layer_uncovered_set",
    "layer_convex_hull",
    "layer_centroid",
    "layer_marginal_median",
    "save_plot",
    "render_spatial_voting_html",
    "scl_palette",
    "scl_theme_colors",
]


def _flat_to_xy(v) -> tuple[np.ndarray, np.ndarray]:
    arr = np.asarray(v, dtype=float).ravel()
    return arr[0::2], arr[1::2]


def _circle_pts(cx: float, cy: float, r: float, n: int = 64) -> tuple[np.ndarray, np.ndarray]:
    theta = np.linspace(0.0, 2.0 * math.pi, n + 1)
    return cx + r * np.cos(theta), cy + r * np.sin(theta)


def _padded_range(vals: np.ndarray, pad_frac: float = 0.12, min_pad: float = 0.5) -> list[float]:
    lo, hi = float(np.min(vals)), float(np.max(vals))
    pad = max((hi - lo) * pad_frac, min_pad)
    return [lo - pad, hi + pad]


def _range_with_origin(vals: np.ndarray, pad_frac: float = 0.12, min_pad: float = 0.5) -> list[float]:
    lo, hi = _padded_range(vals, pad_frac=pad_frac, min_pad=min_pad)
    return [min(lo, 0.0), max(hi, 0.0)]


def _names_from_strategies(kinds: list[str]) -> list[str]:
    """Generate display names from strategy kinds.

    If a strategy appears once, just use its title-cased name (e.g. "Hunter").
    If it appears multiple times, append a letter: "Hunter A", "Hunter B", etc.
    """
    from collections import Counter
    counts = Counter(kinds)
    labels: list[str] = []
    counters: dict[str, int] = {}
    for k in kinds:
        nice = k.title()
        if counts[k] == 1:
            labels.append(nice)
        else:
            idx = counters.get(k, 0)
            counters[k] = idx + 1
            labels.append(f"{nice} {chr(65 + idx)}")
    return labels


def _annotate_names_with_strategies(names: list[str], kinds: list[str]) -> list[str]:
    """Append strategy kind to user-supplied names: 'Biden' → 'Biden (Hunter)'."""
    return [f"{name} ({kind.title()})" for name, kind in zip(names, kinds)]


def _spatial_canvas_theme_colors(theme: str) -> dict[str, str]:
    """Mirror R .spatial_canvas_theme_colors for JSON theme_colors."""
    ws_fill, ws_line = scl_theme_colors("winset", theme=theme)
    hull_fill, hull_line = scl_theme_colors("convex_hull", theme=theme)
    yolk_fill, yolk_line = scl_theme_colors("yolk", theme=theme)
    unc_fill, unc_line = scl_theme_colors("uncovered_set", theme=theme)
    return {
        "plot_bg": "#ffffff" if theme == "bw" else "#fafafa",
        "grid": "rgba(60,60,60,0.15)" if theme == "bw" else "rgba(140,140,140,0.18)",
        "axis": "rgba(40,40,40,0.5)" if theme == "bw" else "rgba(100,100,100,0.45)",
        "text": "#111111" if theme == "bw" else "#2d2d2d",
        "text_light": "#555555" if theme == "bw" else "#888888",
        "border": "#bbbbbb" if theme == "bw" else "#d4d4d4",
        "voter_fill": _voter_point_color(theme),
        "voter_stroke": "rgba(255,255,255,0.7)" if theme == "bw" else "rgba(255,255,255,0.65)",
        "alt_fill": _alt_point_color(theme),
        "sq_fill": "rgba(40,40,40,0.92)" if theme == "bw" else "rgba(255,200,0,0.95)",
        "winset_fill": ws_fill,
        "winset_line": ws_line,
        "hull_fill": hull_fill,
        "hull_line": hull_line,
        "ic_line": _ic_uniform_line(theme),
        "pref_fill": _preferred_uniform_fill(theme),
        "pref_line": _preferred_uniform_line(theme),
        "yolk_fill": yolk_fill,
        "yolk_line": yolk_line,
        "uncovered_fill": unc_fill,
        "uncovered_line": unc_line,
    }


def _assert_spatial_payload(fig: object) -> dict:
    if not isinstance(fig, dict):
        raise TypeError(f"Expected dict from plot_spatial_voting(), got {type(fig).__name__}.")
    if not fig.get("_scs_spatial_canvas"):
        raise TypeError("Expected canvas payload dict from plot_spatial_voting() and layer_*().")
    return fig


def _poly_to_flat_xy(px: list[float], py: list[float]) -> list[float]:
    arr = np.column_stack((px, py)).astype(float)
    return arr.ravel(order="C").tolist()


def plot_spatial_voting(
    voters,
    alternatives=None,
    sq=None,
    voter_names=None,
    alt_names=None,
    dim_names=("Dimension 1", "Dimension 2"),
    title="Spatial Voting Analysis",
    show_labels=False,
    layer_toggles=True,
    xlim=None,
    ylim=None,
    theme="dark2",
    width=700,
    height=600,
):
    """Create a base 2D spatial voting plot.

    Parameters
    ----------
    voters:
        Voter ideal points: a flat array ``[x0, y0, x1, y1, …]`` or an
        array with one row per voter and 2 columns. Every value must be a
        finite number; ``NaN`` or an infinite value is an error.
    alternatives:
        Alternative coordinates in the same two shapes, or ``None``.
    sq:
        Exactly 2 finite numbers ``[x, y]`` for the status quo, or ``None``.
    voter_names:
        One label per voter.  ``None`` uses ``["V1", "V2", …]``.
    alt_names:
        One label per alternative.  ``None`` uses ``["Alt 1", …]``.
    dim_names:
        Exactly 2 axis title strings.
    title:
        Plot title, or ``None`` for no title.
    show_labels:
        Draw text labels directly on the graph for SQ and alternatives.
    layer_toggles:
        If ``True`` (default), show a bottom checkbox bar to toggle visibility
        (like the competition canvas; crop below the plot for slides). The legend
        with symbols stays on the right of the plot on the canvas. If ``False``,
        omit the bottom bar for publication figures; all layers remain visible.
    xlim, ylim:
        ``[min, max]`` for explicit axis ranges.  ``None`` auto-computes.
    theme:
        Colour theme: ``"dark2"`` (default, ColorBrewer Dark2, colorblind-safe),
        ``"set2"``, ``"okabe_ito"``, ``"paired"``, or ``"bw"`` (black-and-white
        print).  Pass the same value to every ``layer_*`` call for coordinated
        colours across the whole plot.
    width, height:
        Widget dimensions in pixels (used when saving HTML).

    Returns
    -------
    dict
        Canvas payload for :func:`layer_*` and :func:`save_plot`.

    Examples
    --------
    >>> import socialchoicelab.plots as sclp
    >>> import numpy as np
    >>> voters = np.array([-1.0, -0.5, 0.0, 0.0, 0.8, 0.6])
    >>> fig = sclp.plot_spatial_voting(voters, sq=np.array([0.0, 0.0]))
    """
    fn = "plot_spatial_voting"
    vx, vy = _flat_to_xy(plot_points_2d(voters, fn, "voters"))
    n_v = len(vx)
    if voter_names is None:
        voter_names = [f"V{i + 1}" for i in range(n_v)]
    else:
        voter_names = plot_names(voter_names, n_v, fn, "voter_names", "voters")

    all_x = list(vx)
    all_y = list(vy)
    sqv = None
    if sq is not None:
        sqv = plot_point_2d(sq, fn, "sq")
        all_x.append(float(sqv[0]))
        all_y.append(float(sqv[1]))
    alts_flat: list[float] = []
    n_a = 0
    if alternatives is not None:
        ax, ay = _flat_to_xy(plot_points_2d(alternatives, fn, "alternatives"))
        n_a = len(ax)
        all_x.extend(ax.tolist())
        all_y.extend(ay.tolist())
        alts_flat = np.ravel(np.column_stack((ax, ay)), order="C").tolist()
    if alt_names is None:
        alt_names_out = [f"Alt {i + 1}" for i in range(n_a)]
    else:
        alt_names_out = plot_names(
            alt_names, n_a, fn, "alt_names", "alternatives"
        )
    dim_names = plot_dim_names(dim_names, fn)
    if xlim is not None:
        xlim = plot_limits(xlim, fn, "xlim")
    if ylim is not None:
        ylim = plot_limits(ylim, fn, "ylim")
    width = plot_size(width, fn, "width")
    height = plot_size(height, fn, "height")

    if (xlim is None or ylim is None) and len(all_x) == 0:
        raise ValueError(
            f"{fn}: there are no voters, no alternatives and no sq to set "
            "the axes from. Supply at least one point, or supply both xlim "
            "and ylim."
        )
    if xlim is None:
        xlim = _range_with_origin(np.array(all_x))
    if ylim is None:
        ylim = _range_with_origin(np.array(all_y))

    payload = {
        "voters_x": vx.astype(float).tolist(),
        "voters_y": vy.astype(float).tolist(),
        "voter_names": list(voter_names),
        "alternatives": alts_flat,
        "alternative_names": alt_names_out,
        "sq": None if sq is None else [float(sqv[0]), float(sqv[1])],
        "xlim": [float(xlim[0]), float(xlim[1])],
        "ylim": [float(ylim[0]), float(ylim[1])],
        "dim_names": [str(dim_names[0]), str(dim_names[1])],
        "title": None if title is None else str(title),
        "theme": str(theme),
        "theme_colors": _spatial_canvas_theme_colors(theme),
        "show_labels": bool(show_labels),
        "layer_toggles": bool(layer_toggles),
        "layers": {},
    }
    out = dict(payload)
    out["_scs_spatial_canvas"] = True
    out["_width"] = int(width)
    out["_height"] = int(height)
    return out



def _serialise_overlays_static(overlays):
    """Convert an overlays dict to the overlays_static JSON structure."""
    if not overlays:
        return None
    _POINT_KEYS   = {"centroid", "marginal_median", "geometric_mean"}
    _POLYGON_KEYS = {"pareto_set"}
    result = {}
    for key, obj in overlays.items():
        if key in _POINT_KEYS:
            if not (isinstance(obj, (tuple, list)) and len(obj) == 2):
                raise TypeError(
                    f"Overlay '{key}' must be a (x, y) tuple from the "
                    "corresponding _2d() function."
                )
            result[key] = {"x": float(obj[0]), "y": float(obj[1])}
        elif key in _POLYGON_KEYS:
            arr = np.asarray(obj, dtype=float)
            if arr.ndim != 2 or arr.shape[1] != 2:
                raise TypeError(
                    f"Overlay '{key}' must be an (n, 2) array from convex_hull_2d()."
                )
            result[key] = {"polygon": arr.tolist()}
        else:
            valid = sorted(_POINT_KEYS | _POLYGON_KEYS)
            raise ValueError(
                f"Unknown overlay key '{key}'. Valid keys: {valid}."
            )
    return result


# Seconds one 2D winset takes per voter cubed. Measured on an Apple M-series
# laptop with Euclidean distance and 64 samples (0.25 s for 21 voters, 1.7 s
# for 41, 5.5 s for 61, 25 s for 101). Manhattan and Chebyshev winsets are
# faster. R holds the same number in competition_canvas.R.
_WINSET_SECONDS_PER_VOTER_CUBED = 2.5e-5


def _winset_seconds_estimate(n_winsets: int, n_voters: int) -> float:
    return float(n_winsets) * float(n_voters) ** 3 * _WINSET_SECONDS_PER_VOTER_CUBED


def _duration_words(seconds: float) -> str:
    """"45 seconds", "9 minutes" or "2.5 hours".

    floor(x + 0.5) rounds a half up in both languages.
    """
    if seconds < 90:
        n = math.floor(seconds + 0.5)
        return f"{n} {'second' if n == 1 else 'seconds'}"
    if seconds < 5400:
        return f"{math.floor(seconds / 60 + 0.5)} minutes"
    return f"{math.floor(seconds / 360 + 0.5) / 10:.1f} hours"


def _animation_sizes(ic_num_samples, ic_max_curves, winset_num_samples,
                     winset_max, winset_max_seconds):
    """The size settings of animate_competition_canvas(), checked.

    R gives the same sentences from ``.animation_sizes()``.
    """
    fn = "animate_competition_canvas"
    ic_num_samples = check_whole(ic_num_samples, fn, "ic_num_samples", 3, INT_MAX)
    ic_max_curves = check_whole(ic_max_curves, fn, "ic_max_curves", 0, INT_MAX)
    winset_num_samples = check_whole(
        winset_num_samples, fn, "winset_num_samples", 4, INT_MAX
    )
    winset_max = check_whole(winset_max, fn, "winset_max", 0, INT_MAX)
    ok = (
        isinstance(winset_max_seconds, (int, float, np.integer, np.floating))
        and not isinstance(winset_max_seconds, (bool, np.bool_))
        and not math.isnan(winset_max_seconds)
        and winset_max_seconds >= 0
    )
    if not ok:
        raise ValueError(
            f"{fn}: winset_max_seconds is {_show_value(winset_max_seconds)}, "
            "but it must be a single number of at least 0."
        )
    return (ic_num_samples, ic_max_curves, winset_num_samples, winset_max,
            float(winset_max_seconds))


def _flat_path_to_ring(path_flat) -> list[list[float]]:
    """Convert flat [x0,y0,...] coordinates to [[x,y], ...] ring form."""
    arr = np.asarray(path_flat, dtype=float).ravel()
    return [[float(arr[i]), float(arr[i + 1])] for i in range(0, len(arr) - 1, 2)]


def _build_overlays_frames(
    n_frames: int,
    ic_data=None,
    ic_indices=None,
    winsets=None,
    candidate_regions=None,
):
    """Build canonical per-frame overlays from the legacy payload parts."""
    frames = [{} for _ in range(int(n_frames))]

    if ic_data is not None:
        for frame_i, seat_curves in enumerate(ic_data):
            frame_entries = []
            seat_idxs = (
                ic_indices[frame_i]
                if ic_indices is not None and frame_i < len(ic_indices)
                else list(range(len(seat_curves)))
            )
            for seat_i, voter_curves in enumerate(seat_curves):
                frame_entries.append({
                    "candidate": int(seat_idxs[seat_i]),
                    "curves": [
                        {"ring": _flat_path_to_ring(curve)}
                        for curve in voter_curves
                        if curve is not None
                    ],
                })
            if frame_entries:
                frames[frame_i]["indifference_curves"] = frame_entries

    if winsets is not None:
        for frame_i, frame_ws in enumerate(winsets):
            frame_entries = []
            for ws in frame_ws:
                if not ws:
                    continue
                paths = ws.get("paths") or []
                holes = ws.get("is_hole") or []
                polygons = [
                    {
                        "ring": _flat_path_to_ring(path_flat),
                        "hole": bool(holes[path_i]) if path_i < len(holes) else False,
                    }
                    for path_i, path_flat in enumerate(paths)
                    if path_flat is not None
                ]
                frame_entries.append({
                    "candidate": int(ws.get("competitor_idx", 0)),
                    "polygons": polygons,
                })
            if frame_entries:
                frames[frame_i]["winsets"] = frame_entries

    if candidate_regions is not None:
        for frame_i, frame_regions in enumerate(candidate_regions):
            frame_entries = []
            for region in frame_regions:
                if not region:
                    continue
                polygons = [
                    {"ring": _flat_path_to_ring(path_flat), "hole": False}
                    for path_flat in (region.get("paths") or [])
                    if path_flat is not None
                ]
                frame_entries.append({
                    "candidate": int(region.get("competitor_idx", 0)),
                    "polygons": polygons,
                })
            if frame_entries:
                frames[frame_i]["candidate_regions"] = frame_entries

    return frames if any(frame for frame in frames) else None


def _htmlwidgets_stub_script() -> str:
    return (
        "    window.HTMLWidgets = (function() {\n"
        "      var defs = [];\n"
        "      return {\n"
        "        widget: function(d) { defs.push(d); },\n"
        "        _init:  function(el, w, h, data) {\n"
        "          defs.forEach(function(d) {\n"
        '            if (d.type === "output") { d.factory(el, w, h).renderValue(data); }\n'
        "          });\n"
        "        }\n"
        "      };\n"
        "    })();\n"
    )


def _html_from_payload(payload, width, height):
    """Build self-contained HTML for the competition canvas widget."""
    if not _CORE_JS_PATH.exists() or not _COMPETITION_JS_PATH.exists():
        raise FileNotFoundError(
            "Competition canvas JS missing: expected "
            f"{_CORE_JS_PATH} and {_COMPETITION_JS_PATH} (copy from r/inst/htmlwidgets/)."
        )
    js_core = _CORE_JS_PATH.read_text(encoding="utf-8")
    js_player = _COMPETITION_JS_PATH.read_text(encoding="utf-8")
    # allow_nan=False: the bare word NaN is not JSON and must not reach a page.
    json_payload = json.dumps(payload, allow_nan=False)
    title = payload.get("title", "Competition Trajectories")
    w = str(int(width))
    h = str(int(height))
    return "\n".join([
        "<!DOCTYPE html>",
        "<html>",
        "<head>",
        '  <meta charset="utf-8">',
        '  <meta name="viewport" content="width=device-width, initial-scale=1">',
        "  <title>" + title + "</title>",
        "  <style>",
        "    * { box-sizing: border-box; margin: 0; padding: 0; }",
        "    body { background: #fff; }",
        '    #competition-canvas { width: ' + w + 'px; height: ' + h + 'px; }',
        "  </style>",
        "</head>",
        "<body>",
        '  <div id="competition-canvas"></div>',
        "  <script>",
        _htmlwidgets_stub_script(),
        "  </script>",
        "  <script>",
        js_core,
        "  </script>",
        "  <script>",
        js_player,
        "  </script>",
        "  <script>",
        "    HTMLWidgets._init(",
        '      document.getElementById("competition-canvas"),',
        "      " + w + ", " + h + ",",
        "      " + json_payload,
        "    );",
        "  </script>",
        "</body>",
        "</html>",
    ])


def _html_from_spatial_payload(payload: dict, width: int, height: int) -> str:
    """Build self-contained HTML for the static spatial voting canvas widget."""
    if not _CORE_JS_PATH.exists() or not _SPATIAL_JS_PATH.exists():
        raise FileNotFoundError(
            "Spatial canvas JS missing: expected "
            f"{_CORE_JS_PATH} and {_SPATIAL_JS_PATH} (copy from r/inst/htmlwidgets/)."
        )
    js_core = _CORE_JS_PATH.read_text(encoding="utf-8")
    js_spatial = _SPATIAL_JS_PATH.read_text(encoding="utf-8")
    json_payload = json.dumps(payload)
    title = str(payload.get("title", "Spatial Voting Analysis"))
    w = str(int(width))
    h = str(int(height))
    return "\n".join([
        "<!DOCTYPE html>",
        "<html>",
        "<head>",
        '  <meta charset="utf-8">',
        '  <meta name="viewport" content="width=device-width, initial-scale=1">',
        "  <title>" + title + "</title>",
        "  <style>",
        "    * { box-sizing: border-box; margin: 0; padding: 0; }",
        "    body { background: #fff; }",
        '    #spatial-voting-canvas { width: ' + w + 'px; height: ' + h + 'px; }',
        "  </style>",
        "</head>",
        "<body>",
        '  <div id="spatial-voting-canvas"></div>',
        "  <script>",
        _htmlwidgets_stub_script(),
        "  </script>",
        "  <script>",
        js_core,
        "  </script>",
        "  <script>",
        js_spatial,
        "  </script>",
        "  <script>",
        "    HTMLWidgets._init(",
        '      document.getElementById("spatial-voting-canvas"),',
        "      " + w + ", " + h + ",",
        "      " + json_payload,
        "    );",
        "  </script>",
        "</body>",
        "</html>",
    ])


# The version of the .scsview file layout that this package writes and reads.
_SCSVIEW_VERSION = 2


def _json_kind(x) -> str:
    """What kind of JSON value ``x`` is, in the words R's loader uses."""
    if x is None:
        return "null"
    if isinstance(x, dict):
        return "an object"
    if isinstance(x, list):
        return "a list"
    if isinstance(x, str):
        return "text"
    if isinstance(x, bool):
        return "true or false"
    if isinstance(x, (int, float)):
        return "a number"
    return "an unknown value"


def _json_has(field: str, x) -> str:
    """The clause that says what a file holds in ``field``.

    Text is shown in double quotes, so the text "2" and the number 2 read
    differently: ``has version "1"``, ``has version 3``, ``has a list as its
    version``, ``has no version``.
    """
    if x is None:
        return f"has no {field}"
    if isinstance(x, str):
        return f'has {field} "{x}"'
    if isinstance(x, bool):
        return f"has {field} {'true' if x else 'false'}"
    if isinstance(x, (int, float)):
        return f"has {field} {x:.15g}"
    return f"has {_json_kind(x)} as its {field}"


def _is_json_number(x) -> bool:
    return isinstance(x, (int, float)) and not isinstance(x, bool)


def _refuse_json_constant(name):
    raise ValueError(name)


def _read_scsview(path, check_width: bool, check_height: bool) -> dict:
    """Read and check a ``.scsview`` file and return its envelope.

    Every check gives one sentence, the same as R's ``.read_scsview``: what
    failed, what the file holds, and how to fix it.
    """
    head = f"load_competition_canvas: '{path}' "
    fix = (
        " Build the animation again with animate_competition_canvas() "
        "and save it."
    )
    try:
        # parse_constant: NaN and Infinity are not JSON; R refuses them too.
        envelope = json.loads(
            Path(path).read_text(encoding="utf-8"),
            parse_constant=_refuse_json_constant,
        )
    except (ValueError, RecursionError):
        raise ValueError(
            head + "is not a JSON file, so it is not a competition canvas "
            "file." + fix
        ) from None
    if not isinstance(envelope, dict):
        raise ValueError(
            head + f"holds {_json_kind(envelope)} at the top level, but a "
            "competition canvas file is a JSON object with the fields "
            "format, version and payload." + fix
        )
    fmt = envelope.get("format")
    if fmt != "scsview" or not isinstance(fmt, str):
        raise ValueError(
            head + _json_has("format", fmt) + ", but a competition canvas "
            'file has format "scsview". Is this file a competition canvas '
            "file?"
        )
    ver = envelope.get("version")
    if not (_is_json_number(ver) and ver == _SCSVIEW_VERSION):
        raise ValueError(
            head + _json_has("version", ver)
            + f"; this package reads version {_SCSVIEW_VERSION}." + fix
        )
    payload = envelope.get("payload")
    if not isinstance(payload, dict):
        has = (
            "has no payload" if payload is None
            else f"has a payload that is {_json_kind(payload)}"
        )
        raise ValueError(
            head + has + ", but the payload must be a JSON object." + fix
        )
    for field in ("rounds", "positions", "vote_shares", "competitor_names"):
        value = payload.get(field)
        if not isinstance(value, list):
            what = "missing" if value is None else _json_kind(value)
            raise ValueError(
                head + f"has a payload in which {field} is {what}, but the "
                "player needs the lists rounds, positions, vote_shares and "
                "competitor_names." + fix
            )
    n_frames = len(payload["rounds"])
    for field in (
        "positions", "vote_shares", "seat_holder_indices", "overlays_frames",
        "winset_intervals_1d", "indifference_curves",
    ):
        value = payload.get(field)
        if value is None:
            continue
        if not isinstance(value, list):
            raise ValueError(
                head + f"has a payload in which {field} is "
                f"{_json_kind(value)}, but it must be a list with one entry "
                "per frame." + fix
            )
        if len(value) != n_frames:
            raise ValueError(
                head + f"has {n_frames} entries in rounds but {len(value)} "
                f"in {field}, and every per-frame list must have the same "
                "length." + fix
            )
    sizes = (["width"] if check_width else []) + (
        ["height"] if check_height else []
    )
    for field in sizes:
        value = envelope.get(field)
        if value is None:
            continue
        ok = (
            _is_json_number(value) and math.isfinite(value)
            and value >= 1 and value == math.floor(value)
        )
        if not ok:
            raise ValueError(
                head + _json_has(field, value) + ", but a stored size "
                "must be a whole number of at least 1, or null. Pass width "
                "and height to load_competition_canvas(), or build the "
                "animation again with animate_competition_canvas() and save "
                "it."
            )
    return envelope


def _save_scsview(payload, width, height, payload_path):
    """Write the canvas payload envelope to a .scsview JSON file."""
    import datetime

    try:
        from importlib.metadata import version as _pkg_version
        gen_ver = _pkg_version("socialchoicelab")
    except Exception:
        gen_ver = "unknown"
    created = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    envelope = {
        "format":    "scsview",
        "version":   _SCSVIEW_VERSION,
        "created":   created,
        "generator": f"socialchoicelab/python/{gen_ver}",
        "width":     int(width),
        "height":    int(height),
        "payload":   payload,
    }
    # allow_nan=False: the bare word NaN is not JSON, and R cannot read it.
    Path(payload_path).write_text(
        json.dumps(envelope, allow_nan=False), encoding="utf-8"
    )


def _animate_competition_canvas_1d(
    trace,
    n_rounds,
    n_competitors,
    competitor_names,
    voters,
    title,
    theme,
    width,
    height,
    trail,
    trail_len,
    dim_names,
    overlays,
    path,
    compute_ic,
    ic_loss_config,
    ic_dist_config,
    ic_num_samples,
    ic_max_curves,
    compute_winset=False,
    payload_path=None,
):
    """Build the 1D canvas animation payload and HTML."""
    import warnings

    positions = [trace.round_positions(r) for r in range(n_rounds)]
    positions.append(trace.final_positions())
    frame_names = [f"Round {r + 1}" for r in range(n_rounds)] + ["Final"]

    vote_shares = [trace.round_vote_shares(r).tolist() for r in range(n_rounds)]
    vote_shares.append(trace.final_vote_shares().tolist())

    # Voters — 1D flat array (each element is one voter's ideal point)
    voter_flat = np.asarray(voters if voters is not None else [], dtype=float).ravel()
    voters_x = voter_flat.tolist()

    # Axis range
    all_x = voters_x + [float(p[c, 0]) for p in positions for c in range(n_competitors)]
    xlim = _range_with_origin(np.array(all_x)) if all_x else [-1.0, 1.0]

    # 1D candidate colours use a green-free palette (voter dots are lime green).
    colors = _candidate_colors_1d(n_competitors, alpha=0.95)
    voter_color = _voter_point_color(theme)

    # 1D overlays — centroid (mean) and marginal median; others are skipped with a warning
    _VALID_1D_OVERLAYS = {"centroid", "marginal_median"}
    overlays_out = {}
    if overlays:
        for key in overlays:
            if key == "centroid":
                overlays_out["centroid"] = {
                    "x": float(np.mean(voters_x)) if voters_x else 0.0
                }
            elif key == "marginal_median":
                overlays_out["marginal_median"] = {
                    "x": float(np.median(voters_x)) if voters_x else 0.0
                }
            else:
                warnings.warn(
                    f"Overlay '{key}' is not supported for 1D traces and will be "
                    f"skipped. Valid 1D overlays: {sorted(_VALID_1D_OVERLAYS)}.",
                    stacklevel=4,
                )
    overlays_serialised = overlays_out if overlays_out else None

    # 1D IC computation — single C call per voter (ic_interval_1d)
    ic_data_payload = None
    ic_indices_payload = None
    if compute_ic:
        n_voters = len(voters_x)
        if n_voters == 0:
            raise ValueError("compute_ic=True requires voters to be provided.")
        if ic_loss_config is None:
            ic_loss_config = LossConfig(loss_type="linear", sensitivity=1.0)
        if ic_dist_config is None:
            ic_dist_config = DistanceConfig(salience_weights=[1.0])

        n_frames = n_rounds + 1
        seat_idxs_per_frame = []
        for r in range(n_rounds):
            st = trace.round_seat_totals(r)
            seat_idxs_per_frame.append([int(i) for i in np.where(st > 0)[0]])
        final_ss = trace.final_seat_shares()
        seat_idxs_per_frame.append([int(i) for i in np.where(final_ss > 0)[0]])
        # ic_max_curves does not apply in 1D: each curve is two numbers
        # (lo, hi), so the work is small whatever the number of voters.

        ic_data_payload = []
        ic_indices_payload = []
        for frame_i, pos_mat in enumerate(positions):
            seat_idxs = seat_idxs_per_frame[frame_i]
            frame_curves = []
            frame_cidxs = []
            for s in seat_idxs:
                seat_x = float(pos_mat[s, 0])
                frame_cidxs.append(s)
                voter_curves = []
                for v in range(n_voters):
                    pts = ic_interval_1d(
                        float(voters_x[v]), float(seat_x),
                        ic_loss_config, ic_dist_config,
                    )
                    voter_curves.append(pts.tolist())
                frame_curves.append(voter_curves)
            ic_data_payload.append(frame_curves)
            ic_indices_payload.append(frame_cidxs)

    # Seat-holder indices (unconditional, used by JS stats block)
    seat_holder_indices = []
    for r in range(n_rounds):
        st = trace.round_seat_totals(r)
        seat_holder_indices.append([int(i) for i in np.where(st > 0)[0]])
    final_ss_all = trace.final_seat_shares()
    seat_holder_indices.append([int(i) for i in np.where(final_ss_all > 0)[0]])

    # 1D dim name — use first element of dim_names tuple
    if isinstance(dim_names, (list, tuple)) and len(dim_names) >= 1:
        dim_name_1d = str(dim_names[0])
    else:
        dim_name_1d = "Dimension 1"

    payload = {
        "n_dims":            1,
        "voters_x":          voters_x,
        "voter_color":       voter_color,
        "xlim":              xlim,
        "dim_names":         [dim_name_1d],
        "rounds":            frame_names,
        "positions": [
            [[float(p[c, 0])] for c in range(n_competitors)]
            for p in positions
        ],
        "competitor_names":  list(competitor_names),
        "competitor_colors": list(colors),
        "vote_shares":       vote_shares,
        "trail":             trail,
        "trail_length":      trail_len,
        "title":             title,
        "seat_holder_indices": seat_holder_indices,
    }
    if overlays_serialised is not None:
        payload["overlays_static"] = overlays_serialised
    if ic_data_payload is not None:
        payload["indifference_curves"]   = ic_data_payload
        payload["ic_competitor_indices"] = ic_indices_payload
    # WinSet intervals per frame (Euclidean 1D, exact O(n^2) sweep)
    if compute_winset:
        if not voters_x:
            raise ValueError("compute_winset=True requires voters to be provided.")
        voter_arr = np.asarray(voters_x, dtype=np.float64)
        n_frames_ws = n_rounds + 1
        seat_idxs_per_frame_ws = []
        for r in range(n_rounds):
            st = trace.round_seat_totals(r)
            seat_idxs_per_frame_ws.append([int(i) for i in np.where(st > 0)[0]])
        final_ss_ws = trace.final_seat_shares()
        seat_idxs_per_frame_ws.append([int(i) for i in np.where(final_ss_ws > 0)[0]])

        ws_data = []
        out_lo = _ffi.new("double *")
        out_hi = _ffi.new("double *")
        err_buf = new_err_buf()
        voter_ptr = _ffi.cast("double *", _ffi.from_buffer(voter_arr))
        for frame_i, pos_mat in enumerate(positions):
            seat_idxs = seat_idxs_per_frame_ws[frame_i]
            frame_ws = []
            for s in seat_idxs:
                seat_x = float(pos_mat[s, 0])
                rc = _lib.scs_winset_interval_1d(
                    voter_ptr, len(voters_x), seat_x,
                    out_lo, out_hi, err_buf, len(err_buf)
                )
                _check(rc, err_buf)
                # An empty winset comes back as NaN. JSON has no NaN, so
                # the two ends are sent as null, as in R.
                lo, hi = float(out_lo[0]), float(out_hi[0])
                ws_empty = not (math.isfinite(lo) and math.isfinite(hi))
                frame_ws.append({
                    "lo": None if ws_empty else lo,
                    "hi": None if ws_empty else hi,
                    "competitor_idx": s,
                })
            ws_data.append(frame_ws)
        payload["winset_intervals_1d"] = ws_data

    if payload_path is not None:
        _save_scsview(payload, width, height, payload_path)

    html = _html_from_payload(payload, width, height)
    if path is not None:
        Path(path).write_text(html, encoding="utf-8")
    return html


def animate_competition_canvas(
    trace,
    voters=None,
    competitor_names=None,
    title="Competition Trajectories",
    theme="dark2",
    width=900,
    height=800,
    trail="fade",
    trail_length="medium",
    dim_names=("Dimension 1", "Dimension 2"),
    overlays=None,
    path=None,
    compute_ic=False,
    ic_loss_config=None,
    ic_dist_config=None,
    ic_num_samples=32,
    ic_max_curves=5000,
    compute_winset=False,
    winset_dist_config=None,
    winset_k="simple",
    winset_num_samples=64,
    winset_max=1000,
    winset_max_seconds=120,
    compute_voronoi=False,
    voronoi_dist_config=None,
    payload_path=None,
):
    """Animate competition trajectories using the canvas-based HTML player.

    Returns a self-contained HTML string (and optionally writes it to ``path``).
    Data is sent once; the browser draws frames on demand, so long runs stay
    lightweight compared to frame-heavy animation formats.

    Parameters
    ----------
    trace:
        A :class:`socialchoicelab.CompetitionTrace`. Must be 2D.
    voters:
        Voter ideal points, or ``None``. In a 2D run: a flat array
        ``[x0, y0, x1, y1, …]`` or an ``(n, 2)`` array. In a 1D run: a flat
        array or an ``(n, 1)`` array. Every value must be a finite number.
        In a 2D animation the voters also give the "Heatmap" layer: a
        smoothed picture of where the voters are, whose blur width is 0.14 of
        the larger axis range of the plot (it is not fitted to the voters).
    competitor_names:
        Display labels for competitors. Defaults to ``["Competitor 1", ...]``.
    title:
        Plot title drawn on the canvas.
    theme:
        Colour theme — same options as :func:`plot_spatial_voting`.
    width, height:
        Widget dimensions in pixels.
    trail:
        ``"fade"`` (default), ``"full"``, or ``"none"``.
    trail_length:
        ``"short"`` (1/3 rounds), ``"medium"`` (1/2 rounds), ``"long"``
        (3/4 rounds), or a positive integer. Ignored when trail is not
        ``"fade"``.
    dim_names:
        Pair of axis title strings.
    path:
        If given, write the HTML to this file path in addition to returning it.
    compute_ic:
        When ``True``, compute per-frame indifference curves for every voter
        through each seat holder's position and bundle them into the widget
        payload. A toggle is then shown in the player UI. Requires ``voters``
        to be provided.
    ic_loss_config:
        :class:`LossConfig` for IC computation. ``None`` uses linear loss with
        sensitivity 1, producing pure iso-distance curves that match competition
        vote logic.
    ic_dist_config:
        :class:`DistanceConfig` for IC computation. ``None`` (default) uses
        the distance configuration the competition actually ran under
        (``trace.dist_config()``); pass an explicit value only to deliberately
        show indifference curves under a different metric than the trace.
    ic_num_samples:
        Number of polygon vertices per indifference curve for smooth shapes.
        Exact polygons always use 4 vertices. Default 32.
    ic_max_curves:
        Maximum total indifference curves allowed across all frames
        (``n_voters × seats_per_frame × n_frames``). Exceeding this raises a
        ``ValueError``; a total equal to the limit is accepted. Default 5000.
        Applies to 2D animations only: a 1D curve is two numbers, so no limit
        is needed.
    compute_winset:
        When ``True``, compute per-frame WinSet boundaries for each seat
        holder's current position and bundle them into the widget payload. A
        toggle is then shown in the player UI. Requires ``voters`` to be
        provided. The WinSet is computed using ``winset_k`` and
        ``winset_dist_config``; no assumption is made about which voting rule
        is in use.
    winset_dist_config:
        :class:`DistanceConfig` for WinSet computation. ``None`` (default)
        uses the distance configuration the competition actually ran under
        (``trace.dist_config()``); pass an explicit value only to deliberately
        show the WinSet under a different metric than the trace.
    winset_k:
        Voting rule threshold passed to :func:`winset_2d`: ``"simple"``
        (default) for a simple majority, or a whole number of at least 1.
        A 1D animation computes the winset for a simple majority only, so any
        other value is an error there.
    winset_num_samples:
        Boundary approximation quality (number of sample points on the WinSet
        boundary). Must be >= 4. Default 64.
    winset_max:
        Maximum total WinSet computations allowed in the whole animation
        (``seats_per_frame × n_frames``). Exceeding this raises a
        ``ValueError``; a total equal to the limit is accepted. It bounds the
        size of the page. Default 1000. Applies to 2D animations only.
    winset_max_seconds:
        Longest estimated time, in seconds, that building all the winsets of
        the animation may take. The estimate is ``n_winsets × n_voters**3 ×
        0.000025`` seconds: the time for one winset grows with the cube of the
        number of voters. A run whose estimate is above the limit is refused
        before any winset is built; raise the limit to wait for it
        (``float("inf")`` switches the check off). The estimate is rough: it
        was measured on one laptop for Euclidean distance, and Manhattan and
        Chebyshev winsets are faster. Default 120. Applies to 2D animations
        only: a 1D winset is fast.

    payload_path:
        If given, write the pre-computed payload (positions, ICs, WinSet,
        Cutlines, etc.) to this path as a ``.scsview`` JSON file before
        building the HTML.  The file can be reloaded later with
        :func:`load_competition_canvas` without recomputing anything.
    compute_voronoi:
        When ``True``, compute Euclidean Voronoi (candidate) regions per frame
        and show a "Voronoi" toggle in the canvas. Requires the trace itself
        to have run under Euclidean (L2) distance with uniform salience
        (``trace.dist_config()``) — raises a ``ValueError`` naming the
        trace's actual metric otherwise, since Voronoi regions are only
        geometrically valid relative to the metric the competition used.
        Default ``False``.
    voronoi_dist_config:
        :class:`DistanceConfig` for Voronoi (must be Euclidean when
        ``compute_voronoi`` is ``True``). ``None`` (default) uses the trace's
        own distance configuration, which must itself be Euclidean with
        uniform salience for ``compute_voronoi=True`` to succeed.

    Returns
    -------
    str
        A self-contained HTML string. If ``path`` is provided the same string
        is written to that file.
    """
    plot_trace(trace)
    n_rounds, n_competitors, n_dims = trace.dims()
    # Voters are a flat list of numbers in a 1D run and 2D points otherwise;
    # both are checked here, before either branch reads them.
    if voters is not None:
        voters = (
            plot_numbers(voters, "animate_competition_canvas", "voters")
            if n_dims == 1
            else plot_points_2d(voters, "animate_competition_canvas", "voters")
        )

    # The distance configuration the competition actually ran under. Overlay
    # parameters below default to this (rather than hardcoded Euclidean) and
    # Euclidean-only overlays are checked against it, not just against
    # whatever overlay-specific config the caller happened to pass — closing
    # the non-Euclidean overlay guard gap described in
    # docs/status/ROADMAP.md § Non-Euclidean geometry.
    trace_dist_config = trace.dist_config()
    if ic_dist_config is None:
        ic_dist_config = trace_dist_config
    if winset_dist_config is None:
        winset_dist_config = trace_dist_config
    if voronoi_dist_config is None:
        voronoi_dist_config = trace_dist_config

    # Validate common parameters before dispatching on dimensionality.
    strategy_kinds = trace.strategy_kinds()
    if competitor_names is None:
        competitor_names = _names_from_strategies(strategy_kinds)
    else:
        if len(competitor_names) != n_competitors:
            raise ValueError("competitor_names length must match n_competitors.")
        competitor_names = _annotate_names_with_strategies(
            list(competitor_names), strategy_kinds
        )
    check_choice(trail, "animate_competition_canvas", "trail", ["fade", "full", "none"])
    _TRAIL_SHORTHANDS = {"short", "medium", "long"}
    if isinstance(trail_length, str) and trail_length not in _TRAIL_SHORTHANDS:
        raise ValueError(
            f"trail_length {trail_length!r} is not recognised. "
            "Use 'short' (1/3 rounds), 'medium' (1/2 rounds), 'long' (3/4 rounds), "
            "or a positive integer."
        )

    n_segments_max = max(n_rounds, 0)
    if isinstance(trail_length, str):
        trail_len_common = max(1, {
            "short":  n_segments_max // 3,
            "medium": n_segments_max // 2,
            "long":   (n_segments_max * 3) // 4,
        }[trail_length])
    else:
        trail_len_common = int(trail_length)
        if trail_len_common < 1:
            raise ValueError(f"trail_length must be >= 1, got {trail_len_common}.")

    (ic_num_samples, ic_max_curves, winset_num_samples, winset_max,
     winset_max_seconds) = _animation_sizes(
        ic_num_samples, ic_max_curves, winset_num_samples, winset_max,
        winset_max_seconds,
    )

    if n_dims == 1:
        # The 1D winset is computed for a simple majority only. Drawing it
        # under another winset_k would show the wrong interval (S06d-012).
        if compute_winset and not (
            isinstance(winset_k, str) and winset_k == "simple"
        ):
            raise ValueError(
                f"animate_competition_canvas: winset_k is "
                f"{_show_value(winset_k)}, but a 1D animation computes the "
                "winset for a simple majority only. Use winset_k = "
                '"simple", or leave winset_k out.'
            )
        if compute_voronoi:
            warnings.warn(
                "animate_competition_canvas: compute_voronoi is not supported "
                "for 1D traces and was skipped.",
                stacklevel=2,
            )
        return _animate_competition_canvas_1d(
            trace, n_rounds, n_competitors, competitor_names,
            voters, title, theme, width, height,
            trail, trail_len_common, dim_names, overlays, path,
            compute_ic, ic_loss_config, ic_dist_config, ic_num_samples, ic_max_curves,
            compute_winset=compute_winset,
            payload_path=payload_path,
        )
    if n_dims != 2:
        raise ValueError(
            f"animate_competition_canvas supports 1D and 2D traces, "
            f"got n_dims={n_dims}."
        )

    def _is_euclidean_uniform(dc):
        type_ok = getattr(dc, "distance_type", "euclidean") == "euclidean"
        w = getattr(dc, "salience_weights", None) or [1.0, 1.0]
        return type_ok and len(w) >= 2 and len(set(w)) == 1

    if compute_voronoi:
        if not _is_euclidean_uniform(trace_dist_config):
            raise ValueError(
                "compute_voronoi=True requires the competition trace to have "
                "run under Euclidean (L2) distance with uniform salience, but "
                f"this trace ran under distance_type="
                f"{trace_dist_config.distance_type!r}, salience_weights="
                f"{trace_dist_config.salience_weights!r}. Voronoi candidate "
                "regions are only valid relative to the metric the "
                "competition actually used, so they cannot be drawn for this "
                "trace."
            )
        if not _is_euclidean_uniform(voronoi_dist_config):
            raise ValueError(
                "compute_voronoi=True requires Euclidean (L2) distance with uniform "
                "salience. Voronoi for non-Euclidean metrics is planned; use "
                "voronoi_dist_config=None or DistanceConfig() for Euclidean."
            )

    # Positions — mirrors R: list of (n_rounds + 1) matrices, last is final.
    positions = [trace.round_positions(r) for r in range(n_rounds)]
    positions.append(trace.final_positions())
    frame_names = [f"Round {r + 1}" for r in range(n_rounds)] + ["Final"]

    vote_shares = [trace.round_vote_shares(r).tolist() for r in range(n_rounds)]
    vote_shares.append(trace.final_vote_shares().tolist())

    # Voters
    voter_flat = np.asarray(voters if voters is not None else [], dtype=float).ravel()
    voters_x = voter_flat[0::2].tolist()
    voters_y = voter_flat[1::2].tolist()

    # Axis ranges
    all_x = voters_x + [float(p[c, 0]) for p in positions for c in range(n_competitors)]
    all_y = voters_y + [float(p[c, 1]) for p in positions for c in range(n_competitors)]
    xlim = _range_with_origin(np.array(all_x)) if all_x else [-1.0, 1.0]
    ylim = _range_with_origin(np.array(all_y)) if all_y else [-1.0, 1.0]

    trail_len = trail_len_common

    colors = scl_palette(theme, n_competitors, alpha=0.95)
    voter_color = _voter_point_color(theme)

    # ── Indifference-curve computation ─────────────────────────────────────────
    ic_data_payload = None
    ic_indices_payload = None
    if compute_ic:
        n_voters = len(voters_x)
        if n_voters == 0:
            raise ValueError("compute_ic=True requires voters to be provided.")
        if ic_loss_config is None:
            ic_loss_config = LossConfig(loss_type="linear", sensitivity=1.0)
        if ic_dist_config is None:
            ic_dist_config = DistanceConfig(salience_weights=[1.0, 1.0])

        # Identify seat holders per frame.
        n_frames = n_rounds + 1
        seat_idxs_per_frame = []
        for r in range(n_rounds):
            st = trace.round_seat_totals(r)
            seat_idxs_per_frame.append([int(i) for i in np.where(st > 0)[0]])
        final_ss = trace.final_seat_shares()
        seat_idxs_per_frame.append([int(i) for i in np.where(final_ss > 0)[0]])

        total_ics = sum(n_voters * len(s) for s in seat_idxs_per_frame)
        if total_ics > ic_max_curves:
            n_seats_max = max(len(s) for s in seat_idxs_per_frame)
            raise ValueError(
                f"compute_ic: total IC count ({total_ics}) exceeds ic_max_curves "
                f"({ic_max_curves}). Got n_voters={n_voters}, max seats per "
                f"frame={n_seats_max}, n_frames={n_frames}. Reduce the number of "
                f"voters, seats, or rounds, or increase ic_max_curves."
            )

        ic_data_payload = []
        ic_indices_payload = []
        for frame_i, pos_mat in enumerate(positions):
            seat_idxs = seat_idxs_per_frame[frame_i]
            frame_curves = []
            frame_cidxs = []
            for s in seat_idxs:
                seat_pos = [float(pos_mat[s, 0]), float(pos_mat[s, 1])]
                frame_cidxs.append(s)
                voter_curves = []
                for v in range(n_voters):
                    poly = ic_polygon_2d(
                        voters_x[v], voters_y[v],
                        seat_pos[0], seat_pos[1],
                        ic_loss_config, ic_dist_config,
                        ic_num_samples,
                    )
                    voter_curves.append(poly.ravel().tolist())
                frame_curves.append(voter_curves)
            ic_data_payload.append(frame_curves)
            ic_indices_payload.append(frame_cidxs)

    # ── WinSet computation ──────────────────────────────────────────────────────
    ws_data_payload = None
    if compute_winset:
        n_voters = len(voters_x)
        if n_voters == 0:
            raise ValueError("compute_winset=True requires voters to be provided.")
        if winset_dist_config is None:
            winset_dist_config = DistanceConfig(salience_weights=[1.0, 1.0])

        n_frames = n_rounds + 1
        seat_idxs_per_frame = []
        for r in range(n_rounds):
            st = trace.round_seat_totals(r)
            seat_idxs_per_frame.append([int(i) for i in np.where(st > 0)[0]])
        final_ss = trace.final_seat_shares()
        seat_idxs_per_frame.append([int(i) for i in np.where(final_ss > 0)[0]])

        total_winsets = sum(len(s) for s in seat_idxs_per_frame)
        if total_winsets > winset_max:
            n_seats_max = max(len(s) for s in seat_idxs_per_frame)
            raise ValueError(
                f"compute_winset: total WinSet count ({total_winsets}) exceeds "
                f"winset_max ({winset_max}). Got max seats per frame={n_seats_max}, "
                f"n_frames={n_frames}. Reduce the number of seats or rounds, or "
                f"increase winset_max."
            )

        # The time for one winset grows with the cube of the number of
        # voters, so the count of winsets alone does not bound the wait
        # (review finding S07b-003).
        est_seconds = _winset_seconds_estimate(total_winsets, n_voters)
        if est_seconds > winset_max_seconds:
            raise ValueError(
                f"animate_competition_canvas: compute_winset would build "
                f"{total_winsets} {'winset' if total_winsets == 1 else 'winsets'} "
                f"for {n_voters} voters, which is estimated to take about "
                f"{_duration_words(est_seconds)}, more than the limit "
                f"winset_max_seconds = {winset_max_seconds:g}. The time for "
                "one winset grows with the cube of the number of voters. Use "
                "fewer voters or fewer rounds, or raise winset_max_seconds to "
                "wait for it."
            )

        voter_ideals = np.column_stack([voters_x, voters_y]).astype(float)

        ws_data_payload = []
        for frame_i, pos_mat in enumerate(positions):
            seat_idxs = seat_idxs_per_frame[frame_i]
            frame_ws = []
            for s in seat_idxs:
                # One winset object per seat holder and frame: its emptiness
                # and its boundary are read from the same object. Asking the
                # library for the boundary twice built the whole winset twice
                # (review finding S07b-003).
                with winset_2d(
                    [float(pos_mat[s, 0]), float(pos_mat[s, 1])],
                    voter_ideals,
                    dist_config=winset_dist_config,
                    k=winset_k,
                    num_samples=winset_num_samples,
                ) as ws:
                    if ws.is_empty():
                        frame_ws.append(None)
                        continue
                    bnd = ws.boundary()
                xy = bnd["xy"]
                starts = [int(i) for i in bnd["path_starts"]]
                ends = starts[1:] + [int(xy.shape[0])]
                frame_ws.append({
                    "paths": [
                        xy[s_idx:e_idx].ravel().tolist()
                        for s_idx, e_idx in zip(starts, ends)
                    ],
                    "is_hole":        [int(h) for h in bnd["path_is_hole"]],
                    "competitor_idx": s,
                })
            ws_data_payload.append(frame_ws)

    # ── Voronoi (Euclidean) per frame ─────────────────────────────────────────
    voronoi_cells_payload = None
    if compute_voronoi:
        _VORONOI_ERR_BUF = 512
        bbox = [float(xlim[0]), float(ylim[0]), float(xlim[1]), float(ylim[1])]
        voronoi_cells_payload = []
        for frame_i, pos_mat in enumerate(positions):
            sites_xy = np.asarray(pos_mat, dtype=np.float64).ravel()
            n_sites = pos_mat.shape[0]
            heap = _ffi.new("SCS_VoronoiCellsHeap *")
            err = new_err_buf()
            rc = _lib.scs_voronoi_cells_2d_heap(
                _ffi.cast("double *", _ffi.from_buffer(sites_xy)), n_sites,
                bbox[0], bbox[1], bbox[2], bbox[3],
                heap, err, _VORONOI_ERR_BUF,
            )
            if rc != 0:
                _lib.scs_voronoi_cells_heap_destroy(heap)
                _check(rc, err)
            try:
                h = heap[0]
                n_cells = h.cell_start_len - 1 if h.cell_start_len > 0 else 0
                cell_starts = np.frombuffer(
                    _ffi.buffer(h.cell_start, (n_cells + 1) * 4), dtype=np.int32
                ).copy()
                if h.n_xy_pairs > 0 and h.xy != _ffi.NULL:
                    xy_flat = np.frombuffer(
                        _ffi.buffer(h.xy, h.n_xy_pairs * 2 * 8), dtype=np.float64
                    ).copy()
                else:
                    xy_flat = np.zeros(0, dtype=np.float64)
                frame_cells = []
                for c in range(n_cells):
                    start = int(cell_starts[c])
                    end = int(cell_starts[c + 1])
                    if start >= end:
                        frame_cells.append(None)
                        continue
                    path_xy = xy_flat[2 * start : 2 * end].tolist()
                    frame_cells.append({"paths": [path_xy], "competitor_idx": c})
                voronoi_cells_payload.append(frame_cells)
            finally:
                _lib.scs_voronoi_cells_heap_destroy(heap)

    # ── Seat-holder indices (unconditional, used by JS stats block) ────────────
    # 0-based competitor indices of seat holders per frame; minimal payload cost.
    seat_holder_indices = []
    for r in range(n_rounds):
        st = trace.round_seat_totals(r)
        seat_holder_indices.append([int(i) for i in np.where(st > 0)[0]])
    final_ss_all = trace.final_seat_shares()
    seat_holder_indices.append([int(i) for i in np.where(final_ss_all > 0)[0]])

    # JSON payload — identical structure to the R binding.
    payload = {
        "voters_x":          voters_x,
        "voters_y":          voters_y,
        "voter_color":       voter_color,
        "xlim":              xlim,
        "ylim":              ylim,
        "dim_names":         list(dim_names),
        "rounds":            frame_names,
        "positions":         [
            [[float(p[c, 0]), float(p[c, 1])] for c in range(n_competitors)]
            for p in positions
        ],
        "competitor_names":  list(competitor_names),
        "competitor_colors": list(colors),
        "vote_shares":       vote_shares,
        "trail":                trail,
        "trail_length":         trail_len,
        "title":                title,
        "seat_holder_indices":  seat_holder_indices,
    }
    # No static overlays: the key is left out, as in R and in the 1D payload.
    overlays_serialised = _serialise_overlays_static(overlays)
    if overlays_serialised is not None:
        payload["overlays_static"] = overlays_serialised
    overlays_frames = _build_overlays_frames(
        len(frame_names),
        ic_data=ic_data_payload,
        ic_indices=ic_indices_payload,
        winsets=ws_data_payload,
        candidate_regions=voronoi_cells_payload,
    )
    if overlays_frames is not None:
        payload["overlays_frames"] = overlays_frames

    if payload_path is not None:
        _save_scsview(payload, width, height, payload_path)

    html = _html_from_payload(payload, width, height)
    if path is not None:
        Path(path).write_text(html, encoding="utf-8")
    return html


def load_competition_canvas(path, width=None, height=None):
    """Load a competition canvas animation from a ``.scsview`` file.

    Reads a file written by :func:`animate_competition_canvas` (via the
    ``payload_path`` argument) or the R equivalent ``save_competition_canvas()``,
    and returns the self-contained HTML string — identical to what
    :func:`animate_competition_canvas` would return — without recomputing
    anything.

    Parameters
    ----------
    path:
        Path to a ``.scsview`` JSON file.
    width, height:
        Widget dimensions in pixels.  ``None`` uses the value stored in the
        file, or 900 by 800 when the file stores ``null`` (an R widget saved
        without an explicit size).

    Raises
    ------
    FileNotFoundError
        If ``path`` does not exist.
    ValueError
        If the file is not a version 2 ``.scsview`` file.  The file must have
        ``format`` ``"scsview"`` and ``version`` 2; a file with any other
        version, including the files written before version 2, is refused
        (build the animation again and save it).  A file that is not JSON,
        has no payload, lacks a list the player needs, or holds per-frame
        lists of different lengths is refused with a sentence that says what
        the file holds.

    Returns
    -------
    str
        Self-contained HTML string, ready to write to a ``.html`` file or
        display in a Jupyter notebook via ``IPython.display.HTML``.

    Examples
    --------
    >>> html = load_competition_canvas("run_200.scsview")
    >>> with open("run_200.html", "w") as f:
    ...     f.write(html)
    """
    p = Path(path)
    if not p.exists():
        raise FileNotFoundError(
            f"load_competition_canvas: file not found: {path}"
        )
    envelope = _read_scsview(
        path, check_width=width is None, check_height=height is None
    )
    payload = envelope["payload"]
    w = width  if width  is not None else envelope.get("width")  or 900
    h = height if height is not None else envelope.get("height") or 800
    return _html_from_payload(payload, w, h)


def layer_ic(
    fig,
    voters,
    sq,
    dist_config=None,
    color_by_voter=False,
    fill_color=None,
    line_color=None,
    line_width=1,
    palette="auto",
    voter_names=None,
    name="Indifference Curves",
    theme="dark2",
):
    """Add voter indifference curves to a canvas payload dict."""
    _assert_spatial_payload(fig)
    fn = "layer_ic"
    vx, vy = _flat_to_xy(plot_points_2d(voters, fn, "voters"))
    sqv = plot_point_2d(sq, fn, "sq")
    n_v = len(vx)
    if voter_names is not None:
        plot_names(voter_names, n_v, fn, "voter_names", "voters")

    pal_name = theme if palette == "auto" else palette

    if color_by_voter:
        line_colors = scl_palette(pal_name, n_v, alpha=0.70)
        fill_colors = (
            [fill_color] * n_v if fill_color is not None
            else scl_palette(pal_name, n_v, alpha=0.06)
        )
    else:
        lc = line_color if line_color is not None else _ic_uniform_line(theme)
        line_colors = [lc] * n_v
        fill_colors = [fill_color if fill_color is not None else "rgba(0,0,0,0)"] * n_v

    linear_loss = LossConfig(loss_type="linear")
    curves = list(fig["layers"].get("ic_curves") or [])

    for i in range(n_v):
        if dist_config is None:
            r = math.sqrt((vx[i] - sqv[0]) ** 2 + (vy[i] - sqv[1]) ** 2)
            cx, cy = _circle_pts(float(vx[i]), float(vy[i]), r)
            px, py = cx.tolist(), cy.tolist()
        else:
            poly = ic_polygon_2d(
                float(vx[i]), float(vy[i]),
                float(sqv[0]), float(sqv[1]),
                linear_loss, dist_config, 64,
            )
            px = poly[:, 0].tolist() + [float(poly[0, 0])]
            py = poly[:, 1].tolist() + [float(poly[0, 1])]
        flat = _poly_to_flat_xy(px, py)
        entry = {
            "xy": flat,
            "line": line_colors[i],
            "fill": fill_colors[i] if (color_by_voter or fill_color is not None) else None,
        }
        curves.append(entry)
    fig["layers"]["ic_curves"] = curves
    return fig


def layer_preferred_regions(
    fig,
    voters,
    sq,
    dist_config=None,
    color_by_voter=False,
    fill_color=None,
    line_color=None,
    palette="auto",
    voter_names=None,
    name="Preferred Region",
    theme="dark2",
):
    """Add voter preferred-to regions to a canvas payload dict."""
    _assert_spatial_payload(fig)
    fn = "layer_preferred_regions"
    vx, vy = _flat_to_xy(plot_points_2d(voters, fn, "voters"))
    sqv = plot_point_2d(sq, fn, "sq")
    n_v = len(vx)
    if voter_names is not None:
        plot_names(voter_names, n_v, fn, "voter_names", "voters")

    pal_name = theme if palette == "auto" else palette

    if color_by_voter:
        line_colors = scl_palette(pal_name, n_v, alpha=0.65)
        fill_colors = scl_palette(pal_name, n_v, alpha=0.10)
    else:
        fill_colors = [fill_color if fill_color is not None
                       else _preferred_uniform_fill(theme)] * n_v
        line_colors = [line_color if line_color is not None
                       else _preferred_uniform_line(theme)] * n_v

    linear_loss = LossConfig(loss_type="linear")
    regs = list(fig["layers"].get("preferred_regions") or [])

    for i in range(n_v):
        if dist_config is None:
            r = math.sqrt((vx[i] - sqv[0]) ** 2 + (vy[i] - sqv[1]) ** 2)
            cx, cy = _circle_pts(float(vx[i]), float(vy[i]), r)
            px, py = cx.tolist(), cy.tolist()
        else:
            poly = ic_polygon_2d(
                float(vx[i]), float(vy[i]),
                float(sqv[0]), float(sqv[1]),
                linear_loss, dist_config, 64,
            )
            px = poly[:, 0].tolist() + [float(poly[0, 0])]
            py = poly[:, 1].tolist() + [float(poly[0, 1])]
        flat = _poly_to_flat_xy(px, py)
        regs.append({"xy": flat, "fill": fill_colors[i], "line": line_colors[i]})
    fig["layers"]["preferred_regions"] = regs
    return fig


def layer_winset(
    fig,
    winset=None,
    fill_color=None,
    line_color=None,
    name="Winset",
    voters=None,
    sq=None,
    dist_config=None,
    theme="dark2",
):
    """Add a winset polygon layer to a canvas payload dict."""
    _assert_spatial_payload(fig)

    if winset is None:
        if voters is None or sq is None:
            raise ValueError(
                "layer_winset: provide either 'winset' (a Winset object) "
                "or both 'voters' and 'sq' to compute the winset automatically."
            )
        import socialchoicelab as scl
        winset = scl.winset_2d(
            plot_point_2d(sq, "layer_winset", "sq"),
            plot_points_2d(voters, "layer_winset", "voters"),
            dist_config=dist_config,
        )

    fill_c = fill_color if fill_color is not None else _layer_fill_color("winset", theme)
    line_c = line_color if line_color is not None else _layer_line_color("winset", theme)

    if winset.is_empty():
        return fig

    bnd = winset.boundary()
    xy = bnd["xy"]
    starts = bnd["path_starts"]
    is_hole = bnd["path_is_hole"]
    n_paths = len(starts)
    ends = list(starts[1:]) + [len(xy)]

    paths = list(fig["layers"].get("winset_paths") or [])
    hole_fill = "rgba(248,249,250,0.95)"

    for i in range(n_paths):
        fc_i = hole_fill if is_hole[i] else fill_c
        s, e = int(starts[i]), int(ends[i])
        px = list(xy[s:e, 0]) + [xy[s, 0]]
        py = list(xy[s:e, 1]) + [xy[s, 1]]
        flat = _poly_to_flat_xy(px, py)
        paths.append({"xy": flat, "fill": fc_i, "line": line_c})
    fig["layers"]["winset_paths"] = paths
    return fig


def layer_yolk(
    fig,
    center_x,
    center_y,
    radius,
    fill_color=None,
    line_color=None,
    name="Yolk",
    theme="dark2",
):
    """Add a yolk circle layer to a canvas payload dict."""
    _assert_spatial_payload(fig)
    fill_c = fill_color if fill_color is not None else _layer_fill_color("yolk", theme)
    line_c = line_color if line_color is not None else _layer_line_color("yolk", theme)
    fig["layers"]["yolk"] = {
        "cx": plot_number(center_x, "layer_yolk", "center_x"),
        "cy": plot_number(center_y, "layer_yolk", "center_y"),
        "r": plot_number(radius, "layer_yolk", "radius", at_least=0),
        "fill": fill_c,
        "line": line_c,
    }
    return fig


def layer_uncovered_set(
    fig,
    boundary_xy=None,
    fill_color=None,
    line_color=None,
    name="Uncovered Set",
    voters=None,
    grid_resolution=20,
    theme="dark2",
):
    """Add an uncovered set boundary layer to a canvas payload dict."""
    _assert_spatial_payload(fig)

    if boundary_xy is None:
        if voters is None:
            raise ValueError(
                "layer_uncovered_set: provide either 'boundary_xy' "
                "or 'voters' to compute the boundary automatically."
            )
        import socialchoicelab as scl
        boundary_xy = scl.uncovered_set_boundary_2d(
            plot_points_2d(voters, "layer_uncovered_set", "voters"),
            grid_resolution=int(grid_resolution),
        )

    fill_c = fill_color if fill_color is not None else _layer_fill_color("uncovered_set", theme)
    line_c = line_color if line_color is not None else _layer_line_color("uncovered_set", theme)

    bxy = plot_points_2d(
        boundary_xy, "layer_uncovered_set", "boundary_xy"
    ).reshape(-1, 2)
    if len(bxy) == 0:
        return fig
    px = list(bxy[:, 0]) + [bxy[0, 0]]
    py = list(bxy[:, 1]) + [bxy[0, 1]]
    fig["layers"]["uncovered_xy"] = {
        "xy": _poly_to_flat_xy(px, py),
        "fill": fill_c,
        "line": line_c,
    }
    return fig


def layer_convex_hull(
    fig,
    hull_xy,
    fill_color=None,
    line_color=None,
    name="Pareto Set",
    theme="dark2",
):
    """Add a Pareto set layer (convex hull of ideals for Euclidean preferences).

    The canvas labels this layer "Pareto Set". Payload key remains ``convex_hull_xy``.
    """
    _assert_spatial_payload(fig)
    fill_c = fill_color if fill_color is not None else _layer_fill_color("convex_hull", theme)
    line_c = line_color if line_color is not None else _layer_line_color("convex_hull", theme)

    hxy = plot_points_2d(hull_xy, "layer_convex_hull", "hull_xy").reshape(-1, 2)
    if len(hxy) == 0:
        return fig
    px = list(hxy[:, 0]) + [hxy[0, 0]]
    py = list(hxy[:, 1]) + [hxy[0, 1]]
    fig["layers"]["convex_hull_xy"] = {
        "xy": _poly_to_flat_xy(px, py),
        "fill": fill_c,
        "line": line_c,
    }
    return fig


def layer_centroid(fig, voters, color=None, name="Centroid", theme="dark2"):
    """Add a centroid marker to a canvas payload dict."""
    _assert_spatial_payload(fig)
    stroke = color or _centroid_overlay_color(theme)
    x, y = centroid_2d(plot_points_2d(voters, "layer_centroid", "voters"))
    fig["layers"]["centroid"] = [float(x), float(y)]
    fig["layers"]["centroid_stroke"] = stroke
    return fig


def layer_marginal_median(fig, voters, color=None, name="Marginal Median", theme="dark2"):
    """Add a marginal median marker to a canvas payload dict."""
    _assert_spatial_payload(fig)
    fill_c = color or _marginal_median_overlay_color(theme)
    stroke_c = _overlay_triangle_outline_color(theme)
    x, y = marginal_median_2d(
        plot_points_2d(voters, "layer_marginal_median", "voters")
    )
    fig["layers"]["marginal_median"] = [float(x), float(y)]
    fig["layers"]["marginal_median_fill"] = fill_c
    fig["layers"]["marginal_median_stroke"] = stroke_c
    return fig


def render_spatial_voting_html(fig, width=None, height=None) -> str:
    """Render a spatial voting canvas payload as a self-contained HTML string.

    This is the in-memory counterpart of :func:`save_plot`'s ``.html`` export:
    use it when the HTML needs to be embedded in a running process (e.g. a
    Shiny for Python app's UI) instead of written to a file.

    Parameters
    ----------
    fig:
        Canvas payload dict from :func:`plot_spatial_voting`.
    width, height:
        Widget dimensions in pixels. ``None`` uses the dimensions ``fig`` was
        created with.

    Returns
    -------
    str
        A complete, self-contained ``<!DOCTYPE html>`` document string.
    """
    _assert_spatial_payload(fig)
    fn = "render_spatial_voting_html"
    w = plot_size(width, fn, "width") if width is not None else int(fig.get("_width", 700))
    h = plot_size(height, fn, "height") if height is not None else int(fig.get("_height", 600))
    export = {k: v for k, v in fig.items() if not str(k).startswith("_")}
    return _html_from_spatial_payload(export, w, h)


def save_plot(fig, path, width=None, height=None):
    """Save a spatial voting canvas payload to a standalone HTML file."""
    _assert_spatial_payload(fig)
    ext = Path(path).suffix.lower()
    w = plot_size(width, "save_plot", "width") if width is not None else int(fig.get("_width", 700))
    h = plot_size(height, "save_plot", "height") if height is not None else int(fig.get("_height", 600))
    if ext == ".html":
        html = render_spatial_voting_html(fig, width=w, height=h)
        Path(path).write_text(html, encoding="utf-8")
    elif ext in {".png", ".svg", ".pdf", ".jpeg", ".jpg", ".webp"}:
        raise NotImplementedError(
            "PNG/SVG export is not yet supported for canvas plots; save as HTML "
            "and use the browser's print/screenshot tools."
        )
    else:
        raise ValueError(
            f"save_plot: unsupported file extension '{ext}'. Supported formats: .html."
        )
    return str(path)


# ---------------------------------------------------------------------------
# 3D utility surface plot
# ---------------------------------------------------------------------------

def _html_from_utility_surface_payload(payload: dict, width: int, height: int) -> str:
    """Build self-contained HTML for the 3D utility surface widget."""
    for p in (_THREE_JS_PATH, _UTILITY_SURFACE_JS_PATH):
        if not p.exists():
            raise FileNotFoundError(
                f"Utility surface JS missing: {p} "
                "(copy three.min.js and utility_surface_canvas.js from "
                "r/inst/htmlwidgets/ into the Python package directory)."
            )
    js_three   = _THREE_JS_PATH.read_text(encoding="utf-8")
    js_widget  = _UTILITY_SURFACE_JS_PATH.read_text(encoding="utf-8")
    json_payload = json.dumps(payload)
    title = str(payload.get("title") or "Utility Surface")
    w = str(int(width))
    h = str(int(height))
    return "\n".join([
        "<!DOCTYPE html>",
        "<html>",
        "<head>",
        '  <meta charset="utf-8">',
        '  <meta name="viewport" content="width=device-width, initial-scale=1">',
        "  <title>" + title + "</title>",
        "  <style>",
        "    * { box-sizing: border-box; margin: 0; padding: 0; }",
        "    body { background: #fff; }",
        '    #utility-surface { width: ' + w + 'px; height: ' + h + 'px; position:relative; }',
        "  </style>",
        "</head>",
        "<body>",
        '  <div id="utility-surface"></div>',
        "  <script>",
        _htmlwidgets_stub_script(),
        "  </script>",
        "  <script>",
        js_three,
        "  </script>",
        "  <script>",
        js_widget,
        "  </script>",
        "  <script>",
        "    HTMLWidgets._init(",
        '      document.getElementById("utility-surface"),',
        "      " + w + ", " + h + ",",
        "      " + json_payload,
        "    );",
        "  </script>",
        "</body>",
        "</html>",
    ])


def plot_utility_surface(
    ideal_x: float,
    ideal_y: float,
    dist_config=None,
    loss_config=None,
    xlim: tuple[float, float] = (-3.0, 3.0),
    ylim: tuple[float, float] = (-3.0, 3.0),
    resolution: int = 60,
    n_levels: int = 5,
    axis_labels: tuple[str, str] = ("Dimension 1", "Dimension 2"),
    title: str | None = None,
    width: int = 700,
    height: int = 580,
) -> dict:
    """Plot a voter's 3D utility surface over 2D policy space.

    Renders ``u(x, y)`` as an interactive 3D surface (Three.js / WebGL).
    The surface peaks at ``(ideal_x, ideal_y)`` and falls off according to
    ``loss_config`` and ``dist_config``.  Horizontal slices at fixed utility
    levels correspond to the 2D indifference curves from
    :func:`~socialchoicelab.level_set_polygon_2d` and
    :func:`~socialchoicelab.ic_polygon_2d`.

    Drag the plot with the mouse to rotate.

    Parameters
    ----------
    ideal_x, ideal_y:
        Voter ideal-point coordinates.
    dist_config:
        :class:`~socialchoicelab.DistanceConfig` (default: Euclidean).
    loss_config:
        :class:`~socialchoicelab.LossConfig` (default: quadratic).
    xlim, ylim:
        Policy-space extent as ``(min, max)`` pairs.  Default ``(-3, 3)``.
    resolution:
        Grid points per axis.  Higher → smoother surface.  Default ``60``.
    n_levels:
        Number of indifference rings drawn on the surface.  Default ``5``.
    axis_labels:
        Labels for the two policy dimensions.
    title:
        Optional plot title.
    width, height:
        Widget pixel dimensions.

    Returns
    -------
    dict
        Payload dict.  Pass to :func:`save_utility_surface` to write HTML.

    Examples
    --------
    >>> import socialchoicelab as scl
    >>> fig = scl.plot_utility_surface(1.0, 0.5)
    >>> scl.save_utility_surface(fig, "/tmp/utility.html")
    """
    from socialchoicelab._functions import calculate_distance, distance_to_utility
    from socialchoicelab._types import make_dist_config, make_loss_config

    if dist_config is None:
        dist_config = make_dist_config("euclidean")
    if loss_config is None:
        loss_config = make_loss_config("quadratic")

    xvals = [xlim[0] + (xlim[1] - xlim[0]) * i / (resolution - 1) for i in range(resolution)]
    yvals = [ylim[0] + (ylim[1] - ylim[0]) * j / (resolution - 1) for j in range(resolution)]

    ideal = np.array([ideal_x, ideal_y], dtype=np.float64)
    z: list[float] = []
    for xi in xvals:
        for yj in yvals:
            alt = np.array([xi, yj], dtype=np.float64)
            d = calculate_distance(ideal, alt, dist_config)
            z.append(float(distance_to_utility(d, loss_config)))

    min_u = min(z)
    max_u = max(z)
    u_range = max_u - min_u if max_u != min_u else 1.0
    level_values = [
        min_u + u_range * (k + 1) / (n_levels + 1)
        for k in range(n_levels)
    ]

    payload: dict = {
        "xvals":        xvals,
        "yvals":        yvals,
        "z":            z,
        "ideal_x":      float(ideal_x),
        "ideal_y":      float(ideal_y),
        "ideal_u":      float(max_u),
        "min_u":        float(min_u),
        "max_u":        float(max_u),
        "level_values": level_values,
        "axis_labels":  [str(axis_labels[0]), str(axis_labels[1]), "Utility"],
        "title":        title,
        "_width":       int(width),
        "_height":      int(height),
        "_type":        "utility_surface",
    }
    return payload


def save_utility_surface(fig: dict, path, width=None, height=None) -> str:
    """Save a utility surface payload to a standalone HTML file.

    Parameters
    ----------
    fig:
        Dict returned by :func:`plot_utility_surface`.
    path:
        Destination path.  Must end in ``.html``.
    width, height:
        Override pixel dimensions from ``fig``.

    Returns
    -------
    str
        Absolute path of the written file.
    """
    if fig.get("_type") != "utility_surface":
        raise ValueError(
            "save_utility_surface expects a dict returned by plot_utility_surface(), "
            f"got '_type'={fig.get('_type')!r}."
        )
    ext = Path(path).suffix.lower()
    if ext != ".html":
        raise ValueError(
            f"save_utility_surface: unsupported extension '{ext}'. Supported: .html."
        )
    w = int(width if width is not None else fig.get("_width", 700))
    h = int(height if height is not None else fig.get("_height", 580))
    export = {k: v for k, v in fig.items() if not str(k).startswith("_")}
    html = _html_from_utility_surface_payload(export, w, h)
    Path(path).write_text(html, encoding="utf-8")
    return str(Path(path).resolve())
