import { defineConfig } from "vite";

export default defineConfig({
  // The site shows the library's own source files, which live one level up.
  server: { fs: { allow: [".."] } },
});
