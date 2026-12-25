#pragma once

#include <optional>

#include "../trace.hpp"

namespace dsal {

using Slots = std::vector<std::optional<int>>;

struct HashResult {
    Slots slots;
    std::vector<int> unplaced;
};

inline Panel slotRow(const Slots& slots, const std::vector<Mark>& marks) {
    std::vector<std::string> cells;
    for (const auto& slot : slots) cells.push_back(slot ? str(*slot) : "");
    return row("Hash table", cells, marks);
}

}  // namespace dsal
