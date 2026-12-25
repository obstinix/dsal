// Draws the states recorded by the C++ code.

import { h, s } from "./dom";
import type { Mark, Panel, TreeNode } from "./engine";

const kindOf = (marks: Mark[], index: number) => marks.findLast(([i]) => i === index)?.[1] ?? "";

export function drawPanel(panel: Panel, asBars: boolean): HTMLElement {
  const content =
    panel.type === "row" ? drawRow(panel, asBars)
    : panel.type === "table" ? drawTable(panel)
    : panel.type === "tree" ? drawTree(panel.roots)
    : drawGraph(panel);
  return h("section", { class: "panel" }, h("h2", {}, panel.title), content);
}

function drawRow(panel: Extract<Panel, { type: "row" }>, asBars: boolean) {
  if (panel.cells.length === 0) return h("p", { class: "empty" }, "Empty");
  const values = panel.cells.map(Number);
  const low = Math.min(0, ...values);
  const span = Math.max(1, Math.max(...values) - low);
  return h(
    "ol",
    { class: `row${panel.linked ? " linked" : ""}`, tabindex: 0, "aria-label": panel.title },
    ...panel.cells.map((cell, i) =>
      h(
        "li",
        {},
        asBars && h("span", { class: `bar ${kindOf(panel.marks, i)}`, style: `height:${4 + (72 * (values[i]! - low)) / span}px` }),
        h("span", { class: `cell ${kindOf(panel.marks, i)}${cell === "" ? " free" : ""}` }, cell === " " ? "\u00a0" : cell),
        ...panel.pointers.filter(([, at]) => at === i).map(([name]) => h("span", { class: "pointer" }, name)),
      ),
    ),
  );
}

function drawTable(panel: Extract<Panel, { type: "table" }>) {
  const kind = (r: number, c: number) => panel.marks.find(([row, column]) => row === r && column === c)?.[2] ?? "";
  return h(
    "div",
    { class: "scroll", tabindex: 0, role: "group", "aria-label": panel.title },
    h(
      "table",
      {},
      h("thead", {}, h("tr", {}, ...panel.columns.map((name) => h("th", { scope: "col" }, name)))),
      h("tbody", {}, ...panel.rows.map((cells, r) => h("tr", {}, ...cells.map((cell, c) => h("td", { class: kind(r, c) }, cell))))),
    ),
    panel.rows.length === 0 && h("p", { class: "empty" }, "No records"),
  );
}

interface Placed {
  node: TreeNode;
  x: number;
  y: number;
}

const letter = 8.6;
const levelHeight = 58;

function svgBox(kind: string, width: number, height: number, label: string, ...children: SVGElement[]) {
  return h(
    "div",
    { class: "scroll", tabindex: 0, role: "group", "aria-label": label },
    s("svg", { class: kind, viewBox: `0 0 ${width} ${height}`, width, height, role: "img", "aria-label": label }, ...children),
  );
}

function drawTree(roots: TreeNode[]) {
  if (roots.length === 0) return h("p", { class: "empty" }, "Empty");
  const nodes: Placed[] = [];
  const links: [Placed, Placed][] = [];
  const longest = (node: TreeNode): number => Math.max(node.label.length, ...node.children.map((c) => (c ? longest(c) : 0)));
  const nodeWidth = Math.max(36, Math.max(...roots.map(longest)) * letter + 18);
  const gap = 12;

  // Leaves take one column each and parents sit above the middle of their children. A missing child
  // of a binary node keeps half a column free, so left and right stay distinguishable.
  const place = (node: TreeNode, left: number, depth: number): [placed: Placed, width: number] => {
    let width = 0;
    const slots: number[] = [];
    const children: Placed[] = [];
    for (const child of node.children) {
      if (child) {
        const [placed, childWidth] = place(child, left + width, depth + 1);
        children.push(placed);
        slots.push(placed.x);
        width += childWidth;
      } else {
        const free = (nodeWidth + gap) / 2;
        slots.push(left + width + free / 2);
        width += free;
      }
    }
    width = Math.max(width, nodeWidth + gap);
    const x = slots.length ? (slots[0]! + slots.at(-1)!) / 2 : left + width / 2;
    const placed = { node, x, y: 20 + depth * levelHeight };
    nodes.push(placed);
    for (const child of children) links.push([placed, child]);
    return [placed, width];
  };

  let width = 0;
  for (const root of roots) width += place(root, width, 0)[1];
  // A node above a lopsided subtree can stick out past the columns below it.
  const shift = Math.max(0, ...nodes.map((n) => nodeWidth / 2 + 2 - n.x));
  width = Math.max(width, ...nodes.map((n) => n.x + nodeWidth / 2 + 2)) + shift;
  const height = Math.max(...nodes.map((n) => n.y)) + 22;

  return svgBox(
    "tree",
    width,
    height,
    `Tree: ${describe(roots)}`,
    s(
      "g",
      { transform: `translate(${shift} 0)` },
      ...links.map(([from, to]) => s("line", { class: "link", x1: from.x, y1: from.y + 16, x2: to.x, y2: to.y - 16 })),
      ...nodes.map(({ node, x, y }) => box(node.label, node.mark, x, y, nodeWidth)),
    ),
  );
}

const describe = (nodes: (TreeNode | null)[]): string =>
  nodes.map((n) => (n ? n.label + (n.children.length ? ` (${describe(n.children)})` : "") : "none")).join(", ");

function box(label: string, kind: string, x: number, y: number, width: number) {
  return s(
    "g",
    { class: `node ${kind}` },
    s("rect", { x: x - width / 2, y: y - 16, width, height: 32, rx: 3 }),
    s("text", { x, y: y + 5, "text-anchor": "middle" }, label),
  );
}

function drawGraph(panel: Extract<Panel, { type: "graph" }>) {
  const width = 520;
  const height = 330;
  const at = panel.nodes.map((_, i) => {
    const angle = (2 * Math.PI * i) / panel.nodes.length - Math.PI / 2;
    return { x: width / 2 + 195 * Math.cos(angle), y: height / 2 + 138 * Math.sin(angle) };
  });
  return svgBox(
    "graph",
    width,
    height,
    `Graph with nodes ${panel.nodes.join(", ")}`,
    ...panel.edges.map(([from, to], i) =>
      s("line", { class: `edge ${kindOf(panel.edgeMarks, i)}`, x1: at[from]!.x, y1: at[from]!.y, x2: at[to]!.x, y2: at[to]!.y }),
    ),
    ...(panel.weighted
      ? panel.edges.map(([from, to, weight]) => {
          // Off-centre, so the labels of crossing diagonals do not cover each other.
          const x = at[from]!.x * 0.58 + at[to]!.x * 0.42;
          const y = at[from]!.y * 0.58 + at[to]!.y * 0.42;
          const half = 6 + String(weight).length * 4.5;
          return s("g", { class: "weight" }, s("rect", { x: x - half, y: y - 10, width: 2 * half, height: 20 }), s("text", { x, y: y + 5, "text-anchor": "middle" }, String(weight)));
        })
      : []),
    ...panel.nodes.map((name, i) => box(name, kindOf(panel.nodeMarks, i), at[i]!.x, at[i]!.y, Math.max(36, name.length * letter + 18))),
  );
}
