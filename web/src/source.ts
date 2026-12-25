// Prepares C++ source for display and finds the statement a step refers to.

import type { Step } from "./engine";

export interface SourceLine {
  number: number;
  text: string;
  isTrace: boolean;
}

export function readSource(text: string): SourceLine[] {
  return text
    .replace(/\n$/, "")
    .split("\n")
    .map((line, i) => ({ number: i + 1, text: line, isTrace: /^\s*t\.(before|after)\(|\/\/ trace$/.test(line) }));
}

// A trace call sits next to the statement it describes: `before` precedes it, `after` follows it.
export function statementLine(lines: SourceLine[], step: Pick<Step, "line" | "points">): number {
  const direction = step.points === "next" ? 1 : -1;
  let number = step.line;
  while (lines[number - 1]?.isTrace) number += direction;
  return number;
}

export interface Token {
  kind: "" | "comment" | "string" | "number" | "keyword";
  text: string;
}

const pattern =
  /(\/\/.*)|("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|(?<=#include )<[a-z]+>)|\b(\d+(?:\.\d+)?)\b|(#\w+|\b(?:auto|bool|break|case|char|class|const|continue|default|double|else|explicit|false|for|if|inline|int|mutable|namespace|nullptr|private|public|return|static|static_cast|struct|switch|template|true|using|void|while)\b)/g;

export function tokenize(line: string): Token[] {
  const tokens: Token[] = [];
  let end = 0;
  for (const match of line.matchAll(pattern)) {
    if (match.index > end) tokens.push({ kind: "", text: line.slice(end, match.index) });
    const kind = match[1] ? "comment" : match[2] ? "string" : match[3] ? "number" : "keyword";
    tokens.push({ kind, text: match[0] });
    end = match.index + match[0].length;
  }
  if (end < line.length) tokens.push({ kind: "", text: line.slice(end) });
  return tokens;
}
