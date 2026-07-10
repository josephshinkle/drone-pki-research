/*
 * Build the IREAAMU 2026 research poster (48" x 36" landscape) as an editable .pptx
 * using PptxGenJS.
 *
 *   Regenerate:  node poster/build_poster.js
 *   Output:      poster/pki_drone_poster.pptx
 *
 * Design: matches the MoA Lab house style (2025 poster) but swaps the
 * "Protocol + Detailed Algorithm" blocks for "Methodology + Results", because
 * this is an empirical feasibility study, not a new scheme.
 *
 * All benchmark numbers come from the latest run (results/stages_summary.txt,
 * mirrored in docs/03-hardware-comparison.md). Update them in ONE place below.
 */
const path = require("path");
const PptxGenJS = require("pptxgenjs");

// ------------------------------------------------------------ palette
const ORANGE = "FF8200"; // Tennessee orange
const SMOKEY = "333333"; // near-black gray
const WHITE  = "FFFFFF";
const LIGHT  = "F2F2F2"; // section body background
const INK    = "202020";
const FIG    = "DDDDDD";

// ------------------------------------------------------------ geometry (inches)
const PW = 48.0, PH = 36.0;
const MARGIN = 0.5;
const TITLE_H = 3.6;
const GAP = 0.35;
const N_COL = 3;
const COL_W = (PW - 2 * MARGIN - (N_COL - 1) * GAP) / N_COL;
const CONTENT_TOP = MARGIN + TITLE_H + GAP;
const FOOTER_H = 1.7;
const COL_X = Array.from({ length: N_COL }, (_, i) => MARGIN + i * (COL_W + GAP));

const pptx = new PptxGenJS();
pptx.defineLayout({ name: "POSTER", width: PW, height: PH });
pptx.layout = "POSTER";
const slide = pptx.addSlide();

// ------------------------------------------------------------ helpers
function rect(x, y, w, h, fill, line) {
  const opts = { x, y, w, h, fill: { color: fill } };
  opts.line = line ? { color: line, width: 1 } : { type: "none" };
  slide.addShape(pptx.ShapeType.rect, opts);
}

class Column {
  constructor(x, w, top) { this.x = x; this.w = w; this.y = top; }

  header(title) {
    slide.addText(title, {
      x: this.x, y: this.y, w: this.w, h: 0.8,
      fill: { color: ORANGE }, color: WHITE, bold: true,
      fontSize: 30, align: "left", valign: "middle", margin: [4, 10, 4, 10],
    });
    this.y += 0.8;
  }

  body(items, height, size = 20) {
    let runs;
    if (typeof items === "string") {
      runs = [{ text: items, options: { fontSize: size, color: INK } }];
    } else {
      runs = items.map(([text, bullet, bold]) => ({
        text,
        options: {
          fontSize: size, color: INK, bold: !!bold, breakLine: true,
          bullet: bullet ? { characterCode: "2022", indent: 18 } : false,
          paraSpaceAfter: 6,
        },
      }));
    }
    slide.addText(runs, {
      x: this.x, y: this.y, w: this.w, h: height,
      fill: { color: LIGHT }, align: "left", valign: "top",
      margin: [8, 12, 8, 12], lineSpacingMultiple: 1.02,
    });
    this.y += height + GAP;
  }

  caption(text, height = 0.45) {
    slide.addText(text, {
      x: this.x, y: this.y, w: this.w, h: height,
      color: ORANGE, bold: true, fontSize: 18, valign: "middle", margin: 2,
    });
    this.y += height;
  }

  figure(label, height) {
    slide.addText(label, {
      x: this.x, y: this.y, w: this.w, h: height,
      fill: { color: FIG }, line: { color: SMOKEY, width: 1 },
      color: SMOKEY, bold: true, fontSize: 18, align: "center", valign: "middle",
    });
    this.y += height + GAP;
  }

  table(data, height, colW) {
    const rows = data.map((row, ri) =>
      row.map((cell, ci) => {
        const header = ri === 0;
        return {
          text: String(cell),
          options: {
            fontSize: 18, bold: header || ci === 0,
            color: header ? WHITE : INK,
            fill: { color: header ? ORANGE : (ri % 2 ? WHITE : LIGHT) },
            align: ci === 0 ? "left" : "center", valign: "middle",
            margin: [3, 6, 3, 6],
          },
        };
      })
    );
    slide.addTable(rows, {
      x: this.x, y: this.y, w: this.w, h: height,
      colW: colW ? colW.map((r) => this.w * r) : undefined,
      border: { type: "solid", color: "CCCCCC", pt: 1 },
      valign: "middle",
    });
    this.y += height + GAP;
  }

  chart(labels, series, height, title) {
    const data = series.map(([name, values]) => ({ name, labels, values }));
    slide.addChart(pptx.ChartType.bar, data, {
      x: this.x, y: this.y, w: this.w, h: height,
      barDir: "col", barGrouping: "clustered", barGapWidthPct: 80,
      chartColors: [SMOKEY, ORANGE],
      showLegend: true, legendPos: "t", legendFontSize: 16,
      showTitle: true, title, titleFontSize: 20, titleColor: SMOKEY,
      showValAxisTitle: true, valAxisTitle: "ms / operation", valAxisTitleFontSize: 14,
      catAxisLabelFontSize: 16, valAxisLabelFontSize: 14,
      showValue: false,
    });
    this.y += height + GAP;
  }
}

// ------------------------------------------------------------ title bar
rect(MARGIN, MARGIN, PW - 2 * MARGIN, TITLE_H, SMOKEY);
slide.addText(
  [
    { text: "Can We Use PKI on Drones?", options: { fontSize: 54, bold: true, color: WHITE, breakLine: false } },
    { text: "  Benchmarking ECC-Based Authentication on Resource-Constrained Flight Controllers",
      options: { fontSize: 40, bold: true, color: WHITE, breakLine: true } },
    { text: "Joseph Shinkle,  Jaehwan Park,  Doowon Kim",
      options: { fontSize: 28, bold: true, color: ORANGE, breakLine: true, paraSpaceBefore: 8 } },
    { text: "2026 IREAAMU NSF-REU & Collaborative REU Site, MoA Lab, University of Tennessee, Knoxville",
      options: { fontSize: 22, color: WHITE, breakLine: true, paraSpaceBefore: 4 } },
  ],
  { x: MARGIN + 0.3, y: MARGIN, w: PW - 2 * MARGIN - 0.6, h: TITLE_H, align: "center", valign: "middle" }
);

// ============================================================ COLUMN 1
const c1 = new Column(COL_X[0], COL_W, CONTENT_TOP);
c1.header("Introduction");
c1.body(
  "Drones are increasingly prevalent across commercial and military applications, " +
  "exchanging commands, telemetry, and coordination messages over exposed wireless " +
  "links. Securing these links is critical to prevent spoofing, impersonation, and " +
  "command hijacking. Public Key Infrastructure (PKI) is the standard mechanism for " +
  "authenticating parties and establishing secure channels — but whether it can " +
  "run efficiently on resource-constrained flight controllers remains an open question.",
  4.6
);
c1.figure("[FIGURE 1: drone-to-drone link with attacker intercepting]", 4.5);
c1.header("Background");
c1.body([
  ["PKI / X.509: a certificate binds an identity to a public key using a digital " +
   "signature — an “ID card” for a public key.", true, false],
  ["Elliptic Curve Cryptography (P-256): small keys and signatures (priv 32 B, " +
   "sig ~72 B, cert 281 B) vs. RSA — ideal for constrained devices.", true, false],
  ["Four core operations: key generation, signing, verification, and certificate " +
   "creation.", true, false],
], 5.2);
c1.figure("[FIGURE: anatomy of an X.509 certificate — Subject / Public Key / Issuer / Signature]", 4.0);
c1.header("Research Question");
c1.body(
  "Can conventional PKI be deployed efficiently on flight-controller-class hardware " +
  "(limited compute, memory, energy)? We evaluate empirically by measuring the four " +
  "PKI operations on a laptop proxy and projecting onto the Pixhawk 6C’s Cortex-M7.",
  3.6
);

// ============================================================ COLUMN 2
const c2 = new Column(COL_X[1], COL_W, CONTENT_TOP);
c2.header("Threat Model");
c2.body(
  "An adversary on the wireless link attempts spoofing, impersonation, and command " +
  "hijacking of drone-to-drone messages. Mutual PKI authentication defends against " +
  "this — our study asks whether it is computationally affordable on-platform.",
  3.4
);
c2.header("System Model");
c2.body(
  "Two drones (A and B) authenticate at connection setup: exchange X.509 certificates " +
  "→ verify signatures → establish a trusted, secure channel. Authentication " +
  "happens once per connection, not inside the flight-control loop — so a one-time " +
  "cost is acceptable.",
  3.6
);
c2.figure("[FIGURE 2: Drone A ↔ Drone B authentication handshake]", 4.2);
c2.header("Methodology");
c2.body([
  ["Library: mbed TLS 3.6.2, curve P-256 — the crypto library that compiles and " +
   "runs on Cortex-M7.", true, false],
  ["Benchmarks: per-stage timing, 5000 iterations averaged (2000 for cert).", true, false],
  ["A/B comparison: generic mbedtls_ecp vs. p256-m, a Cortex-M-optimized P-256 driver.", true, false],
  ["Projection: scale laptop results via clock speed, 32-bit word size, and " +
   "microarchitecture (~5–20×).", true, false],
], 5.6);
c2.caption("Measurement laptop vs. target drone");
c2.table([
  ["", "Laptop (proxy)", "Pixhawk 6C (target)"],
  ["Processor", "Celeron N4500", "STM32H743 (Cortex-M7)"],
  ["Clock", "1.1–2.8 GHz", "480 MHz"],
  ["Word size", "64-bit", "32-bit"],
  ["RAM", "~20 GB", "1 MB"],
], 3.0, [0.24, 0.36, 0.40]);

// ============================================================ COLUMN 3
const c3 = new Column(COL_X[2], COL_W, CONTENT_TOP);
c3.header("Results");
c3.chart(
  ["Keygen", "Sign", "Verify", "Cert"],
  [["Generic", [0.49, 0.57, 1.77, 0.55]], ["p256-m", [0.45, 0.52, 8.21, 0.56]]],
  5.6,
  "Per-operation time on laptop (ms) — verification dominates"
);
c3.caption("Measured on laptop (ms/op)");
c3.table([
  ["Operation", "Generic", "p256-m"],
  ["Key generation", "0.49", "0.45"],
  ["Signing (ECDSA)", "0.57", "0.52"],
  ["Verification", "1.77", "8.21"],
  ["Certificate creation", "0.55", "0.56"],
], 2.6, [0.46, 0.27, 0.27]);
c3.caption("Projected to Cortex-M7  (estimate — pending on-hardware validation)");
c3.table([
  ["Operation", "Laptop", "Drone ~10×", "Range"],
  ["Key generation", "0.49", "~4.9", "2.5–9.8"],
  ["Signing", "0.57", "~5.7", "2.9–11"],
  ["Verification", "1.77", "~18", "8.8–35"],
  ["Certificate creation", "0.55", "~5.5", "2.7–11"],
], 2.6, [0.37, 0.20, 0.20, 0.23]);
c3.header("Key Finding");
c3.body(
  "Verification is the bottleneck — 3–4× the cost of the other operations " +
  "— because it performs two scalar multiplications, one on the variable public-key " +
  "point, which cannot use precomputation. Memory is never the binding constraint (all " +
  "artifacts < 300 B); computation time is.",
  3.4
);
c3.header("Post-Quantum Cryptography (Future)");
c3.body(
  "PQC resists future quantum attacks but sharply increases key and signature sizes " +
  "(e.g., ML-DSA signature ~2420 B vs. ECDSA ~72 B) — a major challenge for " +
  "1 MB-RAM drones. Benchmarking PQC schemes is the next phase, enabling a future " +
  "comparison against ECC.",
  3.6
);
c3.header("Conclusion & Future Work");
c3.body([
  ["Feasibility is an open question — projections suggest PKI is tight but " +
   "plausible; verification is the operation to engineer around.", true, false],
  ["Next: on-target measurement on a NUCLEO-H743 board (same STM32H743 silicon) to " +
   "validate projections and test the predicted p256-m speed-up.", true, false],
  ["Goal: a drone-specific PKI design balancing resource constraints, communication " +
   "overhead, and post-quantum security.", true, false],
], 4.4);

// ------------------------------------------------------------ footer
const fy = PH - MARGIN - FOOTER_H;
rect(MARGIN, fy, PW - 2 * MARGIN, FOOTER_H, SMOKEY);
slide.addText(
  [
    { text: "References", options: { fontSize: 18, bold: true, color: ORANGE, breakLine: true } },
    { text: "[1] mbed TLS 3.6.2, Trusted Firmware.", options: { fontSize: 13, color: WHITE, breakLine: true } },
    { text: "[2] M. Pégourié-Gonnard, p256-m: a minimal P-256 implementation for Cortex-M.", options: { fontSize: 13, color: WHITE, breakLine: true } },
    { text: "[3] NIST FIPS 186-5, Digital Signature Standard (ECDSA).", options: { fontSize: 13, color: WHITE, breakLine: true } },
    { text: "[4] Holybro Pixhawk 6C / STMicroelectronics STM32H743 datasheet.", options: { fontSize: 13, color: WHITE, breakLine: true } },
  ],
  { x: MARGIN + 0.3, y: fy + 0.1, w: (PW - 2 * MARGIN) * 0.55, h: FOOTER_H - 0.2, align: "left", valign: "top" }
);
slide.addText(
  [
    { text: "Acknowledgment", options: { fontSize: 18, bold: true, color: ORANGE, breakLine: true } },
    { text: "This material is based upon work supported by the National Science Foundation " +
            "under Grant No. 2244052. The collaborative REU site is approved by and at no " +
            "cost to the National Science Foundation.",
      options: { fontSize: 15, color: WHITE, breakLine: true } },
  ],
  { x: MARGIN + (PW - 2 * MARGIN) * 0.58, y: fy + 0.1, w: (PW - 2 * MARGIN) * 0.42 - 0.3, h: FOOTER_H - 0.2, align: "left", valign: "middle" }
);

const out = path.join(__dirname, "pki_drone_poster.pptx");
pptx.writeFile({ fileName: out }).then((f) => console.log("Saved:", f));
