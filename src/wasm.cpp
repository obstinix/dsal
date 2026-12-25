// The functions the site calls. Text is passed through one shared buffer.

#include "registry.hpp"

namespace {
std::string buffer;

const char* give(std::string text) {
    buffer = std::move(text);
    return buffer.c_str();
}
}  // namespace

extern "C" {

// Reserves room for `size` bytes of input and returns where to write them.
__attribute__((export_name("reserve"))) char* reserve(int size) {
    buffer.assign(static_cast<std::size_t>(size), '\0');
    return buffer.data();
}

__attribute__((export_name("catalogue"))) const char* catalogue() { return give(dsal::catalogueJson()); }

// The buffer holds the algorithm id and its inputs, separated by the ASCII unit separator (0x1F).
__attribute__((export_name("run"))) const char* run() {
    std::vector<std::string> parts(1);
    for (char c : buffer) {
        if (c == '\x1f') {
            parts.emplace_back();
        } else {
            parts.back() += c;
        }
    }
    const dsal::Algorithm* algorithm = dsal::findAlgorithm(parts[0]);
    if (!algorithm) return give("{\"error\":\"Unknown algorithm\"}");
    return give(dsal::runAlgorithm(*algorithm, {parts.begin() + 1, parts.end()}).json());
}
}
