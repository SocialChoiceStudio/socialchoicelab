"""Saved competition canvas files load in R and Python (review package F22).

Three things are held here, each with a twin in the R test
``test_competition_canvas_files.R``:

* ``canvas_files/`` holds ``.scsview`` files written by R (``r_*.scsview``)
  and by Python (``python_*.scsview``) for four cases. The same folder is
  kept in ``r/tests/testthat/``. Python loads the files R wrote and R loads
  the files Python wrote, and each compares the loaded data with the data it
  builds itself (numbers to a relative tolerance of 1e-12, everything else
  exactly). To rebuild the files after a change to the layout,
  run ``write_canvas_files()`` here and ``.cf_write_files()`` in the R test,
  and copy the folder so that the two copies are equal.
* ``canvas_bad_files.tsv`` is one table of files the loader refuses, with
  the sentence both languages must give. ``{path}`` stands for the path of
  the file and ``EMPTY`` for a file with no text.
* The two browser functions that F22 added to ``scs_canvas_core.js`` are run
  under node.
"""

from __future__ import annotations

import csv
import json
import math
import shutil
import subprocess
from pathlib import Path

import pytest

import socialchoicelab as scl
from socialchoicelab import plots as p

_HERE = Path(__file__).resolve().parent
_FILES = _HERE / "canvas_files"
_R_TESTS = _HERE.parents[1] / "r" / "tests" / "testthat"
_TABLE = _HERE / "canvas_bad_files.tsv"
_CORE_JS = Path(p.__file__).resolve().parent / "scs_canvas_core.js"
_PLAYER_JS = Path(p.__file__).resolve().parent / "competition_canvas.js"
_R_WIDGETS = _HERE.parents[1] / "r" / "inst" / "htmlwidgets"

_V1 = [-1, 0, 1]
_V2 = [0, 0, 1, 0, 0.5, 1]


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


def _write_1d_empty_winset(path):
    # The seat holder sits on the median voter, so the winset is empty.
    return p.animate_competition_canvas(
        _trace([0, 2], _V1, 2), voters=_V1, compute_winset=True,
        payload_path=path,
    )


def _write_2d_overlays(path):
    return p.animate_competition_canvas(
        _trace([0, 0, 2, 1], _V2, 2), voters=_V2, width=800, height=600,
        overlays={
            "centroid": scl.centroid_2d(_V2),
            "pareto_set": scl.convex_hull_2d(_V2),
        },
        compute_ic=True, compute_winset=True, payload_path=path,
    )


def _write_2d_plain(path):
    return p.animate_competition_canvas(
        _trace([0, 0, 2, 1], _V2, 2), voters=_V2, payload_path=path,
    )


def _write_2d_zero_rounds(path):
    return p.animate_competition_canvas(
        _trace([0, 0, 2, 1], _V2, 0), voters=_V2, payload_path=path,
    )


_CASES = {
    "1d_empty_winset": _write_1d_empty_winset,
    "2d_overlays": _write_2d_overlays,
    "2d_plain": _write_2d_plain,
    "2d_zero_rounds": _write_2d_zero_rounds,
}


def write_canvas_files(directory=_FILES):
    """Rebuild the Python-written files. Not run by the tests."""
    for case, write in _CASES.items():
        write(str(Path(directory) / f"python_{case}.scsview"))


def _envelope(path) -> dict:
    return json.loads(Path(path).read_text(encoding="utf-8"))


def _same(a, b) -> bool:
    """Whether two JSON values are the same, with numbers compared to 1e-12.

    The stored files were written on macOS. Curve points come from sin() and
    cos(), whose last digit differs between Linux and macOS. Keys, text,
    lengths, None and booleans are compared exactly.
    """
    if isinstance(a, bool) or isinstance(b, bool):
        return a is b
    if isinstance(a, (int, float)) and isinstance(b, (int, float)):
        return math.isclose(a, b, rel_tol=1e-12, abs_tol=1e-12)
    if isinstance(a, dict) and isinstance(b, dict):
        return a.keys() == b.keys() and all(_same(a[k], b[k]) for k in a)
    if isinstance(a, list) and isinstance(b, list):
        return len(a) == len(b) and all(_same(x, y) for x, y in zip(a, b))
    return type(a) is type(b) and a == b


def _built(case, tmp_path) -> dict:
    path = tmp_path / f"{case}.scsview"
    _CASES[case](str(path))
    return _envelope(path)


def test_same_compares_numbers_closely_and_the_rest_exactly():
    assert _same({"a": [1.2905694150420945, None]},
                 {"a": [1.2905694150420948, None]})
    assert not _same([1.0], [1.000001])
    assert not _same([1.0], [1.0, 1.0])
    assert not _same({"a": 1}, {"b": 1})
    assert not _same("1", 1)
    assert not _same(True, 1)
    assert not _same(None, 0)


# ---------------------------------------------------------------------------
# Files written by the other language
# ---------------------------------------------------------------------------

@pytest.mark.parametrize("case", sorted(_CASES))
def test_python_loads_the_file_r_wrote(case, tmp_path):
    r_file = _FILES / f"r_{case}.scsview"
    html = p.load_competition_canvas(str(r_file))
    assert "<!DOCTYPE html>" in html
    loaded = p._read_scsview(str(r_file), True, True)["payload"]
    assert _same(loaded, _built(case, tmp_path)["payload"])


@pytest.mark.parametrize("case", sorted(_CASES))
def test_python_still_writes_the_stored_file(case, tmp_path):
    stored = _envelope(_FILES / f"python_{case}.scsview")
    built = _built(case, tmp_path)
    assert _same(built["payload"], stored["payload"])
    for field in ("format", "version", "width", "height"):
        assert built[field] == stored[field]


def test_the_two_copies_of_the_stored_files_are_equal():
    r_copy = _R_TESTS / "canvas_files"
    if not r_copy.is_dir():
        pytest.skip("the R test folder is not next to the Python tests")
    names = sorted(f.name for f in _FILES.glob("*.scsview"))
    assert names == sorted(f.name for f in r_copy.glob("*.scsview"))
    assert len(names) == 2 * len(_CASES)
    for name in names:
        assert (_FILES / name).read_bytes() == (r_copy / name).read_bytes()


def test_stored_files_are_strict_json():
    def refuse(name):
        raise ValueError(name)

    for f in _FILES.glob("*.scsview"):
        env = json.loads(f.read_text(encoding="utf-8"), parse_constant=refuse)
        assert env["format"] == "scsview"
        assert env["version"] == 2
        assert not isinstance(env["version"], str)


def test_r_file_saved_at_the_default_size_stores_null_and_loads():
    env = _envelope(_FILES / "r_1d_empty_winset.scsview")
    assert env["width"] is None and env["height"] is None
    html = p.load_competition_canvas(str(_FILES / "r_1d_empty_winset.scsview"))
    assert "width: 900px; height: 800px;" in html


# ---------------------------------------------------------------------------
# The data itself
# ---------------------------------------------------------------------------

def _page_payload(html: str) -> dict:
    tail = html.split("HTMLWidgets._init(")[-1]
    start = tail.index("{")
    end = tail.rindex(");")
    return json.loads(tail[start:end])


def test_empty_1d_winset_is_null_in_the_file_and_in_the_page(tmp_path):
    path = tmp_path / "w.scsview"
    html = _write_1d_empty_winset(str(path))
    text = path.read_text(encoding="utf-8")
    assert "NaN" not in text
    frames = _envelope(path)["payload"]["winset_intervals_1d"]
    assert len(frames) == 3
    for frame in frames:
        assert frame == [{"lo": None, "hi": None, "competitor_idx": 0}]
    page = _page_payload(html)
    assert page["winset_intervals_1d"] == frames


def test_a_1d_winset_that_is_not_empty_keeps_its_numbers(tmp_path):
    path = tmp_path / "w.scsview"
    p.animate_competition_canvas(
        _trace([0.5, 2], _V1, 1), voters=_V1, compute_winset=True,
        payload_path=str(path),
    )
    entry = _envelope(path)["payload"]["winset_intervals_1d"][0][0]
    assert entry["lo"] == pytest.approx(-0.5)
    assert entry["hi"] == pytest.approx(0.5)


@pytest.mark.parametrize("max_rounds, labels", [
    (0, ["Final"]),
    (1, ["Round 1", "Final"]),
    (2, ["Round 1", "Round 2", "Final"]),
])
def test_frame_labels_match_the_frames(max_rounds, labels, tmp_path):
    for positions, voters in (([0, 2], _V1), ([0, 0, 2, 1], _V2)):
        path = tmp_path / "z.scsview"
        p.animate_competition_canvas(
            _trace(positions, voters, max_rounds), voters=voters,
            payload_path=str(path),
        )
        payload = _envelope(path)["payload"]
        assert payload["rounds"] == labels
        assert len(payload["positions"]) == len(labels)
        assert len(payload["vote_shares"]) == len(labels)
        assert len(payload["seat_holder_indices"]) == len(labels)


def test_payload_without_overlays_has_these_keys(tmp_path):
    keys_2d = sorted(_built("2d_plain", tmp_path)["payload"])
    assert keys_2d == [
        "competitor_colors", "competitor_names", "dim_names", "positions",
        "rounds", "seat_holder_indices", "title", "trail", "trail_length",
        "vote_shares", "voter_color", "voters_x", "voters_y", "xlim", "ylim",
    ]
    path = tmp_path / "one.scsview"
    p.animate_competition_canvas(
        _trace([0, 2], _V1, 2), voters=_V1, payload_path=str(path)
    )
    payload_1d = _envelope(path)["payload"]
    assert "overlays_static" not in payload_1d
    assert "winset_intervals_1d" not in payload_1d


def test_static_overlays_are_present_when_given(tmp_path):
    payload = _built("2d_overlays", tmp_path)["payload"]
    assert sorted(payload["overlays_static"]) == ["centroid", "pareto_set"]
    assert len(payload["overlays_frames"]) == len(payload["rounds"])


def test_a_frame_with_no_overlays_is_an_empty_object():
    winsets = [[], [{"paths": [[0, 0, 1, 0, 1, 1]], "is_hole": [False],
                       "competitor_idx": 0}]]
    frames = p._build_overlays_frames(2, winsets=winsets)
    text = json.dumps(frames, separators=(",", ":"))
    assert text == (
        '[{},{"winsets":[{"candidate":0,"polygons":'
        '[{"ring":[[0.0,0.0],[1.0,0.0],[1.0,1.0]],"hole":false}]}]}]'
    )


# ---------------------------------------------------------------------------
# Files the loader refuses
# ---------------------------------------------------------------------------

def _rows():
    with _TABLE.open(encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))


def _message(text: str, tmp_path, **kwargs) -> str:
    path = tmp_path / "bad.scsview"
    path.write_text("" if text == "EMPTY" else text, encoding="utf-8")
    try:
        p.load_competition_canvas(str(path), **kwargs)
    except ValueError as e:
        return str(e).replace(str(path), "{path}")
    return "NO ERROR"


def test_every_row_of_canvas_bad_files_is_refused_with_its_sentence(tmp_path):
    rows = _rows()
    assert len(rows) > 30
    for row in rows:
        assert _message(row["text"], tmp_path) == row["message"], row["id"]


def test_the_two_copies_of_canvas_bad_files_are_equal():
    r_table = _R_TESTS / "canvas_bad_files.tsv"
    if not r_table.exists():
        pytest.skip("the R test folder is not next to the Python tests")
    assert _TABLE.read_bytes() == r_table.read_bytes()


_GOOD = (
    '{"format":"scsview","version":2,"width":WIDTH,"height":800,"payload":'
    '{"n_dims":2,"rounds":["Final"],"positions":[[[0,0]]],'
    '"vote_shares":[[1]],"competitor_names":["A"]}}'
)


def test_a_bad_stored_size_is_not_checked_when_the_size_is_passed(tmp_path):
    text = _GOOD.replace("WIDTH", '"wide"')
    assert 'has width "wide"' in _message(text, tmp_path)
    assert _message(text, tmp_path, width=700) == "NO ERROR"


def test_version_two_written_as_a_decimal_is_read(tmp_path):
    text = _GOOD.replace("WIDTH", "900").replace('"version":2', '"version":2.0')
    assert _message(text, tmp_path) == "NO ERROR"


def test_missing_file_is_still_file_not_found():
    with pytest.raises(FileNotFoundError, match="file not found"):
        p.load_competition_canvas("/tmp/does_not_exist_xyz.scsview")


# ---------------------------------------------------------------------------
# Browser code
# ---------------------------------------------------------------------------

def test_the_two_copies_of_the_browser_files_are_equal():
    if not _R_WIDGETS.is_dir():
        pytest.skip("the R package is not next to the Python package")
    for js in (_CORE_JS, _PLAYER_JS):
        assert js.read_bytes() == (_R_WIDGETS / js.name).read_bytes(), js.name


def test_the_player_uses_the_two_checks():
    text = _PLAYER_JS.read_text(encoding="utf-8")
    assert text.count("ScsCanvasCore.isEmptyInterval(") == 2
    assert text.count("ScsCanvasCore.frameCountProblem(") == 1
    assert "isNaN(" not in text


_NODE_SCRIPT = r"""
const vm = require("vm"), fs = require("fs");
const g = {};
vm.runInNewContext(fs.readFileSync(process.argv[1], "utf8"), { window: g });
const C = g.ScsCanvasCore;
const good = { rounds: ["Round 1", "Final"], positions: [[[0]], [[0]]],
               vote_shares: [[1], [1]] };
function withField(name, value) {
  const d = JSON.parse(JSON.stringify(good));
  d[name] = value;
  return d;
}
console.log(JSON.stringify({
  empty_null: C.isEmptyInterval({ lo: null, hi: null, competitor_idx: 0 }),
  empty_one_null: C.isEmptyInterval({ lo: null, hi: 1 }),
  empty_nan: C.isEmptyInterval({ lo: NaN, hi: NaN }),
  empty_text: C.isEmptyInterval({ lo: "NaN", hi: "NaN" }),
  empty_inf: C.isEmptyInterval({ lo: 0, hi: Infinity }),
  empty_missing_ends: C.isEmptyInterval({ competitor_idx: 0 }),
  empty_no_entry: C.isEmptyInterval(null),
  real: C.isEmptyInterval({ lo: -0.5, hi: 0.5 }),
  real_zero: C.isEmptyInterval({ lo: 0, hi: 0 }),
  good: C.frameCountProblem(good),
  good_optional: C.frameCountProblem(
    withField("winset_intervals_1d", [[], []])),
  null_optional: C.frameCountProblem(withField("overlays_frames", null)),
  zero_rounds_r_before: C.frameCountProblem(
    { rounds: ["Round ", "Final"], positions: [[[0]]], vote_shares: [[1]] }),
  short_shares: C.frameCountProblem(withField("vote_shares", [[1]])),
  long_seats: C.frameCountProblem(
    withField("seat_holder_indices", [[0], [0], [0]])),
  no_rounds: C.frameCountProblem({ positions: [], vote_shares: [] }),
  optional_not_list: C.frameCountProblem(withField("overlays_frames", {})),
  no_data: C.frameCountProblem(null)
}));
"""

_FIX = " Build the animation again with animate_competition_canvas()."


def test_browser_checks_for_empty_intervals_and_frame_counts():
    node = shutil.which("node")
    if node is None:
        pytest.skip(
            "node is not installed, so the browser-side checks in "
            "scs_canvas_core.js were not run"
        )
    run = subprocess.run(
        [node, "-e", _NODE_SCRIPT, str(_CORE_JS)],
        capture_output=True, text=True, check=True, timeout=60,
    )
    out = json.loads(run.stdout)
    for key in ("empty_null", "empty_one_null", "empty_nan", "empty_text",
                "empty_inf", "empty_missing_ends", "empty_no_entry"):
        assert out[key] is True, key
    assert out["real"] is False
    assert out["real_zero"] is False
    assert out["good"] is None
    assert out["good_optional"] is None
    assert out["null_optional"] is None
    same = ", and every per-frame list must have the same length." + _FIX
    assert out["zero_rounds_r_before"] == (
        "This animation cannot be shown: rounds has 2 entries but positions "
        "has 1 entries" + same
    )
    assert out["short_shares"] == (
        "This animation cannot be shown: rounds has 2 entries but "
        "vote_shares has 1 entries" + same
    )
    assert out["long_seats"] == (
        "This animation cannot be shown: rounds has 2 entries but "
        "seat_holder_indices has 3 entries" + same
    )
    assert out["no_rounds"] == (
        "This animation cannot be shown: its data has no list named rounds."
        + _FIX
    )
    assert out["optional_not_list"] == (
        "This animation cannot be shown: its data field overlays_frames is "
        "not a list." + _FIX
    )
    assert out["no_data"] == (
        "This animation cannot be shown: it has no data." + _FIX
    )
