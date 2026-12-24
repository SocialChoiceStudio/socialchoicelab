"""The plot functions refuse bad input (review package F21).

``plot_bad_inputs.tsv`` is one table of bad inputs for the plot functions.
The same file is kept in ``r/tests/testthat/``, and the R test
``test_plot_bad_inputs.R`` reads its copy. Each row holds the call in R and
in Python and the sentence each language must give. The two sentences differ
only in how a language spells a value (``c(2, -2)`` and ``[2, -2]``, ``NaN``
and ``nan``).
"""

from __future__ import annotations

import csv
import json
import shutil
import subprocess
from pathlib import Path

import numpy as np
import pytest

import socialchoicelab as scl
from socialchoicelab import plots as p

_HERE = Path(__file__).resolve().parent
_TABLE = _HERE / "plot_bad_inputs.tsv"
_R_TABLE = _HERE.parents[1] / "r" / "tests" / "testthat" / "plot_bad_inputs.tsv"
_CORE_JS = Path(p.__file__).resolve().parent / "scs_canvas_core.js"

nan, inf = float("nan"), float("inf")
v = [0, 0, 1, 0, 0.5, 1]
sq = [0.1, 0.1]


def fig():
    return p.plot_spatial_voting(v)


def _engine():
    return scl.make_competition_engine_config(
        seat_count=1,
        seat_rule="plurality_top_k",
        max_rounds=2,
        step_config=scl.make_competition_step_config(
            kind="fixed", fixed_step_size=0.5
        ),
    )


def _trace_1d():
    return scl.competition_run(
        [0, 2], ["sticker", "sticker"], [-1, 0.5, 1],
        dist_config=scl.make_dist_config(), engine_config=_engine(),
    )


def _trace_2d():
    return scl.competition_run(
        [0, 0, 2, 1], ["sticker", "sticker"], v,
        dist_config=scl.make_dist_config(), engine_config=_engine(),
    )


def _rows():
    with open(_TABLE, newline="", encoding="utf-8") as fh:
        return list(csv.DictReader(fh, delimiter="\t", quoting=csv.QUOTE_NONE))


def test_the_two_copies_of_the_table_are_equal():
    if not _R_TABLE.exists():
        pytest.skip("the R package folder is not present")
    assert _TABLE.read_bytes() == _R_TABLE.read_bytes()


def test_the_table_has_every_row():
    rows = _rows()
    assert len(rows) > 50
    assert len({r["id"] for r in rows}) == len(rows)


@pytest.mark.parametrize("row", _rows(), ids=lambda r: r["id"])
def test_bad_input_is_refused_with_its_sentence(row, tmp_path):
    names = {
        "p": p, "scl": scl, "np": np, "nan": nan, "inf": inf, "v": v,
        "sq": sq, "fig": fig, "tmp_html": str(tmp_path / "x.html"),
        "tr1": _trace_1d(), "tr2": _trace_2d(),
    }
    with pytest.raises((ValueError, TypeError)) as err:
        eval(row["python"], names)
    assert str(err.value) == row["message_python"]


def _payload(f) -> dict:
    return json.loads(json.dumps(f))


def test_a_matrix_of_voters_is_read_by_rows_in_every_plot_function():
    m = np.array(v, dtype=float).reshape(-1, 2)
    assert _payload(p.plot_spatial_voting(m)) == _payload(p.plot_spatial_voting(v))
    assert _payload(p.plot_spatial_voting(v, m)) == _payload(p.plot_spatial_voting(v, v))
    assert _payload(p.layer_ic(fig(), m, sq)) == _payload(p.layer_ic(fig(), v, sq))
    assert _payload(p.layer_preferred_regions(fig(), m, sq)) == _payload(
        p.layer_preferred_regions(fig(), v, sq)
    )
    assert _payload(p.layer_winset(fig(), voters=m, sq=sq)) == _payload(
        p.layer_winset(fig(), voters=v, sq=sq)
    )
    assert _payload(p.layer_centroid(fig(), m)) == _payload(p.layer_centroid(fig(), v))
    assert _payload(p.layer_marginal_median(fig(), m)) == _payload(
        p.layer_marginal_median(fig(), v)
    )
    tr2 = _trace_2d()
    assert p.animate_competition_canvas(tr2, voters=m) == p.animate_competition_canvas(
        tr2, voters=v
    )


def test_the_first_voter_of_a_matrix_is_its_first_row():
    m = np.array([[0.1, 0.2], [0.3, 0.4], [0.5, 0.6]])
    f = p.plot_spatial_voting(m)
    assert f["voters_x"] == [0.1, 0.3, 0.5]
    assert f["voters_y"] == [0.2, 0.4, 0.6]


def test_good_input_that_sits_next_to_a_refused_one_is_still_drawn():
    # No voters, but alternatives: allowed.
    f = p.plot_spatial_voting([], [1, 2])
    assert f["voters_x"] == []
    assert f["alternatives"] == [1, 2]
    # No points at all, but both limits: allowed.
    f = p.plot_spatial_voting([], xlim=[-1, 1], ylim=[-2, 2])
    assert f["xlim"] == [-1, 1]
    assert f["ylim"] == [-2, 2]
    # No title is null in the page, as in R, not the word "None".
    assert p.plot_spatial_voting(v, title=None)["title"] is None
    # A radius of 0 and an empty palette.
    assert p.layer_yolk(fig(), 0, 0, 0)["layers"]["yolk"]["r"] == 0
    assert p.scl_palette("dark2", 0) == []
    assert len(p.scl_palette("dark2", 2, alpha=0)) == 2
    # The hull as the package returns it, and an empty hull.
    assert "convex_hull_xy" in p.layer_convex_hull(fig(), scl.convex_hull_2d(v))["layers"]
    assert "convex_hull_xy" not in p.layer_convex_hull(fig(), np.empty((0, 2)))["layers"]
    # The animation without voters, and with 1D voters.
    assert isinstance(p.animate_competition_canvas(_trace_2d()), str)
    assert isinstance(
        p.animate_competition_canvas(_trace_1d(), voters=[-1, 0.5, 1]), str
    )


_NODE_SCRIPT = r"""
const vm = require("vm"), fs = require("fs");
const g = {};
vm.runInNewContext(fs.readFileSync(process.argv[1], "utf8"), { window: g });
const C = g.ScsCanvasCore;
const data = {
  voters_x: [0, null, 1, 2, 3], voters_y: [0, 1, NaN, 2, Infinity],
  voter_names: ["V1", "V2", "V3", "V4", "V5"],
  alternatives: [1, 2, null, 4, 5, 6], alternative_names: ["A", "B", "C"],
  sq: [1, null], title: "kept"
};
C.dropNonFinitePoints(data);
const good = C.dropNonFinitePoints({
  voters_x: [0.5], voters_y: [0.25], voter_names: ["V1"],
  alternatives: [1, 2], alternative_names: ["A"], sq: [0, 0]
});
const bare = C.dropNonFinitePoints({
  voters_x: [], voters_y: [], voter_names: [], alternative_names: []
});
console.log(JSON.stringify({
  finite: [0, -1.5, 1e300].map(C.isFiniteNumber),
  not_finite: [null, undefined, NaN, Infinity, -Infinity, "1", [1], true]
    .map(C.isFiniteNumber),
  data: data, good: good, bare: bare
}));
"""


def test_browser_guard_leaves_out_points_that_cannot_be_drawn():
    node = shutil.which("node")
    if node is None:
        pytest.skip(
            "node is not installed, so the browser-side guard in "
            "scs_canvas_core.js was not run"
        )
    run = subprocess.run(
        [node, "-e", _NODE_SCRIPT, str(_CORE_JS)],
        capture_output=True, text=True, check=True, timeout=60,
    )
    out = json.loads(run.stdout)
    assert out["finite"] == [True, True, True]
    assert out["not_finite"] == [False] * 8
    assert out["data"] == {
        "voters_x": [0, 2],
        "voters_y": [0, 2],
        "voter_names": ["V1", "V4"],
        "alternatives": [1, 2, 5, 6],
        "alternative_names": ["A", "C"],
        "sq": None,
        "title": "kept",
    }
    assert out["good"] == {
        "voters_x": [0.5], "voters_y": [0.25], "voter_names": ["V1"],
        "alternatives": [1, 2], "alternative_names": ["A"], "sq": [0, 0],
    }
    assert out["bare"] == {
        "voters_x": [], "voters_y": [], "voter_names": [],
        "alternatives": [], "alternative_names": [], "sq": None,
    }
