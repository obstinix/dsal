import "@fontsource-variable/familjen-grotesk";
import "@fontsource/spline-sans-mono/400.css";
import "@fontsource/spline-sans-mono/600.css";
import "./style.css";

import { h } from "./dom";
import { Engine, type Algorithm, type Run } from "./engine";
import { drawPanel } from "./panels";
import { readSource, statementLine, tokenize } from "./source";
import { drawStrip } from "./strip";

const repository = "https://github.com/obstinix/dsal";
const sources = Object.fromEntries(
  Object.entries(import.meta.glob<string>("../../src/algorithms/*.hpp", { query: "?raw", import: "default", eager: true })).map(
    ([path, text]) => [path.split("/").at(-1)!, readSource(text)],
  ),
);

const app = document.querySelector<HTMLElement>("#app")!;

function link(algorithm: Algorithm, inputs?: string[]) {
  const query = inputs ? `?${new URLSearchParams(inputs.map((text) => ["in", text]))}` : "";
  return `#/${algorithm.id}${query}`;
}

function start(engine: Engine) {
  const main = h("main", { id: "main", tabindex: -1 });
  const links = new Map<string, HTMLAnchorElement>();
  const picker = h("select", { id: "picker", change: () => (location.hash = `#/${picker.value}`) });
  const index = h("nav", { "aria-label": "Algorithms" });

  for (const category of new Set(engine.algorithms.map((a) => a.category))) {
    const members = engine.algorithms.filter((a) => a.category === category);
    picker.append(h("optgroup", { label: category }, ...members.map((a) => h("option", { value: a.id }, a.title))));
    index.append(
      h("h2", {}, category),
      h(
        "ul",
        {},
        ...members.map((a) => {
          const run = engine.run(a.id, a.fields.map((field) => field.example));
          const anchor = h("a", { href: link(a) }, h("span", {}, a.title), "steps" in run && drawStrip(run.steps, "signature"));
          links.set(a.id, anchor);
          return h("li", {}, anchor);
        }),
      ),
    );
  }

  app.replaceChildren(
    h("a", { class: "skip", href: "#main", click: (event) => (event.preventDefault(), main.focus()) }, "Skip to the algorithm"),
    h(
      "header",
      {},
      h("p", { class: "name" }, h("a", { href: "#/" }, "dsal")),
      h("p", { class: "about" }, `${engine.algorithms.length} algorithms you can step through. Every step comes from the C++ code itself, running in your browser.`),
      h("a", { href: repository }, "Source on GitHub"),
    ),
    h("div", { class: "picker" }, h("label", { for: "picker" }, "Algorithm"), picker),
    index,
    main,
  );

  let close = () => {};
  const route = () => {
    close();
    const [path = "", query = ""] = location.hash.replace(/^#\/?/, "").split("?");
    const algorithm = path === "" ? engine.algorithms.find((a) => a.id === "quick-sort") : engine.algorithms.find((a) => a.id === path);
    for (const [id, anchor] of links) {
      if (id === algorithm?.id) anchor.setAttribute("aria-current", "page");
      else anchor.removeAttribute("aria-current");
    }
    if (!algorithm) {
      picker.selectedIndex = -1;
      document.title = "Not found | dsal";
      main.replaceChildren(h("h1", {}, "No such algorithm"), h("p", {}, `There is no algorithm called “${path}”. Choose one from the list.`));
      return;
    }
    picker.value = algorithm.id;
    document.title = `${algorithm.title} | dsal`;
    const given = new URLSearchParams(query).getAll("in");
    const inputs = given.length === algorithm.fields.length ? given : algorithm.fields.map((field) => field.example);
    close = showAlgorithm(engine, algorithm, inputs, main);
  };
  addEventListener("hashchange", () => {
    route();
    scrollTo(0, 0);
  });
  route();
  const selected = links.get(picker.value);
  if (selected) index.scrollTop = selected.offsetTop - index.clientHeight / 2;
}

// Fills `main` and returns a function that stops playback and removes listeners.
function showAlgorithm(engine: Engine, algorithm: Algorithm, initial: string[], main: HTMLElement): () => void {
  let run: Run = { result: "", comparisons: 0, writes: 0, steps: [] };
  let current = 0;
  let timer = 0;
  let shownFile = "";

  const controls = algorithm.fields.map((field, i) => {
    const id = `input-${i}`;
    const value = initial[i]!;
    if (field.kind === "choice") {
      const select = h("select", { id, change: () => execute() }, ...field.options.map((option) => h("option", {}, option)));
      select.value = value;
      return select;
    }
    if (field.kind === "lines") {
      const area = h("textarea", { id, rows: 8, spellcheck: "false" });
      area.value = value;
      return area;
    }
    return h("input", { id, value, autocomplete: "off", spellcheck: "false" });
  });
  const problem = h("p", { class: "problem", role: "alert" });
  const form = h(
    "form",
    { submit: (event) => (event.preventDefault(), execute()) },
    ...algorithm.fields.map((field, i) => h("div", { class: `field ${field.kind}` }, h("label", { for: `input-${i}` }, field.label), controls[i]!)),
    h(
      "div",
      { class: "actions" },
      h("button", { class: "primary", type: "submit" }, "Run"),
      h(
        "button",
        {
          type: "button",
          click: () => {
            controls.forEach((control, i) => (control.value = algorithm.fields[i]!.example));
            execute();
          },
        },
        "Restore example",
      ),
    ),
    problem,
  );

  const strip = h("div", { class: "marks" });
  const scrubber = h("input", { type: "range", min: 1, value: 1, "aria-label": "Step", input: () => (pause(), show(Number(scrubber.value) - 1)) });
  const back = h("button", { type: "button", click: () => (pause(), show(current - 1)) }, "Back");
  const next = h("button", { type: "button", click: () => (pause(), show(current + 1)) }, "Next");
  const play = h("button", { type: "button", class: "primary", click: () => (timer ? pause() : resume()) }, "Play");
  const speed = h("select", { id: "speed", change: () => timer && resume() }, h("option", { value: 1400 }, "Slow"), h("option", { value: 700, selected: true }, "Normal"), h("option", { value: 200 }, "Fast"));
  const position = h("p", { class: "position" });
  const note = h("p", { class: "note", "aria-live": "polite" });
  const stage = h("div", { class: "stage" });
  const output = h("pre", {});
  const measured = h("p", { class: "measured" });
  const execution = h(
    "div",
    { class: "execution" },
    h(
      "div",
      { class: "controls" },
      h("div", { class: "strip" }, strip, scrubber),
      h("div", { class: "transport" }, back, play, next, h("label", { class: "speed" }, "Speed ", speed), position),
    ),
    note,
    stage,
    h("section", { class: "output" }, h("h2", {}, "Output"), output, measured),
  );

  const fileName = h("a", {});
  const code = h("code", {});
  const codeBox = h("pre", { tabindex: 0, "aria-label": "C++ source" }, code);
  const traceToggle = h("input", { type: "checkbox", id: "trace", change: () => codeBox.classList.toggle("with-trace", traceToggle.checked) });
  const copy = h("button", { type: "button", click: copySource }, "Copy");
  const source = h(
    "section",
    { class: "source", "aria-label": "Source" },
    h("div", { class: "source-head" }, h("h2", {}, fileName), h("label", {}, traceToggle, " Show trace calls"), copy),
    codeBox,
    h("p", { class: "source-note" }, "The marked line produced the state you see. Lines that only record steps are hidden."),
  );

  main.replaceChildren(
    h("div", { class: "intro" }, h("h1", {}, algorithm.title), h("p", {}, algorithm.explanation), h("dl", {}, h("dt", {}, "Time"), h("dd", {}, algorithm.time), h("dt", {}, "Extra space"), h("dd", {}, algorithm.space))),
    form,
    execution,
    source,
  );

  function execute() {
    pause();
    const inputs = controls.map((control) => control.value);
    let answer: ReturnType<Engine["run"]>;
    try {
      answer = engine.run(algorithm.id, inputs);
    } catch (error) {
      console.error(error);
      answer = { error: "The C++ code stopped unexpectedly. Reload the page and try different input." };
    }
    const failed = "error" in answer;
    problem.textContent = "error" in answer ? answer.error : "";
    execution.classList.toggle("stale", failed);
    execution.inert = failed;
    if ("error" in answer) {
      if (shownFile === "") showSource(algorithm.file, 0);
      return;
    }

    run = answer;
    const isExample = inputs.every((text, i) => text === algorithm.fields[i]!.example);
    history.replaceState(null, "", link(algorithm, isExample ? undefined : inputs));
    strip.replaceChildren(drawStrip(run.steps, "full"));
    scrubber.max = String(Math.max(run.steps.length, 1));
    scrubber.disabled = run.steps.length < 2;
    play.disabled = run.steps.length < 2;
    output.textContent = run.result;
    measured.textContent = `${count(run.comparisons, "compare step")}, ${count(run.writes, "write step")}`;
    stage.style.minHeight = "";
    show(0);
  }

  function show(step: number) {
    const total = run.steps.length;
    if (total === 0) {
      current = 0;
      position.textContent = "No steps";
      note.textContent = "This input is already solved, so the code had nothing to do.";
      stage.replaceChildren();
      back.disabled = next.disabled = true;
      showSource(algorithm.file, 0);
      return;
    }
    current = Math.min(Math.max(step, 0), total - 1);
    const state = run.steps[current]!;
    scrubber.value = String(current + 1);
    scrubber.setAttribute("aria-valuetext", `Step ${current + 1} of ${total}: ${state.note}`);
    strip.style.setProperty("--at", String((current + 1) / total));
    position.textContent = `Step ${current + 1} of ${total}`;
    back.disabled = current === 0;
    next.disabled = current === total - 1;
    note.textContent = state.note;
    note.className = `note ${state.op}`;

    const scrolled = [...stage.querySelectorAll(".scroll")].map((box) => box.scrollLeft);
    const asBars = algorithm.category === "Sorting" || algorithm.category === "Searching";
    stage.replaceChildren(...state.panels.map((panel) => drawPanel(panel, asBars && panel.type === "row" && panel.title === "Array")));
    stage.querySelectorAll(".scroll").forEach((box, i) => (box.scrollLeft = scrolled[i] ?? 0));
    // Growing only, so the controls and the source do not jump while playing.
    stage.style.minHeight = `${Math.max(stage.offsetHeight, parseFloat(stage.style.minHeight) || 0)}px`;

    showSource(state.file, statementLine(sources[state.file]!, state));
  }

  function showSource(file: string, line: number) {
    if (file !== shownFile) {
      shownFile = file;
      fileName.textContent = file;
      fileName.setAttribute("href", `${repository}/blob/main/src/algorithms/${file}`);
      code.replaceChildren(
        ...sources[file]!.map(({ number, text, isTrace }) =>
          h("span", { class: `line${isTrace ? " trace" : ""}`, "data-line": number }, h("span", { class: "gutter" }, String(number)), h("span", { class: "text" }, ...tokenize(text).map((token) => (token.kind ? h("span", { class: token.kind }, token.text) : token.text)), "\n")),
        ),
      );
      codeBox.scrollTop = 0;
    }
    code.querySelector(".current")?.classList.remove("current");
    const marked = code.querySelector<HTMLElement>(`[data-line="${line}"]`);
    if (!marked) return;
    marked.classList.add("current");
    const top = marked.offsetTop - codeBox.offsetTop;
    const visible = top > codeBox.scrollTop + 30 && top < codeBox.scrollTop + codeBox.clientHeight - 60;
    if (!visible) codeBox.scrollTop = top - codeBox.clientHeight / 2;
  }

  function resume() {
    clearInterval(timer);
    if (current >= run.steps.length - 1) show(0);
    play.textContent = "Pause";
    note.setAttribute("aria-live", "off");
    timer = window.setInterval(() => {
      show(current + 1);
      if (current >= run.steps.length - 1) pause();
    }, Number(speed.value));
  }

  function pause() {
    clearInterval(timer);
    timer = 0;
    play.textContent = "Play";
    note.setAttribute("aria-live", "polite");
  }

  async function copySource() {
    const text = sources[shownFile]!.map((line) => line.text).join("\n") + "\n";
    try {
      await navigator.clipboard.writeText(text);
      copy.textContent = "Copied";
    } catch {
      copy.textContent = "Copy failed";
    }
    setTimeout(() => (copy.textContent = "Copy"), 1800);
  }

  execute();
  return pause;
}

const count = (n: number, noun: string) => `${n} ${noun}${n === 1 ? "" : "s"}`;

async function load() {
  app.replaceChildren(h("p", { class: "loading" }, "Loading the algorithms…"));
  try {
    const response = await fetch(`${import.meta.env.BASE_URL}dsal.wasm`);
    if (!response.ok) throw new Error(`dsal.wasm: HTTP ${response.status}`);
    start(await Engine.load(await response.arrayBuffer()));
  } catch (error) {
    console.error(error);
    app.replaceChildren(
      h("div", { class: "loading", role: "alert" }, h("p", {}, "The algorithms could not be loaded. Check your connection and try again."), h("button", { type: "button", class: "primary", click: load }, "Try again")),
    );
  }
}

load();
