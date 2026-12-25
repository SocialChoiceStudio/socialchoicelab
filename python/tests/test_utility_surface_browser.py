"""F24: the 3D utility surface widget after a resize and after a failed draw.

The widget file (utility_surface_canvas.js) and the bundled 3D library
(three.min.js) run under node with a stand-in page: elements that record their
children, style and text, and a stand-in WebGL renderer, because node has no
WebGL. Everything else, including the camera arithmetic that places the
labels, is the real code.

Two findings of the October 2026 review are held here:

- after a resize every label was placed for the old width and height;
- an error while drawing (for example a browser without WebGL) left an empty
  box with no message.

The tests are skipped where node is not installed.
"""

from __future__ import annotations

import json
import shutil
import subprocess
from pathlib import Path

import pytest
from socialchoicelab import plots

_PACKAGE = Path(plots.__file__).resolve().parent
_WIDGET_JS = _PACKAGE / "utility_surface_canvas.js"
_THREE_JS = _PACKAGE / "three.min.js"
_R_WIDGETS = _PACKAGE.parents[2] / "r" / "inst" / "htmlwidgets"

_NODE_SCRIPT = r"""
const fs = require("fs"), vm = require("vm");
const [widgetPath, threePath] = process.argv.slice(-2);

function mkEl(tag) {
  return {
    tag: tag, style: {}, children: [], textContent: "", attrs: {},
    appendChild(c) { this.children.push(c); return c; },
    addEventListener() {},
    setAttribute(k, v) { this.attrs[k] = v; },
    set innerHTML(v) { this.children = []; },
    get innerHTML() { return ""; }
  };
}

// One page per case, so that the cases cannot disturb each other.
function page(webgl) {
  const p = { def: null, frames: [], cancelled: 0, errors: [] };
  const ctx = {
    Math: Math,
    console: { error(e) { p.errors.push(String(e && e.message || e)); },
               warn() {}, log() {} },
    document: { createElement: mkEl, createElementNS: (ns, t) => mkEl(t) },
    navigator: { userAgent: "node" },
    devicePixelRatio: 1,
    addEventListener() {},
    HTMLWidgets: { widget(d) { p.def = d; } },
    requestAnimationFrame(f) { p.frames.push(f); return p.frames.length; },
    cancelAnimationFrame() { p.cancelled += 1; }
  };
  ctx.window = ctx; ctx.self = ctx;
  vm.createContext(ctx);
  vm.runInContext(fs.readFileSync(threePath, "utf8"), ctx);
  ctx.THREE.WebGLRenderer = function () {
    if (!webgl.on) throw new Error("Error creating WebGL context.");
    this.domElement = mkEl("canvas");
    this.setPixelRatio = () => {};
    this.setSize = () => {};
    this.dispose = () => {};
    this.forceContextLoss = () => {};
    // The real renderer brings the camera up to date before it draws.
    this.render = (scene, camera) => { camera.updateMatrixWorld(); };
  };
  vm.runInContext(fs.readFileSync(widgetPath, "utf8"), ctx);
  return p;
}

function payload() {
  const N = 8, xs = [];
  for (let i = 0; i < N; i++) xs.push(-3 + 6 * i / (N - 1));
  const z = [];
  for (const x of xs) for (const y of xs) z.push(-(x * x + y * y));
  return { xvals: xs, yvals: xs, z: z, min_u: Math.min.apply(null, z), max_u: 0,
           ideal_x: 0, ideal_y: 0, ideal_u: 0, level_values: [-2, -6] };
}

// The label layer is the child that holds the text spans.
function labels(el) {
  const layer = el.children.find(c => c.tag === "div" && c.children.length > 0 &&
                                      c.children.every(s => s.tag === "span"));
  if (!layer) return null;
  return layer.children
    .filter(s => s.style.left !== undefined && s.style.left !== "50%")
    .map(s => ({ text: s.textContent,
                 left: parseFloat(s.style.left), top: parseFloat(s.style.top) }));
}

function message(el) {
  const box = el.children.find(c => c.attrs && c.attrs.role === "alert");
  return box ? box.textContent : null;
}

const out = {};

// 1. Resize: draw at 600 x 500, resize to 1200 x 900, draw one more frame.
{
  const p = page({ on: true });
  const el = mkEl("div");
  const w = p.def.factory(el, 600, 500);
  w.renderValue(payload());
  out.before = labels(el);
  w.resize(1200, 900);
  p.frames[p.frames.length - 1]();
  out.after = labels(el);
  out.resize_message = message(el);

  // The same figure drawn at 1200 x 900 from the start.
  const p2 = page({ on: true });
  const el2 = mkEl("div");
  p2.def.factory(el2, 1200, 900).renderValue(payload());
  out.fresh = labels(el2);
}

// 2. No WebGL, then WebGL comes back.
{
  const webgl = { on: false };
  const p = page(webgl);
  const el = mkEl("div");
  const w = p.def.factory(el, 600, 500);
  w.renderValue(payload());
  out.nogl_message = message(el);
  out.nogl_children = el.children.length;
  out.nogl_frames = p.frames.length;
  out.nogl_logged = p.errors.length;
  w.resize(800, 600);
  out.nogl_message_after_resize = message(el);

  webgl.on = true;
  w.renderValue(payload());
  out.recovered_message = message(el);
  out.recovered_labels = (labels(el) || []).length;
  out.recovered_frames = p.frames.length;
}

// 3. A payload the widget cannot draw.
{
  const p = page({ on: true });
  const el = mkEl("div");
  const w = p.def.factory(el, 600, 500);
  w.renderValue({});
  out.bad_message = message(el);
  out.bad_children = el.children.length;
  out.bad_frames = p.frames.length;
  w.renderValue(null);
  out.null_message = message(el);
  out.null_children = el.children.length;
}

process.stdout.write(JSON.stringify(out));
"""


@pytest.fixture(scope="module")
def browser():
    node = shutil.which("node")
    if node is None:
        pytest.skip(
            "node is not installed, so the browser code in "
            "utility_surface_canvas.js was not run"
        )
    run = subprocess.run(
        [node, "-e", _NODE_SCRIPT, str(_WIDGET_JS), str(_THREE_JS)],
        capture_output=True, text=True, check=True, timeout=120,
    )
    return json.loads(run.stdout)


def test_the_two_copies_of_the_surface_widget_are_equal():
    if not _R_WIDGETS.is_dir():
        pytest.skip("the R package is not next to the Python package")
    assert _WIDGET_JS.read_bytes() == (_R_WIDGETS / _WIDGET_JS.name).read_bytes()
    assert _THREE_JS.read_bytes() == (
        _R_WIDGETS / "lib" / "three" / "three.min.js"
    ).read_bytes()


def test_labels_follow_the_new_size_after_a_resize(browser):
    before, after, fresh = browser["before"], browser["after"], browser["fresh"]
    # 3 axis labels, 2 contour labels and at least one tick label per axis.
    assert len(before) >= 8
    assert [b["text"] for b in before] == [a["text"] for a in after]
    assert [f["text"] for f in fresh] == [a["text"] for a in after]
    assert browser["resize_message"] is None

    # The review measured the "Dimension 1" label at 487.1 px and 378.5 px
    # after the resize (the old size) against 970.2 px and 681.3 px.
    dim1 = after[0]
    assert dim1["text"] == "Dimension 1"
    assert dim1["left"] == pytest.approx(970.2, abs=0.1)
    assert dim1["top"] == pytest.approx(681.3, abs=0.1)

    # Every label sits where a figure first drawn at the new size puts it,
    # and none stayed where it was.
    for b, a, f in zip(before, after, fresh):
        assert a["left"] == pytest.approx(f["left"], abs=1e-6), a["text"]
        assert a["top"] == pytest.approx(f["top"], abs=1e-6), a["text"]
        assert abs(a["left"] - b["left"]) > 1 or abs(a["top"] - b["top"]) > 1, (
            a["text"]
        )


def test_no_webgl_shows_a_message_and_draws_nothing(browser):
    assert browser["nogl_message"] == (
        "The 3D utility surface cannot be drawn because this browser could "
        "not start WebGL (3D graphics). The browser reported: Error creating "
        "WebGL context. Open the page in a current browser with WebGL "
        "switched on."
    )
    assert browser["nogl_children"] == 1      # the message and nothing else
    assert browser["nogl_frames"] == 0        # no drawing loop was started
    assert browser["nogl_logged"] == 1        # the error is still in the console
    # A resize after the failed draw neither fails nor removes the message.
    assert browser["nogl_message_after_resize"] == browser["nogl_message"]


def test_a_good_draw_after_a_failed_draw_removes_the_message(browser):
    assert browser["recovered_message"] is None
    assert browser["recovered_labels"] >= 8
    assert browser["recovered_frames"] == 1


def test_a_payload_that_cannot_be_drawn_shows_a_message(browser):
    for key in ("bad_message", "null_message"):
        text = browser[key]
        assert text.startswith(
            "The 3D utility surface could not be drawn. The error was: "
        ), key
        assert text.endswith(
            ". Build the figure again with plot_utility_surface(); if this "
            "message stays, report it with this text."
        ), key
        assert ".." not in text, key
    assert browser["bad_children"] == 1
    assert browser["null_children"] == 1
    assert browser["bad_frames"] == 0
