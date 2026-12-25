// Compiles the C++ library to web/public/dsal.wasm with Zig's bundled Clang (pip install ziglang).
import { spawnSync } from "node:child_process";
import { mkdirSync, statSync } from "node:fs";
import { fileURLToPath } from "node:url";

const root = fileURLToPath(new URL("..", import.meta.url));
const output = "web/public/dsal.wasm";
const python = process.env.PYTHON ?? "python";

mkdirSync(new URL("../web/public/", import.meta.url), { recursive: true });
const build = spawnSync(
  python,
  ["-m", "ziglang", "c++", "-target", "wasm32-wasi", "-mexec-model=reactor", "-std=c++20", "-Oz", "-fno-exceptions",
    "-Wall", "-Wextra", "-Werror", "-s", "src/wasm.cpp", "src/registry.cpp", "-o", output],
  { cwd: root, stdio: "inherit" },
);
if (build.error) throw build.error;
if (build.status !== 0) process.exit(build.status ?? 1);
console.log(`${output}: ${(statSync(new URL(`../${output}`, import.meta.url)).size / 1024).toFixed(0)} KB`);
