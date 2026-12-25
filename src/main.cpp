// Command line: dsal list | dsal run <algorithm> [input...] [--steps | --json]

#include <iostream>

#include "registry.hpp"

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    bool steps = false;
    bool json = false;
    std::erase_if(args, [&](const std::string& arg) {
        if (arg == "--steps") return steps = true;
        if (arg == "--json") return json = true;
        return false;
    });

    if (args.size() == 1 && args[0] == "list") {
        std::string category;
        for (const dsal::Algorithm& algorithm : dsal::algorithms()) {
            if (algorithm.category != category) std::cout << (category = algorithm.category) << '\n';
            std::cout << "  " << algorithm.id << '\n';
        }
        return 0;
    }
    if (args.size() < 2 || args[0] != "run") {
        std::cerr << "Usage: dsal list\n       dsal run <algorithm> [input...] [--steps | --json]\n";
        return 2;
    }

    const dsal::Algorithm* algorithm = dsal::findAlgorithm(args[1]);
    if (!algorithm) {
        std::cerr << "Unknown algorithm '" << args[1] << "'. Run 'dsal list' to see them all.\n";
        return 2;
    }
    std::vector<std::string> input(args.begin() + 2, args.end());
    if (input.empty()) {
        for (const dsal::Field& field : algorithm->fields) input.push_back(field.example);
    }

    dsal::Trace trace = dsal::runAlgorithm(*algorithm, input);
    if (!trace.error().empty()) {
        std::cerr << trace.error() << '\n';
        return 1;
    }
    if (json) {
        std::cout << trace.json() << '\n';
        return 0;
    }
    if (steps) {
        for (const std::string& note : trace.notes()) std::cout << note << '\n';
    }
    std::cout << trace.result() << '\n';
    std::cout << trace.comparisons() << " compare steps, " << trace.writes() << " write steps\n";
}
