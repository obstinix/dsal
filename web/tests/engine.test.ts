import { readFileSync, readdirSync } from "node:fs";
import { describe, expect, it } from "vitest";
import { Engine, type Run } from "../src/engine";
import { readSource, statementLine, tokenize } from "../src/source";

const file = (path: string) => new URL(path, import.meta.url);
const engine = await Engine.load(readFileSync(file("../public/dsal.wasm")));
const sources = Object.fromEntries(
  readdirSync(file("../../src/algorithms")).map((name) => [name, readSource(readFileSync(file(`../../src/algorithms/${name}`), "utf8"))]),
);

function succeed(id: string, inputs: string[]): Run {
  const run = engine.run(id, inputs);
  if ("error" in run) throw new Error(run.error);
  return run;
}

describe.each(engine.algorithms)("$id", (algorithm) => {
  const run = succeed(algorithm.id, algorithm.fields.map((field) => field.example));

  it("points every step at a statement in the current source", () => {
    expect(run.steps.length).toBeGreaterThan(0);
    for (const step of run.steps) {
      const lines = sources[step.file]!;
      expect(lines[step.line - 1]?.text).toContain(step.points === "next" ? "t.before(" : "t.after(");
      const statement = lines[statementLine(lines, step) - 1]!;
      expect(statement.isTrace).toBe(false);
      expect(statement.text.trim(), `${step.file}:${step.line}`).not.toMatch(/^[{}]?$/);
    }
  });

  it("counts comparisons and writes from the steps", () => {
    expect(run.comparisons).toBe(run.steps.filter((step) => step.op === "compare").length);
    expect(run.writes).toBe(run.steps.filter((step) => step.op === "write").length);
  });
});

describe("engine", () => {
  it("sorts the visitor's input", () => {
    expect(succeed("quick-sort", ["5 -3 5 0"]).result).toBe("Sorted: -3 0 5 5");
  });

  it("passes text that needs escaping through unchanged", () => {
    expect(succeed("avl-dictionary", ['add é "x\\y", find é']).result).toContain('means "x\\y"');
  });

  it("reports bad input as a message", () => {
    expect(engine.run("quick-sort", ["1, two"])).toEqual({ error: "Values: 'two' is not a whole number" });
    expect(engine.run("missing", [])).toEqual({ error: "Unknown algorithm" });
  });

  it("stays usable over many runs", () => {
    for (let i = 0; i < 300; i++) succeed("optimal-bst", ["0.1 0.1 0.1 0.1 0.1 0.1 0.1 0.1"]);
    expect(succeed("max-heap", ["1 2 3"]).result).toBe("Max heap: 3 2 1. Largest: 3");
  });
});

describe("source display", () => {
  it("keeps every character when highlighting", () => {
    for (const lines of Object.values(sources)) {
      for (const { text } of lines) expect(tokenize(text).map((token) => token.text).join("")).toBe(text);
    }
  });
});
