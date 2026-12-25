"""Size limits and build speed of the competition animation (review package F23).

The R twin is ``test_competition_canvas_limits.R``; the sentences are the
same in both languages apart from how a language spells a value (None and
NA, 'x' and "x").
"""

from __future__ import annotations

import json
import shutil
import subprocess
import time
import warnings
from pathlib import Path

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab import plots as p

_FN = "animate_competition_canvas"
_CORE_JS = Path(p.__file__).resolve().parent / "scs_canvas_core.js"
_PLAYER_JS = Path(p.__file__).resolve().parent / "competition_canvas.js"


def _trace(positions, voters, max_rounds):
    return scl.competition_run(
        positions, ["sticker", "sticker"], voters,
        dist_config=scl.make_dist_config(),
        engine_config=scl.make_competition_engine_config(
            seat_count=1,
            seat_rule="plurality_top_k",
            max_rounds=max_rounds,
            step_config=scl.make_competition_step_config(
                kind="fixed", fixed_step_size=0.5
            ),
        ),
    )


def _voters(n):
    """n voters on a fixed pattern, with no random draw: x1, y1, x2, y2, ..."""
    out = []
    for i in range(n):
        out += [(i * 7) % n / n, (i * 11) % n / n]
    return out


_V5 = [0, 0, 1, 0, 0.5, 1, 0.2, 0.7, 0.9, 0.4]     # 5 voters
_V1D = [-1, -0.5, 0, 0.4, 1, 1.5, 2, 2.5, 3]       # 9 voters, 1D


def _payload(tmp_path, trace, **kwargs) -> dict:
    path = tmp_path / "a.scsview"
    p.animate_competition_canvas(trace, payload_path=str(path), **kwargs)
    return json.loads(path.read_text(encoding="utf-8"))["payload"]


def _msg(trace, **kwargs) -> str:
    try:
        p.animate_competition_canvas(trace, **kwargs)
    except ValueError as e:
        return str(e)
    return "NO ERROR"


# ---------------------------------------------------------------------------
# The time estimate
# ---------------------------------------------------------------------------

def test_the_winset_time_estimate_is_winsets_times_voters_cubed():
    est = p._winset_seconds_estimate
    assert est(1, 10) == pytest.approx(0.025)
    assert est(101, 61) == pytest.approx(101 * 61 ** 3 * 2.5e-5)
    assert est(0, 61) == 0
    # Twice the voters is eight times the time.
    assert est(7, 40) / est(7, 20) == pytest.approx(8)


@pytest.mark.parametrize("seconds, words", [
    (0.004, "0 seconds"),
    (1, "1 second"),
    (44.5, "45 seconds"),
    (89, "89 seconds"),
    (90, "2 minutes"),
    (573.1, "10 minutes"),
    (5399, "90 minutes"),
    (5400, "1.5 hours"),
    (86400, "24.0 hours"),
])
def test_a_duration_is_written_in_seconds_minutes_or_hours(seconds, words):
    assert p._duration_words(seconds) == words


# ---------------------------------------------------------------------------
# winset_max_seconds
# ---------------------------------------------------------------------------

def test_an_estimate_equal_to_the_limit_runs_and_one_above_is_refused():
    trace = _trace([0, 0, 2, 1], _V5, 2)     # 3 frames, 1 seat holder
    est = p._winset_seconds_estimate(3, 5)
    assert est == pytest.approx(0.009375)
    html = p.animate_competition_canvas(
        trace, voters=_V5, compute_winset=True, winset_max_seconds=est
    )
    assert "<!DOCTYPE html>" in html
    assert _msg(trace, voters=_V5, compute_winset=True,
                winset_max_seconds=0.009) == (
        "animate_competition_canvas: compute_winset would build 3 winsets for "
        "5 voters, which is estimated to take about 0 seconds, more than the "
        "limit winset_max_seconds = 0.009. The time for one winset grows with "
        "the cube of the number of voters. Use fewer voters or fewer rounds, "
        "or raise winset_max_seconds to wait for it."
    )
    # inf switches the check off; 0 refuses every winset.
    assert _msg(trace, voters=_V5, compute_winset=True,
                winset_max_seconds=float("inf")) == "NO ERROR"
    assert "winset_max_seconds = 0." in _msg(
        trace, voters=_V5, compute_winset=True, winset_max_seconds=0
    )


def test_61_voters_and_100_rounds_are_refused_at_once_by_the_default_limit():
    voters = _voters(61)
    trace = _trace([0.1, 0.1, 0.9, 0.8], voters, 100)
    started = time.perf_counter()
    msg = _msg(trace, voters=voters, compute_winset=True)
    elapsed = time.perf_counter() - started
    assert msg == (
        "animate_competition_canvas: compute_winset would build 101 winsets "
        "for 61 voters, which is estimated to take about 10 minutes, more than "
        "the limit winset_max_seconds = 120. The time for one winset grows "
        "with the cube of the number of voters. Use fewer voters or fewer "
        "rounds, or raise winset_max_seconds to wait for it."
    )
    # Building the 101 winsets takes about 10 minutes; the refusal builds none.
    assert elapsed < 5


def test_winset_max_seconds_is_not_asked_for_without_compute_winset():
    voters = _voters(61)
    trace = _trace([0.1, 0.1, 0.9, 0.8], voters, 100)
    assert _msg(trace, voters=voters) == "NO ERROR"


# ---------------------------------------------------------------------------
# The two count limits, at the boundary
# ---------------------------------------------------------------------------

def test_ic_max_curves_equal_to_the_need_runs_and_one_below_is_refused():
    trace = _trace([0, 0, 2, 1], _V5, 2)     # 5 voters x 3 frames = 15
    assert _msg(trace, voters=_V5, compute_ic=True,
                ic_max_curves=15) == "NO ERROR"
    assert "total IC count (15) exceeds ic_max_curves (14)" in _msg(
        trace, voters=_V5, compute_ic=True, ic_max_curves=14
    )
    assert "exceeds ic_max_curves (0)" in _msg(
        trace, voters=_V5, compute_ic=True, ic_max_curves=0
    )


def test_winset_max_equal_to_the_need_runs_and_one_below_is_refused():
    trace = _trace([0, 0, 2, 1], _V5, 2)     # 3 winsets
    assert _msg(trace, voters=_V5, compute_winset=True,
                winset_max=3) == "NO ERROR"
    assert "total WinSet count (3) exceeds winset_max (2)" in _msg(
        trace, voters=_V5, compute_winset=True, winset_max=2
    )


# ---------------------------------------------------------------------------
# Size settings that are not a usable number
# ---------------------------------------------------------------------------

def _whole(arg, shown, lo):
    return (f"{_FN}: {arg} is {shown}, but it must be a single whole number "
            f"from {lo} to 2147483647.")


def _seconds(shown):
    return (f"{_FN}: winset_max_seconds is {shown}, but it must be a single "
            "number of at least 0.")


@pytest.mark.parametrize("kwargs, sentence", [
    ({"ic_max_curves": 2.5}, _whole("ic_max_curves", "2.5", 0)),
    ({"ic_max_curves": -1}, _whole("ic_max_curves", "-1", 0)),
    ({"ic_max_curves": None}, _whole("ic_max_curves", "None", 0)),
    ({"ic_max_curves": "many"}, _whole("ic_max_curves", "'many'", 0)),
    ({"winset_max": 2.5}, _whole("winset_max", "2.5", 0)),
    ({"winset_max": None}, _whole("winset_max", "None", 0)),
    ({"ic_num_samples": 2}, _whole("ic_num_samples", "2", 3)),
    ({"winset_num_samples": 3}, _whole("winset_num_samples", "3", 4)),
    ({"winset_num_samples": 8.5}, _whole("winset_num_samples", "8.5", 4)),
    ({"winset_max_seconds": -1}, _seconds("-1")),
    ({"winset_max_seconds": None}, _seconds("None")),
    ({"winset_max_seconds": "long"}, _seconds("'long'")),
    ({"winset_max_seconds": [1, 2]}, _seconds("[1, 2]")),
    ({"winset_max_seconds": float("nan")}, _seconds("nan")),
    ({"winset_max_seconds": True}, _seconds("True")),
])
def test_a_size_setting_that_is_not_a_usable_number_is_refused(kwargs, sentence):
    trace = _trace([0, 0, 2, 1], _V5, 2)
    assert _msg(trace, voters=_V5, **kwargs) == sentence


def test_size_settings_are_checked_in_a_1d_run_too():
    trace = _trace([0, 2], _V1D, 2)
    assert _msg(trace, voters=_V1D, winset_max=2.5) == _whole(
        "winset_max", "2.5", 0
    )


# ---------------------------------------------------------------------------
# winset_k
# ---------------------------------------------------------------------------

def _rings(payload):
    return [
        [[poly["ring"] for poly in entry["polygons"]]
         for entry in frame.get("winsets", [])]
        for frame in payload.get("overlays_frames", [])
    ]


def test_winset_k_changes_the_2d_winsets(tmp_path):
    trace = _trace([0, 0, 2, 1], _V5, 2)

    def build(k):
        return _payload(tmp_path, trace, voters=_V5, compute_winset=True,
                        winset_k=k)

    simple = _rings(build("simple"))
    three = _rings(build(3))       # a simple majority of 5 voters is 3
    four = _rings(build(4))
    assert len(simple[0]) > 0
    assert three == simple
    assert four != simple
    # The animation draws what winset_2d() gives for the same k. The seat
    # holder is a sticker at (0, 0) in every frame.
    seat = trace.round_positions(0)[0]
    ws4 = scl.winset_2d(seat, _V5, k=4, num_samples=64)
    assert not ws4.is_empty()
    assert sum(len(r) for r in four[0][0]) == ws4.boundary()["xy"].shape[0]
    # One voter sits on the seat holder, so no point is preferred by all
    # five: the winset is empty in every frame and no overlay is sent.
    assert scl.winset_2d(seat, _V5, k=5).is_empty()
    assert "overlays_frames" not in build(5)


def test_a_1d_animation_refuses_a_winset_k_other_than_simple(tmp_path):
    trace = _trace([0, 2], _V1D, 2)
    assert _msg(trace, voters=_V1D, compute_winset=True, winset_k=7) == (
        "animate_competition_canvas: winset_k is 7, but a 1D animation "
        "computes the winset for a simple majority only. Use winset_k = "
        '"simple", or leave winset_k out.'
    )
    payload = _payload(tmp_path, trace, voters=_V1D, compute_winset=True,
                       winset_k="simple")
    assert len(payload["winset_intervals_1d"]) == 3
    # Without compute_winset, winset_k is not used and is not refused.
    assert _msg(trace, voters=_V1D, winset_k=7) == "NO ERROR"


def test_the_size_limits_do_not_apply_to_a_1d_animation(tmp_path):
    trace = _trace([0, 2], _V1D, 2)
    payload = _payload(
        tmp_path, trace, voters=_V1D, compute_ic=True, compute_winset=True,
        ic_max_curves=0, winset_max=0, winset_max_seconds=0,
    )
    assert len(payload["indifference_curves"]) == 3
    assert len(payload["winset_intervals_1d"]) == 3


def test_compute_voronoi_on_a_1d_trace_gives_a_warning_and_is_skipped(tmp_path):
    trace = _trace([0, 2], _V1D, 2)
    with pytest.warns(UserWarning) as caught:
        payload = _payload(tmp_path, trace, voters=_V1D, compute_voronoi=True)
    assert [str(w.message) for w in caught] == [
        "animate_competition_canvas: compute_voronoi is not supported for 1D "
        "traces and was skipped."
    ]
    assert "overlays_frames" not in payload
    with warnings.catch_warnings():
        warnings.simplefilter("error")
        p.animate_competition_canvas(trace, voters=_V1D)


# ---------------------------------------------------------------------------
# Each winset is built once
# ---------------------------------------------------------------------------

class _CountingLib:
    """Stands in for the library and counts the calls of some functions."""

    def __init__(self, lib, names):
        self._lib = lib
        self.calls = {name: 0 for name in names}

    def __getattr__(self, name):
        attr = getattr(self._lib, name)
        if name in self.calls:
            def counted(*args):
                self.calls[name] += 1
                return attr(*args)
            return counted
        return attr


def test_the_animation_builds_one_winset_per_seat_holder_and_frame(monkeypatch):
    import socialchoicelab._winset as w

    trace = _trace([0, 0, 2, 1], _V5, 4)     # 5 frames, 1 seat holder
    counting = _CountingLib(w._lib, [
        "scs_winset_2d", "scs_winset_2d_export_boundary",
        "scs_winset_sample_boundary_2d", "scs_winset_destroy",
    ])
    monkeypatch.setattr(w, "_lib", counting)
    monkeypatch.setattr(p, "_lib", counting)
    p.animate_competition_canvas(trace, voters=_V5, compute_winset=True)
    assert counting.calls == {
        "scs_winset_2d": 5,
        "scs_winset_2d_export_boundary": 0,
        "scs_winset_sample_boundary_2d": 5,
        "scs_winset_destroy": 5,
    }


# ---------------------------------------------------------------------------
# Browser code: the heatmap grid
# ---------------------------------------------------------------------------

def test_the_player_draws_the_heatmap_from_the_shared_grid():
    text = _PLAYER_JS.read_text(encoding="utf-8")
    assert text.count("ScsCanvasCore.voterDensityGrid(") == 1
    # The loop over every voter for every cell is gone from the player.
    assert "Math.exp(" not in text.split("computeHeatmap = function")[1].split(
        "prototype.")[0]


# The file is run as a plain function, not in a vm sandbox: a sandbox runs
# the loops about 30 times slower and would hide the real speed.
_NODE_SCRIPT = r"""
const fs = require("fs");
const g = {};
(new Function("window", fs.readFileSync(process.argv[1], "utf8")))(g);
const C = g.ScsCanvasCore;
function exact(vx, vy, xlim, ylim, res, h) {
  const out = new Float64Array(res * res);
  const xr = xlim[1] - xlim[0], yr = ylim[1] - ylim[0];
  for (let py = 0; py < res; py++) {
    for (let px = 0; px < res; px++) {
      const yd = ylim[0] + (1 - (py + 0.5) / res) * yr;
      const xd = xlim[0] + (px + 0.5) / res * xr;
      let d = 0;
      for (let i = 0; i < vx.length; i++) {
        const dx = xd - vx[i], dy = yd - vy[i];
        d += Math.exp(-(dx * dx + dy * dy) / (2 * h * h));
      }
      out[py * res + px] = d;
    }
  }
  return out;
}
function worst(a, b) {
  let ma = 0, mb = 0, w = 0;
  for (let i = 0; i < a.length; i++) {
    ma = Math.max(ma, a[i]); mb = Math.max(mb, b[i]);
  }
  for (let i = 0; i < a.length; i++) {
    w = Math.max(w, Math.abs(a[i] / ma - b[i] / mb));
  }
  return w;
}
// Voters on a fixed pattern inside the limits.
function voters(n) {
  const vx = [], vy = [];
  for (let i = 0; i < n; i++) {
    vx.push(-1.5 + 3 * ((i * 7) % n) / n);
    vy.push(-1 + 2.5 * ((i * 11) % n) / n);
  }
  return [vx, vy];
}
const xlim = [-2, 2.4], ylim = [-1.5, 2], res = 160, h = 0.14 * 4.4;
const out = { diffs: [] };
for (const n of [1, 3, 50, 1000]) {
  const [vx, vy] = voters(n);
  out.diffs.push(worst(C.voterDensityGrid(vx, vy, xlim, ylim, res, h),
                       exact(vx, vy, xlim, ylim, res, h)));
}
// Rows run from the top: a voter near the top right is brightest there.
const corner = C.voterDensityGrid([0.9], [0.9], [0, 1], [0, 1], 4, 0.1);
out.corner_peak = Array.from(corner).indexOf(Math.max(...corner));
// One cell: the whole weight of every voter is in it.
out.one_cell = Array.from(C.voterDensityGrid([5, 0.5], [5, 0.5], [0, 1],
                                             [0, 1], 1, 1));
out.no_voters = Array.from(C.voterDensityGrid([], [], [0, 1], [0, 1], 2, 1));
out.bad_voter = Array.from(C.voterDensityGrid([NaN, 0.5], [0.5, null],
                                              [0, 1], [0, 1], 2, 1));
out.flat_axis = Array.from(C.voterDensityGrid([1], [1], [1, 1], [0, 1], 2, 1));
const [bx, by] = voters(50000);
C.voterDensityGrid(bx, by, xlim, ylim, res, h);
const t = Date.now();
const big = C.voterDensityGrid(bx, by, xlim, ylim, res, h);
out.big_ms = Date.now() - t;
out.big_length = big.length;
console.log(JSON.stringify(out));
"""


def test_the_heatmap_grid_matches_the_exact_sum_and_is_fast():
    node = shutil.which("node")
    if node is None:
        pytest.skip(
            "node is not installed, so the heatmap grid in "
            "scs_canvas_core.js was not run"
        )
    run = subprocess.run(
        [node, "-e", _NODE_SCRIPT, str(_CORE_JS)],
        capture_output=True, text=True, check=True, timeout=120,
    )
    out = json.loads(run.stdout)
    # The picture is drawn in 55 steps of opacity, so a difference of 0.001
    # of the largest value cannot be seen.
    assert max(out["diffs"]) < 1e-3
    assert out["corner_peak"] == 3          # top row, right-hand cell
    assert out["one_cell"] == [2]
    assert out["no_voters"] == [0, 0, 0, 0]
    assert out["bad_voter"] == [0, 0, 0, 0]
    assert out["flat_axis"] == [0, 0, 0, 0]
    assert out["big_length"] == 160 * 160
    # 50,000 voters took about 10 s as a sum over every voter for every
    # cell; the grid takes about 0.02 s.
    assert out["big_ms"] < 1000
