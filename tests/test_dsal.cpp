// Checks each algorithm against an independent reference on random input, plus known edge cases.

#include <algorithm>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <sstream>

#include "../src/algorithms/avl_dictionary.hpp"
#include "../src/algorithms/binary_search.hpp"
#include "../src/algorithms/breadth_first.hpp"
#include "../src/algorithms/bst_mirror.hpp"
#include "../src/algorithms/bst_search.hpp"
#include "../src/algorithms/bubble_sort.hpp"
#include "../src/algorithms/circular_queue.hpp"
#include "../src/algorithms/depth_first.hpp"
#include "../src/algorithms/direct_access_file.hpp"
#include "../src/algorithms/evaluate_postfix.hpp"
#include "../src/algorithms/heap_sort.hpp"
#include "../src/algorithms/infix_to_postfix.hpp"
#include "../src/algorithms/insertion_sort.hpp"
#include "../src/algorithms/linear_probing.hpp"
#include "../src/algorithms/linear_search.hpp"
#include "../src/algorithms/linked_list.hpp"
#include "../src/algorithms/merge_sort.hpp"
#include "../src/algorithms/optimal_bst.hpp"
#include "../src/algorithms/prim.hpp"
#include "../src/algorithms/probing_with_replacement.hpp"
#include "../src/algorithms/quadratic_probing.hpp"
#include "../src/algorithms/quick_sort.hpp"
#include "../src/algorithms/selection_sort.hpp"
#include "../src/algorithms/sequential_file.hpp"
#include "../src/algorithms/set_operations.hpp"
#include "../src/algorithms/tree_traversals.hpp"
#include "../src/registry.hpp"

using namespace dsal;

namespace {

int checks = 0;
int failures = 0;
std::mt19937 rng(20240607);

int pick(int low, int high) { return std::uniform_int_distribution<int>(low, high)(rng); }

std::vector<int> numbers(int count, int low, int high) {
    std::vector<int> out(count);
    for (int& value : out) value = pick(low, high);
    return out;
}

void check(bool ok, const std::string& what) {
    checks++;
    if (ok) return;
    failures++;
    if (failures <= 20) std::cout << "FAILED " << what << '\n';
}

void output(const std::string& id, const std::vector<std::string>& input, const std::string& expected) {
    Trace t = runAlgorithm(*findAlgorithm(id), input);
    std::string actual = t.error().empty() ? t.result() : "error: " + t.error();
    check(actual == expected, id + " [" + join(input, " | ") + "]\n  expected " + expected + "\n  got      " + actual);
}

void sorting() {
    std::vector<int> (*sorts[])(std::vector<int>, Trace&) = {bubbleSort, selectionSort, insertionSort, mergeSort, quickSort, heapSort};
    for (auto sort : sorts) {
        for (int i = 0; i < 200; i++) {
            std::vector<int> values = numbers(pick(0, 20), -9, 9);
            std::vector<int> expected = values;
            std::sort(expected.begin(), expected.end());
            Trace t;
            check(sort(values, t) == expected, "sort of " + join(values));
        }
    }
    Trace t;
    bubbleSort({1, 2, 3, 4, 5}, t);
    check(t.comparisons() == 4 && t.writes() == 0, "bubble sort stops after one pass on sorted input");
}

void searching() {
    for (int i = 0; i < 500; i++) {
        std::vector<int> values = numbers(pick(0, 20), 0, 25);
        int target = pick(-1, 26);
        Trace t;
        int expected = static_cast<int>(std::find(values.begin(), values.end(), target) - values.begin());
        check(linearSearch(values, target, t) == (expected == static_cast<int>(values.size()) ? -1 : expected), "linear search");
        std::sort(values.begin(), values.end());
        int found = binarySearch(values, target, t);
        bool present = std::binary_search(values.begin(), values.end(), target);
        check(present ? found >= 0 && values[found] == target : found == -1, "binary search");
    }
}

void hashing() {
    for (int i = 0; i < 500; i++) {
        int size = pick(1, 12);
        std::vector<int> keys = numbers(pick(1, 14), 0, 60);
        std::size_t distinct = std::set<int>(keys.begin(), keys.end()).size();
        Trace t;

        HashResult linear = linearProbing(keys, size, t);
        HashResult replaced = probingWithReplacement(keys, size, t);
        for (const HashResult* table : {&linear, &replaced}) {
            std::size_t used = 0;
            for (int slot = 0; slot < size; slot++) {
                if (!table->slots[slot]) continue;
                used++;
                int key = *table->slots[slot];
                bool reachable = true;
                for (int s = key % size; s != slot; s = (s + 1) % size) reachable = reachable && table->slots[s];
                check(reachable, "probing reaches " + str(key));
                if (table == &replaced) check(*table->slots[key % size] % size == key % size, "home slot belongs to its own keys");
            }
            check(used == std::min<std::size_t>(distinct, size), "no key is lost while there is room");
        }

        HashResult quadratic = quadraticProbing(keys, size, t);
        for (int key : keys) {
            bool placed = false;
            for (int j = 0; j < size; j++) placed = placed || quadratic.slots[(key % size + j * j) % size] == key;
            bool reported = std::count(quadratic.unplaced.begin(), quadratic.unplaced.end(), key) > 0;
            check(placed != reported, "quadratic probing stores or reports " + str(key));
        }
    }
}

void sets() {
    for (int i = 0; i < 200; i++) {
        std::vector<int> x = numbers(pick(0, 10), 0, 12);
        std::vector<int> y = numbers(pick(0, 10), 0, 12);
        std::set<int> a(x.begin(), x.end());
        std::set<int> b(y.begin(), y.end());
        std::map<std::string, std::vector<int>> expected;
        std::set_union(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(expected["union"]));
        std::set_intersection(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(expected["intersection"]));
        std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(expected["difference"]));
        for (const auto& [operation, values] : expected) {
            Trace t;
            std::vector<int> actual = setOperation(operation, {a.begin(), a.end()}, {b.begin(), b.end()}, t);
            std::sort(actual.begin(), actual.end());
            check(actual == values, operation);
        }
    }
}

// Builds a random expression together with its value, computed directly rather than through a stack.
std::string randomInfix(int depth, double& value) {
    if (depth == 0 || pick(0, 3) == 0) {
        int number = pick(1, 9);
        value = number;
        return str(number);
    }
    double left;
    double right;
    std::string a = randomInfix(depth - 1, left);
    std::string b = randomInfix(depth - 1, right);
    char op = "+-*"[pick(0, 2)];
    value = op == '+' ? left + right : op == '-' ? left - right : left * right;
    return "(" + a + " " + op + " " + b + ")";
}

void stacksAndQueues() {
    for (int i = 0; i < 200; i++) {
        double expected;
        std::string text = randomInfix(3, expected);
        std::vector<std::string> tokens;
        std::string spaced;
        for (char c : text) spaced += c == '(' || c == ')' ? std::string(" ") + c + " " : std::string(1, c);
        std::istringstream words(spaced);
        for (std::string word; words >> word;) tokens.push_back(word);
        Trace t;
        check(evaluatePostfix(infixToPostfix(tokens, t), t) == expected, text);
    }
    output("infix-to-postfix", {"a+b*(c^d-e)/2"}, "Postfix: a b c d ^ e - * 2 / +");
    output("infix-to-postfix", {"a^b^c"}, "Postfix: a b c ^ ^");
    output("infix-to-postfix", {"a-b-c"}, "Postfix: a b - c -");
    output("infix-to-postfix", {"a+"}, "error: The expression ends without an operand");
    output("infix-to-postfix", {"(a+b"}, "error: A '(' is never closed");
    output("infix-to-postfix", {"a+b)"}, "error: ')' at position 4 has no matching '('");
    output("infix-to-postfix", {"a b"}, "error: An operator is missing before 'b' at position 3");
    output("evaluate-postfix", {"8 2 /"}, "Value: 4");
    output("evaluate-postfix", {"-8 2 -"}, "Value: -10");
    output("evaluate-postfix", {"1 0 /"}, "error: Division by zero");
    output("evaluate-postfix", {"1 +"}, "error: '+' needs two operands, but only 1 available");
    output("evaluate-postfix", {"1 2"}, "error: 2 values are left over, so an operator is missing");
    output("balanced-brackets", {"{a[b(c)]}"}, "Balanced");
    output("balanced-brackets", {"(]"}, "Not balanced: see ']' at position 2");
    output("balanced-brackets", {"x)"}, "Not balanced: see ')' at position 2");
    output("balanced-brackets", {"[(a)"}, "Not balanced: see '[' at position 1");

    for (int i = 0; i < 50; i++) {
        int capacity = pick(1, 5);
        CircularQueue queue(capacity);
        std::deque<int> expected;
        for (int step = 0; step < 40; step++) {
            Trace t;
            int value = pick(0, 99);
            if (pick(0, 1)) {
                bool room = static_cast<int>(expected.size()) < capacity;
                if (room) expected.push_back(value);
                check(queue.push(value, t) == room, "queue push");
            } else {
                std::optional<int> front;
                if (!expected.empty()) {
                    front = expected.front();
                    expected.pop_front();
                }
                check(queue.pop(t) == front, "queue pop");
            }
            check(queue.values() == std::vector<int>(expected.begin(), expected.end()), "queue contents");
        }
    }
}

void lists() {
    for (int i = 0; i < 50; i++) {
        LinkedList list;
        std::vector<int> expected;
        for (int step = 0; step < 40; step++) {
            Trace t;
            int value = pick(0, 9);
            switch (pick(0, 3)) {
                case 0: list.append(value, t); expected.push_back(value); break;
                case 1: list.prepend(value, t); expected.insert(expected.begin(), value); break;
                case 2: list.reverse(t); std::reverse(expected.begin(), expected.end()); break;
                default: {
                    auto found = std::find(expected.begin(), expected.end(), value);
                    check(list.remove(value, t) == (found != expected.end()), "list remove");
                    if (found != expected.end()) expected.erase(found);
                }
            }
            check(list.values() == expected, "list contents");
        }
    }
}

int balancedHeight(const AvlDictionary::Link& node) {
    if (!node) return 0;
    int left = balancedHeight(node->left);
    int right = balancedHeight(node->right);
    check(std::abs(left - right) <= 1, "AVL balance at " + node->word);
    check(node->height == 1 + std::max(left, right), "AVL stored height at " + node->word);
    return 1 + std::max(left, right);
}

void trees() {
    for (int i = 0; i < 200; i++) {
        std::vector<int> keys = numbers(pick(1, 15), 0, 30);
        std::vector<int> sorted = keys;
        std::sort(sorted.begin(), sorted.end());
        Trace t;
        Bst root;
        for (int key : keys) insert(root, key, t);

        std::vector<int> in, pre, post, level;
        inorder(root, root.get(), in, t);
        preorder(root, root.get(), pre, t);
        postorder(root, root.get(), post, t);
        levelOrder(root, level, t);
        check(in == sorted, "inorder is sorted");
        check(minimum(root) == sorted[0], "minimum");
        check(pre.front() == keys[0] && level.front() == keys[0] && post.back() == keys[0], "root position in each order");
        std::sort(post.begin(), post.end());
        check(post == sorted, "postorder visits every node once");

        // Inserting keys in preorder or level order rebuilds the same tree.
        for (const auto& order : {pre, level}) {
            Bst copy;
            for (int key : order) insert(copy, key, t);
            check(tree("", copy).json == tree("", root).json, "same tree rebuilt");
        }
        for (int key = 0; key <= 30; key++) {
            check((search(root, key, t) != nullptr) == std::binary_search(sorted.begin(), sorted.end(), key), "BST search");
        }

        std::string before = tree("", root).json;
        mirror(root, root.get(), t);
        std::vector<int> mirrored;
        inorder(root, root.get(), mirrored, t);
        check(std::is_sorted(mirrored.rbegin(), mirrored.rend()), "mirror reverses the order");
        mirror(root, root.get(), t);
        check(tree("", root).json == before, "mirroring twice restores the tree");
    }

    for (int i = 0; i < 30; i++) {
        AvlDictionary dictionary;
        std::map<std::string, std::string> expected;
        for (int step = 0; step < 150; step++) {
            Trace t;
            std::string word = "w" + str(pick(10, 60));
            if (pick(0, 2)) {
                check(dictionary.insert(word, str(step), t) == expected.emplace(word, str(step)).second, "AVL insert");
            } else {
                check(dictionary.remove(word, t) == (expected.erase(word) == 1), "AVL remove");
            }
            std::vector<std::string> entries;
            for (const auto& [key, meaning] : expected) entries.push_back(key + " = " + meaning);
            check(dictionary.ascending() == entries, "AVL contents");
            balancedHeight(dictionary.root());
            check((dictionary.find(word, t) != nullptr) == (expected.count(word) == 1), "AVL find");
        }
    }

    for (int i = 0; i < 60; i++) {
        std::vector<double> p(pick(1, 7));
        for (double& value : p) value = pick(0, 10) / 100.0;
        std::function<double(int, int, int)> best = [&](int low, int high, int depth) {
            if (low >= high) return 0.0;
            double lowest = 1e9;
            for (int r = low; r < high; r++) {
                lowest = std::min(lowest, p[r] * depth + best(low, r, depth + 1) + best(r + 1, high, depth + 1));
            }
            return lowest;
        };
        Trace t;
        check(std::abs(optimalBst(p, t).cost - best(0, static_cast<int>(p.size()), 1)) < 1e-9, "optimal BST cost");
    }

    output("expression-tree", {"+--a*bc/def"}, "Postfix: abc*-de/-f+");
    output("expression-tree", {"+a"}, "error: '+' at position 1 does not have two operands after it");
    output("expression-tree", {"ab"}, "error: The expression has operands left over, so an operator is missing");
    output("book-index", {"A\n  B\n    C\n  D\nE"}, "1 A\n1.1 B\n1.1.1 C\n1.2 D\n2 E");
    output("book-index", {"A\n    B"}, "error: Line 2 skips a level of indentation");
    output("book-index", {"1\n2\n3\n4\n5\n6\n7\n8\n9\n10\n11"}, "1 1\n2 2\n3 3\n4 4\n5 5\n6 6\n7 7\n8 8\n9 9\n10 10\n11 11");
}

void heaps() {
    for (int i = 0; i < 300; i++) {
        std::vector<int> values = numbers(pick(0, 40), 0, 50);
        std::vector<int> heap = values;
        Trace t;
        buildMaxHeap(heap, t);
        check(std::is_heap(heap.begin(), heap.end()), "heap property");
        check(std::is_permutation(heap.begin(), heap.end(), values.begin(), values.end()), "heap keeps every value");
    }
}

void graphs() {
    for (int i = 0; i < 300; i++) {
        int n = pick(2, 8);
        Graph graph;
        for (int v = 0; v < n; v++) graph.names.push_back(str(v));
        for (int a = 0; a < n; a++) {
            for (int b = a + 1; b < n; b++) {
                if (pick(0, 2) == 0) graph.edges.push_back({a, b, pick(1, 9)});
            }
        }
        const int far = 1000;
        std::vector<int> distance(n, far);
        distance[0] = 0;
        for (int round = 0; round < n; round++) {
            for (const Edge& e : graph.edges) {
                distance[e.to] = std::min(distance[e.to], distance[e.from] + 1);
                distance[e.from] = std::min(distance[e.from], distance[e.to] + 1);
            }
        }
        int reachable = static_cast<int>(std::count_if(distance.begin(), distance.end(), [&](int d) { return d < far; }));

        Trace t;
        std::vector<int> wide = breadthFirst(graph, 0, t);
        std::vector<int> deep = depthFirst(graph, 0, t);
        check(std::is_sorted(wide.begin(), wide.end(), [&](int a, int b) { return distance[a] < distance[b]; }), "BFS visits by distance");
        for (const auto& order : {wide, deep}) {
            std::set<int> unique(order.begin(), order.end());
            check(unique.size() == order.size() && static_cast<int>(unique.size()) == reachable, "every reachable node once");
            check(std::all_of(order.begin(), order.end(), [&](int v) { return distance[v] < far; }), "only reachable nodes");
        }
        // In a depth-first order, each node hangs off the latest earlier node that still has unvisited neighbours.
        auto matrix = graph.adjacencyMatrix();
        for (std::size_t k = 1; k < deep.size(); k++) {
            int parent = static_cast<int>(k) - 1;
            while (parent >= 0 && !matrix[deep[parent]][deep[k]]) {
                for (std::size_t later = k; later < deep.size(); later++) check(!matrix[deep[parent]][deep[later]], "DFS goes deep first");
                parent--;
            }
            check(parent >= 0, "DFS node has an earlier neighbour");
        }

        // Kruskal's algorithm on the reachable part as the reference for Prim's.
        std::vector<int> group(n);
        std::iota(group.begin(), group.end(), 0);
        std::vector<Edge> edges = graph.edges;
        std::sort(edges.begin(), edges.end(), [](const Edge& a, const Edge& b) { return a.weight < b.weight; });
        int cost = 0;
        for (const Edge& e : edges) {
            if (distance[e.from] == far || group[e.from] == group[e.to]) continue;
            cost += e.weight;
            int old = group[e.to];
            for (int& g : group) g = g == old ? group[e.from] : g;
        }
        SpanningTree tree = minimumSpanningTree(graph, 0, t);
        check(tree.cost == cost && tree.reached == reachable, "Prim matches Kruskal");
        check(static_cast<int>(tree.edges.size()) == reachable - 1, "spanning tree has one edge fewer than nodes");
    }
    output("prim", {"A-B:5, C-D:1", "A"}, "Total cost 5: A-B\nThe graph is not connected: only 2 of 4 nodes are linked");
    output("prim", {"A-B:5", "Z"}, "error: Start node 'Z' is not in the graph");
    output("prim", {"A-B", "A"}, "error: Edge 'A-B' needs a cost, as in A-B:4");
    output("breadth-first", {"A-B, B-A", "A"}, "error: The edge between B and A is listed twice");
    output("breadth-first", {"A-A", "A"}, "error: Edge 'A-A' connects a node to itself");
}

void files() {
    const std::string path = "dsal-test-records.bin";
    std::filesystem::remove(path);
    std::map<int, std::string> expected;
    for (int session = 0; session < 5; session++) {
        std::ofstream(path, std::ios::binary | std::ios::app).close();
        std::fstream stream(path, std::ios::in | std::ios::out | std::ios::binary);
        SequentialFile file(stream);
        if (session == 0) {
            // Byte 0x0A in an id breaks files that are not opened in binary mode.
            for (int id : {10, 13, 26, 2570, 3}) {
                Trace t;
                check(file.add({id, "name" + str(id), "city"}, t), "add record");
                expected[id] = "name" + str(id);
            }
            Trace t;
            check(!file.add({10, "again", "city"}, t), "duplicate id is refused");
        }
        if (session == 1) {
            Trace t;
            check(file.update({13, "changed", "city"}, t), "update record");
            expected[13] = "changed";
            check(!file.update({99, "x", "y"}, t), "update of a missing record");
        }
        check(file.records().size() == expected.size(), "all records survive reopening");
        for (const Record& record : file.records()) check(expected[record.id] == record.name, "record " + str(record.id));
    }
    std::filesystem::remove(path);

    for (int i = 0; i < 100; i++) {
        std::stringstream a(std::ios::in | std::ios::out | std::ios::binary);
        std::stringstream b(std::ios::in | std::ios::out | std::ios::binary);
        SequentialFile sequential(a);
        DirectAccessFile direct(b);
        std::map<int, std::string> kept;
        std::map<int, std::string> indexed;
        for (int step = 0; step < 30; step++) {
            Trace t;
            int id = pick(0, 25);
            Record record{id, "n" + str(step), "c"};
            int action = pick(0, 3);
            if (action == 0) {
                check(sequential.remove(id, t) == (kept.erase(id) == 1), "sequential remove");
            } else if (action == 1) {
                check(sequential.update(record, t) == (kept.count(id) == 1), "sequential update");
                if (kept.count(id)) kept[id] = record.name;
                check(direct.update(record, t) == (indexed.count(id) == 1), "direct update");
                if (indexed.count(id)) indexed[id] = record.name;
            } else {
                check(sequential.add(record, t) == kept.emplace(id, record.name).second, "sequential add");
                bool accepted = indexed.size() < 10 && !indexed.count(id);
                check(direct.add(record, t) == accepted, "direct add");
                if (accepted) indexed[id] = record.name;
            }
            for (int probe = 0; probe <= 25; probe++) {
                int place = sequential.find(probe, t);
                check(place < 0 ? !kept.count(probe) : sequential.records()[place].name == kept[probe], "sequential find");
                std::optional<Record> found = direct.read(probe, t);
                check(found ? indexed.count(probe) && found->name == indexed[probe] && found->id == probe : !indexed.count(probe), "direct find");
            }
        }
    }
    output("direct-access-file", {"add 1 Asha Pune, add 11 Ravi Mumbai, find 1, find 11, find 21, update 7 X Y"},
           "Found: 1 Asha Pune\nFound: 11 Ravi Mumbai\nId 21 was not found\nId 7 was not found");
}

void inputs() {
    for (const Algorithm& algorithm : algorithms()) {
        std::vector<std::string> examples;
        for (const Field& field : algorithm.fields) examples.push_back(field.example);
        Trace t = runAlgorithm(algorithm, examples);
        check(t.error().empty(), algorithm.id + " example: " + t.error());
        check(!t.notes().empty() && !t.result().empty(), algorithm.id + " example has steps and a result");
        check(std::filesystem::exists("src/algorithms/" + algorithm.file), algorithm.file + " exists");
        for (const char* text : {"", " ", ",", "x", "-", "1", "999999999999", "1 2 3", "(", "a-b:c", "add", "push x", "\t", "\xff\xfe", "find 1"}) {
            std::vector<std::string> bad = examples;
            bad[0] = text;
            Trace result = runAlgorithm(algorithm, bad);
            check(result.error().empty() ? !result.result().empty() : true, algorithm.id + " survives '" + text + "'");
        }
        check(!runAlgorithm(algorithm, {}).error().empty(), algorithm.id + " refuses missing input");
    }
    output("quick-sort", {"3, x"}, "error: Values: 'x' is not a whole number");
    output("quick-sort", {""}, "error: Values: enter at least 1");
    output("quick-sort", {"5000"}, "error: Values must be between -999 and 999");
    output("binary-search", {"3 1 2", "1"}, "error: Binary search needs values in ascending order");
    output("optimal-bst", {"0.9 0.9"}, "error: Probabilities add up to 1.8, which is more than 1");
    output("set-operations", {"1", "2", "xor"}, "error: Operation must be one of: union, intersection, difference");
    output("set-operations", {"", "1 1", "intersection"}, "The intersection is empty");
    output("avl-dictionary", {"find x, remove x, add x y, add x z, update x new word, find x"},
           "'x' was not found\n'x' is not there to remove\n'x' already exists\n'x' updated\n'x' means new word\nHeight 1, words in order: x = new word");
    output("linear-probing", {"10 15 20 25 30 35", "5"}, "5 of 5 slots used. No slot found for: 35");
}

}  // namespace

int main() {
    const std::pair<const char*, void (*)()> suites[] = {
        {"sorting", sorting}, {"searching", searching}, {"hashing", hashing}, {"sets", sets},
        {"stacks and queues", stacksAndQueues}, {"linked lists", lists}, {"trees", trees}, {"heaps", heaps},
        {"graphs", graphs}, {"files", files}, {"inputs", inputs},
    };
    for (const auto& [name, suite] : suites) {
        int before = checks;
        suite();
        std::cout << name << ": " << checks - before << " checks\n";
    }
    std::cout << checks - failures << " of " << checks << " checks passed\n";
    return failures ? 1 : 0;
}
