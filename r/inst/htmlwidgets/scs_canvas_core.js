/**
 * Shared Canvas 2D primitives for SocialChoiceLab htmlwidgets.
 * Load before competition_canvas.js or spatial_voting_canvas.js.
 * Exposes window.ScsCanvasCore.
 */
(function(global) {
  "use strict";

  var FONT = "system-ui, -apple-system, BlinkMacSystemFont, sans-serif";
  var MONO = "ui-monospace, 'Cascadia Code', Menlo, monospace";

  var COLORS = {
    background:    "#fafafa",
    plotBorder:    "#d4d4d4",
    grid:          "rgba(140,140,140,0.18)",
    axis:          "rgba(100,100,100,0.45)",
    text:          "#2d2d2d",
    textLight:     "#888",
    controls:      "#f2f2f2",
    controlBorder: "#ddd",
    button:        "#3a6bbf",
    buttonHover:   "#2e5a9e",
    buttonText:    "#fff"
  };

  var OVERLAY_COLORS = {
    centroid:        { pt: "rgba(185,10,10,0.95)",   stroke: "rgba(255,255,255,0.85)" },
    marginal_median: { pt: "rgba(100,0,180,0.90)",   stroke: "rgba(255,255,255,0.85)" },
    geometric_mean:  { pt: "rgba(100,55,0,0.95)",    stroke: "rgba(255,255,255,0.85)" },
    pareto_set:      { fill: "rgba(120,0,220,0.08)", border: "rgba(120,0,220,0.50)" }
  };

  var OVERLAY_LABELS = {
    centroid:        "Centroid",
    marginal_median: "Marginal Median",
    geometric_mean:  "Geometric Mean",
    pareto_set:      "Pareto Set"
  };

  function parseRGBA(str) {
    var m = str.match(
      /rgba?\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*(?:,\s*([\d.]+)\s*)?\)/
    );
    if (m) return { r: +m[1], g: +m[2], b: +m[3], a: m[4] != null ? +m[4] : 1 };
    if (str.charAt(0) === "#") {
      var hex = str.slice(1);
      if (hex.length === 6) {
        return {
          r: parseInt(hex.slice(0, 2), 16),
          g: parseInt(hex.slice(2, 4), 16),
          b: parseInt(hex.slice(4, 6), 16),
          a: 1
        };
      }
    }
    return { r: 0, g: 0, b: 0, a: 1 };
  }

  function rgba(c, alpha) {
    return "rgba(" + c.r + "," + c.g + "," + c.b + "," +
           (alpha != null ? alpha : c.a) + ")";
  }

  function formatTick(val) {
    return val.toFixed(2).replace(/\.?0+$/, "");
  }

  /** Data x → pixel (2D square plot). */
  function xToPx2d(x, viewXMin, viewXMax, padLeft, plotSide) {
    var t = (x - viewXMin) / (viewXMax - viewXMin);
    return padLeft + t * plotSide;
  }

  /** Data y → pixel (2D, y up in data space). */
  function yToPx2d(y, viewYMin, viewYMax, padTop, plotSide) {
    var t = (y - viewYMin) / (viewYMax - viewYMin);
    return padTop + (1 - t) * plotSide;
  }

  function pxToX2d(cssPx, viewXMin, viewXMax, padLeft, plotSide) {
    return viewXMin + (cssPx - padLeft) / plotSide * (viewXMax - viewXMin);
  }

  function pxToY2d(cssPy, viewYMin, viewYMax, padTop, plotSide) {
    return viewYMin + (1 - (cssPy - padTop) / plotSide) * (viewYMax - viewYMin);
  }

  function xToPx1d(x, viewXMin, viewXMax, padLeft, plotW) {
    var t = (x - viewXMin) / (viewXMax - viewXMin);
    return padLeft + t * plotW;
  }

  function drawDiamond(ctx, px, py, size, fill, shadow) {
    ctx.beginPath();
    ctx.moveTo(px,        py - size);
    ctx.lineTo(px + size, py);
    ctx.lineTo(px,        py + size);
    ctx.lineTo(px - size, py);
    ctx.closePath();
    if (shadow) {
      ctx.shadowColor   = "rgba(0,0,0,0.30)";
      ctx.shadowBlur    = shadow;
      ctx.shadowOffsetY = 1;
    }
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.shadowColor   = "rgba(0,0,0,0)";
    ctx.shadowBlur    = 0;
    ctx.shadowOffsetY = 0;
    ctx.strokeStyle   = "rgba(255,255,255,0.92)";
    ctx.lineWidth     = 1.5;
    ctx.stroke();
  }

  /** Ray-cast point-in-polygon; xy alternating x0,y0,x1,y1,... closed or open. */
  function pointInPolygon(px, py, flatXY) {
    if (!flatXY || flatXY.length < 6) return false;
    var n = flatXY.length / 2;
    var inside = false;
    for (var i = 0, j = n - 1; i < n; j = i++) {
      var xi = flatXY[i * 2], yi = flatXY[i * 2 + 1];
      var xj = flatXY[j * 2], yj = flatXY[j * 2 + 1];
      var inter = ((yi > py) !== (yj > py)) &&
        (px < (xj - xi) * (py - yi) / (yj - yi + 1e-20) + xi);
      if (inter) inside = !inside;
    }
    return inside;
  }

  /**
   * A payload field that holds a list, as an array. R's htmlwidgets writes
   * a one-element vector as a bare value; this turns it back into an array.
   * A missing value (null or undefined) becomes an empty array.
   */
  function asArray(value) {
    if (Array.isArray(value)) return value;
    if (value === null || value === undefined) return [];
    return [value];
  }

  /** Apply asArray to each named field of a payload, in place. */
  function arrayFields(data, names) {
    for (var i = 0; i < names.length; i++) {
      data[names[i]] = asArray(data[names[i]]);
    }
    return data;
  }

  /** True for a number that can be drawn: not null, NaN or infinite. */
  function isFiniteNumber(v) {
    return typeof v === "number" && isFinite(v);
  }

  /**
   * Remove the points of a static plot payload that cannot be drawn, in
   * place. JSON has no NaN, so R writes a missing value as null, and
   * (null - x) is a number in JavaScript: without this step a voter with a
   * missing coordinate is drawn at 0. A voter or an alternative with a
   * coordinate that is not a finite number is dropped with its name, and a
   * status quo with such a coordinate becomes null. Expects voters_x,
   * voters_y, voter_names and alternative_names to be arrays (arrayFields).
   */
  function dropNonFinitePoints(data) {
    var vx = data.voters_x, vy = data.voters_y, vn = data.voter_names;
    var kx = [], ky = [], kn = [];
    var n = Math.max(vx.length, vy.length);
    for (var i = 0; i < n; i++) {
      if (isFiniteNumber(vx[i]) && isFiniteNumber(vy[i])) {
        kx.push(vx[i]);
        ky.push(vy[i]);
        if (i < vn.length) kn.push(vn[i]);
      }
    }
    data.voters_x = kx;
    data.voters_y = ky;
    data.voter_names = kn;

    var al = asArray(data.alternatives), an = data.alternative_names;
    var ka = [], kan = [];
    for (var j = 0; j < al.length; j += 2) {
      if (isFiniteNumber(al[j]) && isFiniteNumber(al[j + 1])) {
        ka.push(al[j], al[j + 1]);
        if (j / 2 < an.length) kan.push(an[j / 2]);
      }
    }
    data.alternatives = ka;
    data.alternative_names = kan;

    var sq = data.sq;
    if (!(Array.isArray(sq) && sq.length >= 2 &&
          isFiniteNumber(sq[0]) && isFiniteNumber(sq[1]))) {
      data.sq = null;
    }
    return data;
  }

  /**
   * True when an entry of winset_intervals_1d has no interval to draw. An
   * empty 1D winset is sent with lo and hi set to null. isNaN(null) is false
   * in JavaScript, so the ends are tested with isFiniteNumber: a missing
   * entry, null, NaN, text and an infinite end all count as empty.
   */
  function isEmptyInterval(entry) {
    return !entry || !isFiniteNumber(entry.lo) || !isFiniteNumber(entry.hi);
  }

  /**
   * Check that the per-frame lists of a competition payload have one length.
   * rounds, positions and vote_shares must be lists; seat_holder_indices,
   * overlays_frames, winset_intervals_1d and indifference_curves are checked
   * when present. Returns null when the payload can be played, or one
   * sentence for the reader of the page.
   */
  function frameCountProblem(data) {
    var fix = " Build the animation again with animate_competition_canvas().";
    if (!data || typeof data !== "object") {
      return "This animation cannot be shown: it has no data." + fix;
    }
    var needed = ["rounds", "positions", "vote_shares"];
    for (var i = 0; i < needed.length; i++) {
      if (!Array.isArray(data[needed[i]])) {
        return "This animation cannot be shown: its data has no list named " +
          needed[i] + "." + fix;
      }
    }
    var n = data.rounds.length;
    var lists = ["positions", "vote_shares", "seat_holder_indices",
                 "overlays_frames", "winset_intervals_1d",
                 "indifference_curves"];
    for (var j = 0; j < lists.length; j++) {
      var v = data[lists[j]];
      if (v === null || v === undefined) continue;
      if (!Array.isArray(v)) {
        return "This animation cannot be shown: its data field " + lists[j] +
          " is not a list." + fix;
      }
      if (v.length !== n) {
        return "This animation cannot be shown: rounds has " + n +
          " entries but " + lists[j] + " has " + v.length +
          " entries, and every per-frame list must have the same length." +
          fix;
      }
    }
    return null;
  }

  // Voter density on a res x res grid over xlim x ylim, for the heatmap.
  // Row 0 is the top of the plot (largest y). The result is the sum, over
  // voters, of a Gaussian of width h around each voter, evaluated at the
  // centre of each cell.
  //
  // Each voter is first shared among the four cell centres around it, in
  // proportion to how close it is to each. The grid of shares is then
  // blurred along x and along y (a Gaussian in two dimensions is the product
  // of one in x and one in y). The time is res^3 whatever the number of
  // voters; summing over every voter for every cell took 160 x 160 x n
  // steps and froze the page for seconds with many voters (review finding
  // S07d-008). The result differs from that exact sum by a few parts in
  // ten thousand of the largest value when h is 0.14 of the axis range.
  // A voter outside the limits is counted at the nearest edge.
  function voterDensityGrid(vx, vy, xlim, ylim, res, h) {
    var density = new Float64Array(res * res);
    var n = Math.min(vx ? vx.length : 0, vy ? vy.length : 0);
    var xRange = xlim[1] - xlim[0];
    var yRange = ylim[1] - ylim[0];
    if (n === 0 || res <= 0 || !(xRange > 0) || !(yRange > 0) || !(h > 0)) {
      return density;
    }
    var counts = new Float64Array(res * res);
    var last = res - 1;
    for (var vi = 0; vi < n; vi++) {
      var x = vx[vi], y = vy[vi];
      if (!isFiniteNumber(x) || !isFiniteNumber(y)) continue;
      // Position in cells, measured from the centre of cell 0.
      var fx = (x - xlim[0]) / xRange * res - 0.5;
      var fy = (1 - (y - ylim[0]) / yRange) * res - 0.5;
      if (fx < 0) fx = 0; else if (fx > last) fx = last;
      if (fy < 0) fy = 0; else if (fy > last) fy = last;
      var cx = Math.min(Math.floor(fx), last - 1 < 0 ? 0 : last - 1);
      var cy = Math.min(Math.floor(fy), last - 1 < 0 ? 0 : last - 1);
      var wx = fx - cx, wy = fy - cy;
      var cx1 = Math.min(cx + 1, last), cy1 = Math.min(cy + 1, last);
      counts[cy * res + cx]   += (1 - wx) * (1 - wy);
      counts[cy * res + cx1]  += wx * (1 - wy);
      counts[cy1 * res + cx]  += (1 - wx) * wy;
      counts[cy1 * res + cx1] += wx * wy;
    }
    var h2inv = 1 / (2 * h * h);
    var kx = new Float64Array(res), ky = new Float64Array(res);
    for (var d = 0; d < res; d++) {
      var dx = d * xRange / res, dy = d * yRange / res;
      kx[d] = Math.exp(-dx * dx * h2inv);
      ky[d] = Math.exp(-dy * dy * h2inv);
    }
    var tmp = new Float64Array(res * res);
    var row, col, k, sum;
    for (row = 0; row < res; row++) {
      for (col = 0; col < res; col++) {
        sum = 0;
        for (k = 0; k < res; k++) {
          var c = counts[row * res + k];
          if (c !== 0) sum += c * kx[Math.abs(col - k)];
        }
        tmp[row * res + col] = sum;
      }
    }
    for (col = 0; col < res; col++) {
      for (row = 0; row < res; row++) {
        sum = 0;
        for (k = 0; k < res; k++) {
          var t = tmp[k * res + col];
          if (t !== 0) sum += t * ky[Math.abs(row - k)];
        }
        density[row * res + col] = sum;
      }
    }
    return density;
  }

  global.ScsCanvasCore = {
    voterDensityGrid: voterDensityGrid,
    asArray: asArray,
    arrayFields: arrayFields,
    isFiniteNumber: isFiniteNumber,
    isEmptyInterval: isEmptyInterval,
    frameCountProblem: frameCountProblem,
    dropNonFinitePoints: dropNonFinitePoints,
    FONT: FONT,
    MONO: MONO,
    COLORS: COLORS,
    OVERLAY_COLORS: OVERLAY_COLORS,
    OVERLAY_LABELS: OVERLAY_LABELS,
    parseRGBA: parseRGBA,
    rgba: rgba,
    formatTick: formatTick,
    xToPx2d: xToPx2d,
    yToPx2d: yToPx2d,
    pxToX2d: pxToX2d,
    pxToY2d: pxToY2d,
    xToPx1d: xToPx1d,
    drawDiamond: drawDiamond,
    pointInPolygon: pointInPolygon
  };
})(typeof window !== "undefined" ? window : this);
