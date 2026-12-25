// Loads the C++ library and exchanges text with it.

export type Mark = [index: number, kind: string];

export interface TreeNode {
  label: string;
  mark: string;
  children: (TreeNode | null)[];
}

export type Panel =
  | { type: "row"; title: string; linked: boolean; cells: string[]; marks: Mark[]; pointers: [string, number][] }
  | { type: "table"; title: string; columns: string[]; rows: string[][]; marks: [number, number, string][] }
  | { type: "tree"; title: string; roots: TreeNode[] }
  | { type: "graph"; title: string; weighted: boolean; nodes: string[]; edges: [number, number, number][]; nodeMarks: Mark[]; edgeMarks: Mark[] };

export interface Step {
  op: "read" | "compare" | "write" | "done";
  note: string;
  file: string;
  line: number;
  points: "next" | "previous";
  panels: Panel[];
}

export interface Run {
  result: string;
  comparisons: number;
  writes: number;
  steps: Step[];
}

export interface Field {
  label: string;
  kind: "line" | "lines" | "choice";
  example: string;
  options: string[];
}

export interface Algorithm {
  id: string;
  title: string;
  category: string;
  file: string;
  time: string;
  space: string;
  explanation: string;
  fields: Field[];
}

interface Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  reserve(size: number): number;
  catalogue(): number;
  run(): number;
}

export class Engine {
  readonly algorithms: Algorithm[];

  private constructor(private readonly wasm: Exports) {
    this.algorithms = JSON.parse(this.text(wasm.catalogue()));
  }

  static async load(bytes: BufferSource): Promise<Engine> {
    let wasm: Exports;
    // The library does no real input or output, but the C++ runtime still links these calls.
    const wasi = {
      fd_close: () => 0,
      fd_seek: () => 0,
      fd_write: (_fd: number, vectors: number, count: number, written: number) => {
        const view = new DataView(wasm.memory.buffer);
        let total = 0;
        for (let i = 0; i < count; i++) total += view.getUint32(vectors + 8 * i + 4, true);
        view.setUint32(written, total, true);
        return 0;
      },
      environ_get: () => 0,
      environ_sizes_get: (count: number, size: number) => {
        const view = new DataView(wasm.memory.buffer);
        view.setUint32(count, 0, true);
        view.setUint32(size, 0, true);
        return 0;
      },
      proc_exit: (code: number) => {
        throw new Error(`The C++ code stopped with exit code ${code}`);
      },
    };
    const { instance } = await WebAssembly.instantiate(bytes, { wasi_snapshot_preview1: wasi });
    wasm = instance.exports as unknown as Exports;
    wasm._initialize();
    return new Engine(wasm);
  }

  run(id: string, inputs: string[]): Run | { error: string } {
    const message = new TextEncoder().encode([id, ...inputs.map((text) => text.replaceAll("\x1f", " "))].join("\x1f"));
    const address = this.wasm.reserve(message.length);
    new Uint8Array(this.wasm.memory.buffer).set(message, address);
    return JSON.parse(this.text(this.wasm.run()));
  }

  private text(address: number): string {
    const memory = new Uint8Array(this.wasm.memory.buffer);
    return new TextDecoder().decode(memory.subarray(address, memory.indexOf(0, address)));
  }
}
