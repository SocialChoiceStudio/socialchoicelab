# test_competition_canvas_voronoi.py — Unit tests for animate_competition_canvas Voronoi feature.

import json
import re

import numpy as np
import pytest

import socialchoicelab as scl
import socialchoicelab.plots as sclp

# Same fixture as winset tests: 3 2D voters, 2 sticker competitors, 1 seat, 2 rounds.
WS_VOTERS = np.array([[-0.5, 0.0], [0.0, 0.2], [1.8, 0.1]])
_WS_COMPETITORS = np.array([[0.0, 0.0], [2.0, 0.0]])
_WS_ENGINE_CFG = scl.CompetitionEngineConfig(
    seat_count=1,
    seat_rule="plurality_top_k",
    max_rounds=2,
    step_config=scl.CompetitionStepConfig(kind="fixed", fixed_step_size=0.5),
)


def _ws_trace_2d():
    return scl.competition_run(
        _WS_COMPETITORS,
        ["sticker", "sticker"],
        WS_VOTERS,
        dist_config=scl.DistanceConfig(salience_weights=[1.0, 1.0]),
        engine_config=_WS_ENGINE_CFG,
    )


def _extract_payload(html: str) -> dict:
    """Parse the JSON payload embedded in the self-contained HTML widget."""
    match = re.search(
        r"HTMLWidgets\._init\(.*?\d+,\s*\d+,\s*(\{.*\})\s*\);",
        html,
        re.DOTALL,
    )
    assert match is not None, "Could not find JSON payload in HTML."
    return json.loads(match.group(1))


def test_compute_voronoi_false_leaves_key_absent():
    with _ws_trace_2d() as trace:
        html = sclp.animate_competition_canvas(trace, voters=WS_VOTERS)
    payload = _extract_payload(html)
    assert "voronoi_cells" not in payload


def test_compute_voronoi_true_produces_correctly_shaped_payload():
    with _ws_trace_2d() as trace:
        n_rounds, n_competitors, _ = trace.dims()
        html = sclp.animate_competition_canvas(
            trace,
            voters=WS_VOTERS,
            compute_voronoi=True,
        )
    payload = _extract_payload(html)

    assert "overlays_frames" in payload
    assert "voronoi_cells" not in payload
    frame_overlays = payload["overlays_frames"]
    n_frames = n_rounds + 1
    assert len(frame_overlays) == n_frames

    for frame_i in range(n_frames):
        canonical_entries = frame_overlays[frame_i]["candidate_regions"]
        assert len(canonical_entries) == n_competitors
        for entry in canonical_entries:
            assert "polygons" in entry
            assert "candidate" in entry
            assert isinstance(entry["polygons"], list)
            assert len(entry["polygons"]) >= 1
            assert 0 <= entry["candidate"] < n_competitors


def test_compute_voronoi_raises_when_trace_itself_ran_non_euclidean():
    """compute_voronoi must check the trace's own metric, not just an
    explicit voronoi_dist_config override. A caller who runs a competition
    under Manhattan distance and then asks for Voronoi regions (which are
    only valid under Euclidean distance) must get a clear error naming the
    trace's actual metric, even if they pass no voronoi_dist_config at all.
    """
    trace = scl.competition_run(
        _WS_COMPETITORS,
        ["sticker", "sticker"],
        WS_VOTERS,
        dist_config=scl.DistanceConfig(
            distance_type="manhattan", salience_weights=[1.0, 1.0]
        ),
        engine_config=_WS_ENGINE_CFG,
    )
    with trace:
        with pytest.raises(ValueError, match="manhattan"):
            sclp.animate_competition_canvas(
                trace, voters=WS_VOTERS, compute_voronoi=True
            )


def test_ic_overlay_defaults_to_trace_dist_config_not_hardcoded_euclidean():
    """compute_ic with no explicit ic_dist_config should use the metric the
    trace actually ran under, not silently assume Euclidean."""
    trace = scl.competition_run(
        _WS_COMPETITORS,
        ["sticker", "sticker"],
        WS_VOTERS,
        dist_config=scl.DistanceConfig(
            distance_type="manhattan", salience_weights=[1.0, 1.0]
        ),
        engine_config=_WS_ENGINE_CFG,
    )
    with trace:
        # Must not raise: IC is metric-general, so a non-Euclidean trace
        # default is valid, unlike Voronoi.
        html = sclp.animate_competition_canvas(
            trace, voters=WS_VOTERS, compute_ic=True
        )
    payload = _extract_payload(html)
    assert "overlays_frames" in payload


def test_compute_voronoi_non_euclidean_raises():
    with _ws_trace_2d() as trace:
        with pytest.raises(ValueError, match="Euclidean.*uniform"):
            sclp.animate_competition_canvas(
                trace,
                voters=WS_VOTERS,
                compute_voronoi=True,
                voronoi_dist_config=scl.DistanceConfig(
                    distance_type="manhattan",
                    salience_weights=[1.0, 1.0],
                ),
            )
    with _ws_trace_2d() as trace:
        with pytest.raises(ValueError, match="Euclidean.*uniform"):
            sclp.animate_competition_canvas(
                trace,
                voters=WS_VOTERS,
                compute_voronoi=True,
                voronoi_dist_config=scl.DistanceConfig(
                    salience_weights=[2.0, 1.0],
                ),
            )


# --- Every competitor gets a region (review finding S02b-004) ----------------
#
# Competitors at (0,0), (2,0), (0,2), with voters placed so the canvas box is a
# square [lo, hi]^2. The dividing line between competitors 1 and 2 is y = x.
# It passes through the box corners (lo,lo) and (hi,hi) and through (1,1),
# where the other two dividing lines (x = 1 and y = 1) meet. Before the fix the
# regions of competitors 1 and 2 were missing from the payload.

_CORNER_VOTERS = np.array([[0.2, 0.2], [1.5, 0.1], [0.1, 1.5]])
_CORNER_COMPETITORS = np.array([[0.0, 0.0], [2.0, 0.0], [0.0, 2.0]])


def _ring_area(ring):
    twice = 0.0
    for i, (ax, ay) in enumerate(ring):
        bx, by = ring[(i + 1) % len(ring)]
        twice += ax * by - bx * ay
    return twice / 2.0


def _assert_vertex_set(ring, expected):
    assert len(ring) == len(expected)
    for ex, ey in expected:
        hits = sum(
            1 for x, y in ring if abs(x - ex) <= 1e-12 and abs(y - ey) <= 1e-12
        )
        assert hits == 1, f"vertex ({ex}, {ey}) should appear exactly once in {ring}"


def test_voronoi_region_for_every_competitor_when_line_hits_a_corner():
    trace = scl.competition_run(
        _CORNER_COMPETITORS,
        ["sticker", "sticker", "sticker"],
        _CORNER_VOTERS,
        dist_config=scl.DistanceConfig(salience_weights=[1.0, 1.0]),
        engine_config=_WS_ENGINE_CFG,
    )
    with trace:
        n_rounds, n_competitors, _ = trace.dims()
        html = sclp.animate_competition_canvas(
            trace, voters=_CORNER_VOTERS, compute_voronoi=True
        )
    payload = _extract_payload(html)

    lo, hi = payload["xlim"]
    # The layout only tests the corner case if the box is a square with
    # (1,1) inside it.
    assert payload["ylim"] == [lo, hi]
    assert lo < 0.0 and hi > 2.0

    expected = {
        0: [(lo, lo), (1.0, lo), (1.0, 1.0), (lo, 1.0)],
        1: [(1.0, lo), (hi, lo), (hi, hi), (1.0, 1.0)],
        2: [(lo, 1.0), (1.0, 1.0), (hi, hi), (lo, hi)],
    }
    frame_overlays = payload["overlays_frames"]
    assert len(frame_overlays) == n_rounds + 1
    for frame in frame_overlays:
        entries = frame["candidate_regions"]
        assert len(entries) == n_competitors == 3
        assert sorted(e["candidate"] for e in entries) == [0, 1, 2]
        total_area = 0.0
        for entry in entries:
            assert len(entry["polygons"]) == 1
            ring = entry["polygons"][0]["ring"]
            _assert_vertex_set(ring, expected[entry["candidate"]])
            total_area += abs(_ring_area(ring))
        box_area = (hi - lo) ** 2
        assert total_area == pytest.approx(box_area, rel=1e-12)
