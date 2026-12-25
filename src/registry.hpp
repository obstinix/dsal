#pragma once

#include <string>
#include <vector>

#include "trace.hpp"

namespace dsal {

struct Field {
    enum Kind { Line, Lines, Choice };

    std::string label;
    Kind kind;
    std::string example;
    std::vector<std::string> options = {};
};

struct Algorithm {
    std::string id;
    std::string title;
    std::string category;
    std::string file;  // in src/algorithms
    std::string time;
    std::string space;
    std::string explanation;
    std::vector<Field> fields;
    void (*run)(const std::vector<std::string>& input, Trace& t);
};

const std::vector<Algorithm>& algorithms();
const Algorithm* findAlgorithm(const std::string& id);

// Runs an algorithm on text input. Problems are reported through the trace.
Trace runAlgorithm(const Algorithm& algorithm, const std::vector<std::string>& input);

// Everything a user interface needs to list the algorithms, as JSON.
std::string catalogueJson();

}  // namespace dsal
