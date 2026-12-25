#pragma once
// Records what an algorithm does, step by step, as JSON.
//
// `before` announces the next statement and `after` reports the previous one. Each step stores its
// own source line, so a viewer can point at the exact statement that produced a state.

#include <cmath>
#include <cstdio>
#include <source_location>
#include <string>
#include <utility>
#include <vector>

namespace dsal {

enum class Op { Read, Compare, Write, Done };

struct Mark {
    int index;
    const char* kind;  // "active", "compare", "write", "done" or "muted"
};

struct Pointer {
    std::string name;
    int index;
};

struct CellMark {
    int row;
    int column;
    const char* kind;
};

struct Panel {
    std::string json;
};

inline std::string str(int value) { return std::to_string(value); }
inline std::string str(char value) { return std::string(1, value); }
inline std::string str(const std::string& value) { return value; }
inline std::string str(double value) {
    if (std::isinf(value)) return "inf";
    char buffer[40];
    std::snprintf(buffer, sizeof buffer, "%.6g", value);
    return buffer;
}

inline std::string quote(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c < 0x20) {
            char buffer[8];
            std::snprintf(buffer, sizeof buffer, "\\u%04x", c);
            out += buffer;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out + "\"";
}

template <class Items, class Format>
std::string jsonArray(const Items& items, Format format) {
    std::string out = "[";
    bool first = true;
    for (const auto& item : items) {
        if (!first) out += ',';
        first = false;
        out += format(item);
    }
    return out + "]";
}

template <class Items>
std::string join(const Items& items, const std::string& separator = " ") {
    std::string out;
    for (const auto& item : items) {
        if (!out.empty()) out += separator;
        out += str(item);
    }
    return out;
}

inline std::string marksJson(const std::vector<Mark>& marks) {
    return jsonArray(marks, [](const Mark& m) { return "[" + str(m.index) + "," + quote(m.kind) + "]"; });
}

// A row of cells: an array, stack, queue or, with `linked`, a chain of nodes.
template <class Items>
Panel row(const std::string& title, const Items& cells, const std::vector<Mark>& marks = {},
          const std::vector<Pointer>& pointers = {}, bool linked = false) {
    return {"{\"type\":\"row\",\"title\":" + quote(title) + ",\"linked\":" + (linked ? "true" : "false") +
            ",\"cells\":" + jsonArray(cells, [](const auto& cell) { return quote(str(cell)); }) +
            ",\"marks\":" + marksJson(marks) + ",\"pointers\":" +
            jsonArray(pointers, [](const Pointer& p) { return "[" + quote(p.name) + "," + str(p.index) + "]"; }) +
            "}"};
}

inline Panel table(const std::string& title, const std::vector<std::string>& columns,
                   const std::vector<std::vector<std::string>>& rows, const std::vector<CellMark>& marks = {}) {
    auto cells = [](const std::vector<std::string>& items) { return jsonArray(items, quote); };
    return {"{\"type\":\"table\",\"title\":" + quote(title) + ",\"columns\":" + cells(columns) +
            ",\"rows\":" + jsonArray(rows, cells) + ",\"marks\":" + jsonArray(marks, [](const CellMark& m) {
                return "[" + str(m.row) + "," + str(m.column) + "," + quote(m.kind) + "]";
            }) + "}"};
}

// Marks positions `from` up to but not including `to`.
inline std::vector<Mark> range(int from, std::size_t to, const char* kind) {
    std::vector<Mark> marks;
    for (int i = from; i < static_cast<int>(to); i++) marks.push_back({i, kind});
    return marks;
}

inline std::vector<Mark> with(std::vector<Mark> marks, const std::vector<Mark>& more) {
    marks.insert(marks.end(), more.begin(), more.end());
    return marks;
}

inline std::vector<Mark> outside(int low, int high, std::size_t size) {
    return with(range(0, low, "muted"), range(high + 1, size, "muted"));
}

struct NodeMark {
    const void* node;
    const char* kind;
};

// Works for any binary node with `left`, `right` and a `label()`, held by raw or smart pointers.
template <class NodePointer>
std::string binaryNodeJson(const NodePointer& node, const std::vector<NodeMark>& marks) {
    if (!node) return "null";
    std::string kind;
    for (const NodeMark& mark : marks) {
        if (mark.node == &*node) kind = mark.kind;
    }
    std::string children = "[]";
    if (node->left || node->right) {
        children = "[" + binaryNodeJson(node->left, marks) + "," + binaryNodeJson(node->right, marks) + "]";
    }
    return "{\"label\":" + quote(node->label()) + ",\"mark\":" + quote(kind) + ",\"children\":" + children + "}";
}

template <class NodePointer>
Panel tree(const std::string& title, const NodePointer& root, const std::vector<NodeMark>& marks = {}) {
    return {"{\"type\":\"tree\",\"title\":" + quote(title) + ",\"roots\":[" +
            (root ? binaryNodeJson(root, marks) : "") + "]}"};
}

class Trace {
public:
    void before(Op op, const std::string& note, const std::vector<Panel>& panels,
                std::source_location where = std::source_location::current()) {
        record(op, note, panels, "next", where);
    }

    void after(Op op, const std::string& note, const std::vector<Panel>& panels,
               std::source_location where = std::source_location::current()) {
        record(op, note, panels, "previous", where);
    }

    void result(const std::string& text) { result_ = text; }

    void fail(const std::string& message) {
        if (error_.empty()) error_ = message;
    }

    const std::string& error() const { return error_; }
    const std::string& result() const { return result_; }
    const std::vector<std::string>& notes() const { return notes_; }
    int comparisons() const { return comparisons_; }
    int writes() const { return writes_; }

    std::string json() const {
        if (!error_.empty()) return "{\"error\":" + quote(error_) + "}";
        return "{\"result\":" + quote(result_) + ",\"comparisons\":" + str(comparisons_) +
               ",\"writes\":" + str(writes_) + ",\"steps\":[" + steps_ + "]}";
    }

private:
    void record(Op op, const std::string& note, const std::vector<Panel>& panels, const char* points,
                const std::source_location& where) {
        static const char* const names[] = {"read", "compare", "write", "done"};
        if (op == Op::Compare) comparisons_++;
        if (op == Op::Write) writes_++;
        notes_.push_back(note);

        std::string file = where.file_name();
        file = file.substr(file.find_last_of("/\\") + 1);
        if (!steps_.empty()) steps_ += ',';
        steps_ += "{\"op\":" + quote(names[static_cast<int>(op)]) + ",\"note\":" + quote(note) +
                  ",\"file\":" + quote(file) + ",\"line\":" + str(static_cast<int>(where.line())) +
                  ",\"points\":" + quote(points) +
                  ",\"panels\":" + jsonArray(panels, [](const Panel& panel) { return panel.json; }) + "}";
    }

    std::string steps_;
    std::string result_;
    std::string error_;
    std::vector<std::string> notes_;
    int comparisons_ = 0;
    int writes_ = 0;
};

}  // namespace dsal
