#pragma once
// Turns text typed by a user into checked values. Every reader reports problems through Trace::fail
// and returns a harmless value, so callers only need to look at `t.error()` once.

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdlib>
#include <string>
#include <vector>

#include "algorithms/book_index.hpp"
#include "algorithms/graph.hpp"
#include "algorithms/record_file.hpp"
#include "trace.hpp"

namespace dsal {

inline std::string trim(const std::string& text) {
    std::size_t from = text.find_first_not_of(" \t\r\n");
    if (from == std::string::npos) return "";
    return text.substr(from, text.find_last_not_of(" \t\r\n") - from + 1);
}

inline std::vector<std::string> split(const std::string& text, const std::string& separators) {
    std::vector<std::string> parts;
    std::string part;
    for (char c : text + separators[0]) {
        if (separators.find(c) == std::string::npos) {
            part += c;
        } else {
            if (!trim(part).empty()) parts.push_back(trim(part));
            part.clear();
        }
    }
    return parts;
}

template <class Number>
bool parseNumber(const std::string& text, Number& value) {
    auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size();
}

struct Limits {
    int low = -9999;
    int high = 9999;
    int least = 1;
    int most = 24;
};

inline int readInt(const std::string& text, const std::string& what, int low, int high, Trace& t) {
    int value = 0;
    if (!parseNumber(trim(text), value)) {
        t.fail(what + ": '" + trim(text) + "' is not a whole number");
    } else if (value < low || value > high) {
        t.fail(what + " must be between " + str(low) + " and " + str(high));
    }
    return value;
}

inline void checkCount(std::size_t count, const std::string& what, const Limits& limits, Trace& t) {
    int n = static_cast<int>(count);
    if (n < limits.least) t.fail(what + ": enter at least " + str(limits.least));
    if (n > limits.most) t.fail(what + ": enter at most " + str(limits.most) + ", so the steps stay readable");
}

inline std::vector<int> readInts(const std::string& text, const std::string& what, const Limits& limits, Trace& t) {
    std::vector<int> values;
    for (const std::string& part : split(text, ", \t\r\n")) values.push_back(readInt(part, what, limits.low, limits.high, t));
    checkCount(values.size(), what, limits, t);
    return values;
}

inline std::vector<int> readSet(const std::string& text, const std::string& what, Trace& t) {
    std::vector<int> unique;
    for (int value : readInts(text, what, {-9999, 9999, 0, 16}, t)) {
        if (std::find(unique.begin(), unique.end(), value) == unique.end()) unique.push_back(value);
    }
    return unique;
}

inline std::vector<double> readProbabilities(const std::string& text, Trace& t) {
    std::vector<double> values;
    double total = 0;
    for (const std::string& part : split(text, ", \t\r\n")) {
        double value = 0;
        std::size_t dots = std::count(part.begin(), part.end(), '.');
        bool plain = dots <= 1 && part.size() <= 12 && part.size() > dots &&
                     part.find_first_not_of("0123456789.") == std::string::npos;
        if (plain) {
            value = std::strtod(part.c_str(), nullptr);
        } else {
            t.fail("Probabilities: '" + part + "' is not a number between 0 and 1");
        }
        values.push_back(value);
        total += value;
    }
    checkCount(values.size(), "Probabilities", {0, 0, 1, 8}, t);
    if (total > 1 + 1e-9) t.fail("Probabilities add up to " + str(total) + ", which is more than 1");
    return values;
}

// "A-B, B-C" or, when weighted, "A-B:4, B-C:2".
inline Graph readGraph(const std::string& text, bool weighted, Trace& t) {
    Graph graph;
    auto nodeIndex = [&](const std::string& name) {
        auto found = std::find(graph.names.begin(), graph.names.end(), name);
        if (found == graph.names.end()) {
            graph.names.push_back(name);
            return graph.size() - 1;
        }
        return static_cast<int>(found - graph.names.begin());
    };
    const std::string format = weighted ? "A-B:4" : "A-B";
    for (const std::string& part : split(text, ",\r\n")) {
        std::string ends = part;
        int weight = 1;
        if (weighted) {
            std::size_t colon = part.find(':');
            if (colon == std::string::npos) {
                t.fail("Edge '" + part + "' needs a cost, as in " + format);
                return graph;
            }
            ends = part.substr(0, colon);
            weight = readInt(part.substr(colon + 1), "Cost of " + ends, 0, 9999, t);
        }
        std::size_t dash = ends.find('-');
        std::string a = trim(ends.substr(0, dash));
        std::string b = dash == std::string::npos ? "" : trim(ends.substr(dash + 1));
        if (a.empty() || b.empty() || b.find('-') != std::string::npos) {
            t.fail("Edge '" + part + "' is not in the form " + format);
            return graph;
        }
        if (a == b) t.fail("Edge '" + part + "' connects a node to itself");
        if (a.size() > 12 || b.size() > 12) t.fail("Node names can have at most 12 characters");
        int from = nodeIndex(a);
        int to = nodeIndex(b);
        for (const Edge& edge : graph.edges) {
            if ((edge.from == from && edge.to == to) || (edge.from == to && edge.to == from)) {
                t.fail("The edge between " + a + " and " + b + " is listed twice");
            }
        }
        graph.edges.push_back({from, to, weight});
    }
    if (graph.edges.empty()) t.fail("Enter at least one edge, as in " + format);
    if (graph.size() > 12) t.fail("Use at most 12 nodes, so the graph stays readable");
    return graph;
}

inline int readNode(const Graph& graph, const std::string& text, Trace& t) {
    auto found = std::find(graph.names.begin(), graph.names.end(), trim(text));
    if (found != graph.names.end()) return static_cast<int>(found - graph.names.begin());
    t.fail("Start node '" + trim(text) + "' is not in the graph");
    return 0;
}

// Splits an infix expression into tokens and checks its grammar.
inline std::vector<std::string> readInfix(const std::string& text, Trace& t) {
    std::vector<std::string> tokens;
    int open = 0;
    bool wantOperand = true;
    for (std::size_t i = 0; i < text.size();) {
        unsigned char c = text[i];
        if (std::isspace(c)) {
            i++;
            continue;
        }
        const std::string at = " at position " + str(static_cast<int>(i) + 1);
        std::string token(1, text[i]);
        if (std::isalnum(c)) {
            std::size_t end = i + 1;
            if (std::isdigit(c)) {
                while (end < text.size() && std::isdigit(static_cast<unsigned char>(text[end]))) end++;
            }
            token = text.substr(i, end - i);
            if (!wantOperand) t.fail("An operator is missing before '" + token + "'" + at);
            wantOperand = false;
        } else if (c == '(') {
            if (!wantOperand) t.fail("An operator is missing before '('" + at);
            open++;
        } else if (c == ')') {
            if (open == 0) t.fail("')'" + at + " has no matching '('");
            if (wantOperand) t.fail("An operand is missing before ')'" + at);
            open--;
        } else if (std::string("+-*/^").find(text[i]) != std::string::npos) {
            if (wantOperand) t.fail("An operand is missing before '" + token + "'" + at);
            wantOperand = true;
        } else {
            t.fail("Unexpected character" + at);
        }
        if (!t.error().empty()) return tokens;
        tokens.push_back(token);
        i += token.size();
    }
    if (tokens.empty()) t.fail("Enter an expression");
    if (open > 0) t.fail("A '(' is never closed");
    if (wantOperand) t.fail("The expression ends without an operand");
    if (tokens.size() > 30) t.fail("Use at most 30 tokens, so the steps stay readable");
    return tokens;
}

inline std::vector<std::string> readPostfix(const std::string& text, Trace& t) {
    std::vector<std::string> tokens = split(text, ", \t\r\n");
    for (const std::string& token : tokens) {
        int value = 0;
        bool isOperator = token.size() == 1 && std::string("+-*/^").find(token) != std::string::npos;
        if (!isOperator && !parseNumber(token, value)) t.fail("'" + token + "' is neither a whole number nor one of + - * / ^");
    }
    checkCount(tokens.size(), "Expression", {0, 0, 1, 30}, t);
    return tokens;
}

inline std::vector<OutlineLine> readOutline(const std::string& text, Trace& t) {
    std::vector<OutlineLine> lines;
    int number = 0;
    for (std::size_t from = 0; from <= text.size();) {
        std::size_t to = std::min(text.find('\n', from), text.size());
        std::string line = text.substr(from, to - from);
        from = to + 1;
        number++;
        if (trim(line).empty()) continue;
        std::size_t spaces = line.find_first_not_of(' ');
        int deepest = lines.empty() ? 0 : lines.back().depth + 1;
        int depth = static_cast<int>(spaces / 2);
        if (line[spaces] == '\t' || spaces % 2) t.fail("Line " + str(number) + ": indent with two spaces per level");
        if (depth > deepest) t.fail("Line " + str(number) + " skips a level of indentation");
        if (depth > 3) t.fail("Line " + str(number) + ": use at most four levels");
        if (trim(line).size() > 24) t.fail("Line " + str(number) + ": titles can have at most 24 characters");
        lines.push_back({depth, trim(line)});
    }
    checkCount(lines.size(), "Outline", {0, 0, 1, 16}, t);
    return lines;
}

struct Command {
    std::string name;
    std::vector<std::string> words;
};

// "add 1 Asha Pune, find 1": commands separated by commas or line breaks.
inline std::vector<Command> readCommands(const std::string& text, Trace& t) {
    std::vector<Command> commands;
    for (const std::string& part : split(text, ",\r\n")) {
        std::vector<std::string> words = split(part, " \t");
        std::string name = words[0];
        words.erase(words.begin());
        commands.push_back({name, words});
    }
    checkCount(commands.size(), "Operations", {0, 0, 1, 20}, t);
    return commands;
}

// Checks a command's word count. `usage` is shown when it does not match.
inline bool expect(const Command& command, std::size_t words, const std::string& usage, Trace& t) {
    if (command.words.size() == words) return true;
    t.fail("Write '" + command.name + "' as: " + usage);
    return false;
}

inline Record readRecordCommand(const Command& command, Trace& t) {
    if (!expect(command, 3, command.name + " <id> <name> <city>", t)) return {};
    Record record{readInt(command.words[0], "Id", 0, 9999, t), command.words[1], command.words[2]};
    if (record.name.size() > Record::textSize || record.city.size() > Record::textSize) {
        t.fail("Names and cities can have at most " + str(Record::textSize) + " bytes");
    }
    return record;
}

}  // namespace dsal
