"""F20: one voter, one alternative and one level reach the browser as arrays.

R used to send a one-element vector as a bare value, which the browser code
does not draw. Python always sent lists; these tests hold Python to the same
shape as the R tests in test_plots.R, and run the browser-side guard
(ScsCanvasCore.asArray and arrayFields) under node.
"""

from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

import pytest

from socialchoicelab import plots

_CORE_JS = (
    Path(plots.__file__).resolve().parent / "scs_canvas_core.js"
)


def _browser_payload(fig) -> dict:
    return json.loads(json.dumps(fig))


def test_one_voter_reaches_the_browser_as_arrays():
    p = _browser_payload(plots.plot_spatial_voting([0.3, 0.4]))
    assert p["voters_x"] == [0.3]
    assert p["voters_y"] == [0.4]
    assert p["voter_names"] == ["V1"]


def test_one_alternative_name_reaches_the_browser_as_an_array():
    p = _browser_payload(
        plots.plot_spatial_voting([0.3, 0.4], [1, 2], show_labels=True)
    )
    assert p["alternative_names"] == ["Alt 1"]
    p2 = _browser_payload(
        plots.plot_spatial_voting(
            [0.3, 0.4], [1, 2], voter_names=["Ann"], alt_names=["Bill"]
        )
    )
    assert p2["voter_names"] == ["Ann"]
    assert p2["alternative_names"] == ["Bill"]


def test_no_voters_and_no_alternatives_send_empty_name_arrays():
    p = _browser_payload(plots.plot_spatial_voting([0, 0, 1, 0, 0.5, 1]))
    assert p["alternative_names"] == []
    assert len(p["voter_names"]) == 3
    p0 = _browser_payload(plots.plot_spatial_voting([], [1, 2]))
    assert p0["voter_names"] == []
    assert p0["voters_x"] == []
    assert p0["voters_y"] == []


def test_several_voters_are_still_arrays_of_numbers():
    p = _browser_payload(
        plots.plot_spatial_voting([0, 0, 1, 0, 0.5, 1], [1, 2, 3, 4])
    )
    assert p["voters_x"] == [0, 1, 0.5]
    assert p["voters_y"] == [0, 0, 1]
    assert p["alternative_names"] == ["Alt 1", "Alt 2"]


def test_one_utility_level_reaches_the_browser_as_an_array():
    p = _browser_payload(
        plots.plot_utility_surface(0, 0, n_levels=1, resolution=5)
    )
    assert isinstance(p["level_values"], list)
    assert len(p["level_values"]) == 1
    assert p["min_u"] < p["level_values"][0] < p["max_u"]


_NODE_SCRIPT = r"""
const vm = require("vm"), fs = require("fs");
const g = {};
vm.runInNewContext(fs.readFileSync(process.argv[1], "utf8"), { window: g });
const C = g.ScsCanvasCore;
const list = [1, 2];
const data = { voters_x: 0.3, voter_names: "V1", alternative_names: ["Alt 1"],
               voters_y: null, title: "kept" };
C.arrayFields(data, ["voters_x", "voters_y", "voter_names",
                     "alternative_names", "absent"]);
console.log(JSON.stringify({
  number: C.asArray(0.3),
  zero: C.asArray(0),
  text: C.asArray("Alt 1"),
  empty_text: C.asArray(""),
  list: C.asArray(list),
  same_list: C.asArray(list) === list,
  empty_list: C.asArray([]),
  null_value: C.asArray(null),
  missing: C.asArray(undefined),
  data: data
}));
"""


def test_browser_guard_turns_bare_values_into_arrays():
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
    assert out["number"] == [0.3]
    assert out["zero"] == [0]
    assert out["text"] == ["Alt 1"]
    assert out["empty_text"] == [""]
    assert out["list"] == [1, 2]
    assert out["same_list"] is True
    assert out["empty_list"] == []
    assert out["null_value"] == []
    assert out["missing"] == []
    assert out["data"] == {
        "voters_x": [0.3],
        "voters_y": [],
        "voter_names": ["V1"],
        "alternative_names": ["Alt 1"],
        "absent": [],
        "title": "kept",
    }
