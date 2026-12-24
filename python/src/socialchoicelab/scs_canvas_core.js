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

  global.ScsCanvasCore = {
    asArray: asArray,
    arrayFields: arrayFields,
    isFiniteNumber: isFiniteNumber,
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
