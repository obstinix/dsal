// The execution strip: one mark per step, in the order the C++ code took them.

import { s } from "./dom";
import type { Step } from "./engine";

const heights = { read: 0.3, compare: 0.5, write: 1, done: 0.75 };

export function drawStrip(steps: Step[], className: string): SVGSVGElement {
  const paths = Object.entries(heights).map(([op, height]) => {
    const d = steps.map((step, i) => (step.op === op ? `M${i + 0.12} 1V${1 - height}h.76V1z` : "")).join("");
    return s("path", { class: op, d });
  });
  return s("svg", { class: className, viewBox: `0 0 ${Math.max(steps.length, 1)} 1`, preserveAspectRatio: "none", "aria-hidden": "true" }, ...paths);
}
