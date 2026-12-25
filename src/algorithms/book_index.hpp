#pragma once

#include <memory>

#include "../trace.hpp"

namespace dsal {

struct Section {
    std::string title;
    std::vector<std::unique_ptr<Section>> children;
};

struct OutlineLine {
    int depth;
    std::string title;
};

inline std::string sectionJson(const Section& section, const Section* active) {
    return "{\"label\":" + quote(section.title) + ",\"mark\":" + quote(&section == active ? "active" : "") +
           ",\"children\":" + jsonArray(section.children, [&](const auto& c) { return sectionJson(*c, active); }) + "}";
}

inline Panel sectionTree(const Section& book, const Section* active) {
    return {"{\"type\":\"tree\",\"title\":\"Book\",\"roots\":[" + sectionJson(book, active) + "]}"};
}

// Every line becomes a child of the closest line above it that is one level shallower.
inline Section buildBook(const std::vector<OutlineLine>& lines, Trace& t) {
    Section book{"Book", {}};
    std::vector<Section*> path{&book};
    for (const OutlineLine& line : lines) {
        path.resize(line.depth + 1);
        path.back()->children.push_back(std::make_unique<Section>(Section{line.title, {}}));
        path.push_back(path.back()->children.back().get());
        t.after(Op::Write, "Add '" + line.title + "' under '" + path[path.size() - 2]->title + "'", {sectionTree(book, path.back())});
    }
    return book;
}

inline void numberSections(const Section& book, const Section& section, const std::string& prefix,
                           std::vector<std::string>& index, Trace& t) {
    int number = 0;
    for (const auto& child : section.children) {
        std::string label = prefix + str(++number);
        index.push_back(label + " " + child->title);
        t.after(Op::Read, "Number it " + label, {sectionTree(book, child.get()), row("Index", index, {{static_cast<int>(index.size()) - 1, "write"}})});
        numberSections(book, *child, label + ".", index, t);
    }
}

}  // namespace dsal
