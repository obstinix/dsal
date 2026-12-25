#include "registry.hpp"

#include <sstream>

#include "algorithms/avl_dictionary.hpp"
#include "algorithms/balanced_brackets.hpp"
#include "algorithms/binary_search.hpp"
#include "algorithms/book_index.hpp"
#include "algorithms/breadth_first.hpp"
#include "algorithms/bst_insert.hpp"
#include "algorithms/bst_mirror.hpp"
#include "algorithms/bst_search.hpp"
#include "algorithms/bubble_sort.hpp"
#include "algorithms/circular_queue.hpp"
#include "algorithms/depth_first.hpp"
#include "algorithms/direct_access_file.hpp"
#include "algorithms/evaluate_postfix.hpp"
#include "algorithms/expression_tree.hpp"
#include "algorithms/heap_sort.hpp"
#include "algorithms/infix_to_postfix.hpp"
#include "algorithms/insertion_sort.hpp"
#include "algorithms/linear_probing.hpp"
#include "algorithms/linear_search.hpp"
#include "algorithms/linked_list.hpp"
#include "algorithms/max_heap.hpp"
#include "algorithms/merge_sort.hpp"
#include "algorithms/optimal_bst.hpp"
#include "algorithms/prim.hpp"
#include "algorithms/probing_with_replacement.hpp"
#include "algorithms/quadratic_probing.hpp"
#include "algorithms/quick_sort.hpp"
#include "algorithms/selection_sort.hpp"
#include "algorithms/sequential_file.hpp"
#include "algorithms/set_operations.hpp"
#include "algorithms/tree_traversals.hpp"
#include "input.hpp"

namespace dsal {
namespace {

using Input = std::vector<std::string>;

const Limits treeKeys{-999, 999, 1, 15};

template <std::vector<int> (*sort)(std::vector<int>, Trace&)>
void runSort(const Input& in, Trace& t) {
    std::vector<int> values = readInts(in[0], "Values", {-999, 999, 1, 16}, t);
    if (!t.error().empty()) return;
    t.result("Sorted: " + join(sort(values, t)));
}

template <int (*find)(const std::vector<int>&, int, Trace&)>
void runSearch(const Input& in, Trace& t) {
    std::vector<int> values = readInts(in[0], "Values", {}, t);
    int target = readInt(in[1], "Target", -9999, 9999, t);
    if (find == binarySearch && !std::is_sorted(values.begin(), values.end())) {
        t.fail("Binary search needs values in ascending order");
    }
    if (!t.error().empty()) return;
    int position = find(values, target, t);
    t.result(position < 0 ? str(target) + " is not in the array" : str(target) + " is at position " + str(position));
}

template <HashResult (*insertAll)(const std::vector<int>&, int, Trace&)>
void runHash(const Input& in, Trace& t) {
    std::vector<int> keys = readInts(in[0], "Keys", {0, 999999999, 1, 16}, t);
    int size = readInt(in[1], "Table size", 1, 16, t);
    if (!t.error().empty()) return;
    HashResult table = insertAll(keys, size, t);
    int used = 0;
    for (const auto& slot : table.slots) used += slot.has_value();
    std::string result = str(used) + " of " + str(size) + " slots used";
    if (!table.unplaced.empty()) result += ". No slot found for: " + join(table.unplaced);
    t.result(result);
}

void runSet(const Input& in, Trace& t) {
    std::vector<int> a = readSet(in[0], "Set A", t);
    std::vector<int> b = readSet(in[1], "Set B", t);
    if (!t.error().empty()) return;
    std::vector<int> result = setOperation(in[2], a, b, t);
    t.result("The " + in[2] + " is " + (result.empty() ? "empty" : "{" + join(result, ", ") + "}"));
}

void runBrackets(const Input& in, Trace& t) {
    std::string text = trim(in[0]);
    if (text.empty()) t.fail("Enter some text with brackets");
    if (text.size() > 40) t.fail("Use at most 40 characters, so the steps stay readable");
    for (unsigned char c : text) {
        if (c > 126) t.fail("Use plain ASCII characters");
    }
    if (!t.error().empty()) return;
    int position = firstUnbalanced(text, t);
    t.result(position < 0 ? "Balanced" : "Not balanced: see '" + str(text[position]) + "' at position " + str(position + 1));
}

void runInfix(const Input& in, Trace& t) {
    std::vector<std::string> tokens = readInfix(in[0], t);
    if (!t.error().empty()) return;
    t.result("Postfix: " + join(infixToPostfix(tokens, t)));
}

void runPostfix(const Input& in, Trace& t) {
    std::vector<std::string> tokens = readPostfix(in[0], t);
    if (!t.error().empty()) return;
    t.result("Value: " + str(evaluatePostfix(tokens, t)));
}

void runQueue(const Input& in, Trace& t) {
    int capacity = readInt(in[0], "Capacity", 1, 12, t);
    std::vector<Command> commands = readCommands(in[1], t);
    if (!t.error().empty()) return;
    CircularQueue queue(capacity);
    std::vector<int> removed;
    for (const Command& command : commands) {
        if (command.name == "push") {
            if (!expect(command, 1, "push <number>", t)) return;
            int value = readInt(command.words[0], "Value", -9999, 9999, t);
            if (!t.error().empty()) return;
            queue.push(value, t);
        } else if (command.name == "pop") {
            if (!expect(command, 0, "pop", t)) return;
            if (std::optional<int> value = queue.pop(t)) removed.push_back(*value);
        } else {
            return t.fail("Unknown operation '" + command.name + "'. Use push <number> or pop");
        }
    }
    t.result("In the queue: " + (queue.values().empty() ? "nothing" : join(queue.values())) +
             ". Removed: " + (removed.empty() ? "nothing" : join(removed)));
}

void runList(const Input& in, Trace& t) {
    std::vector<Command> commands = readCommands(in[0], t);
    if (!t.error().empty()) return;
    LinkedList list;
    std::vector<int> missing;
    for (const Command& command : commands) {
        if (command.name == "reverse") {
            if (!expect(command, 0, "reverse", t)) return;
            list.reverse(t);
            continue;
        }
        bool known = command.name == "append" || command.name == "prepend" || command.name == "remove";
        if (!known) return t.fail("Unknown operation '" + command.name + "'. Use append, prepend, remove or reverse");
        if (!expect(command, 1, command.name + " <number>", t)) return;
        int value = readInt(command.words[0], "Value", -9999, 9999, t);
        if (!t.error().empty()) return;
        if (command.name == "append") list.append(value, t);
        if (command.name == "prepend") list.prepend(value, t);
        if (command.name == "remove" && !list.remove(value, t)) missing.push_back(value);
    }
    t.result("List: " + (list.values().empty() ? "empty" : join(list.values(), " → ")) +
             (missing.empty() ? "" : ". Not found: " + join(missing)));
}

void runBook(const Input& in, Trace& t) {
    std::vector<OutlineLine> lines = readOutline(in[0], t);
    if (!t.error().empty()) return;
    Section book = buildBook(lines, t);
    std::vector<std::string> index;
    numberSections(book, book, "", index, t);
    t.result(join(index, "\n"));
}

Bst buildBst(const std::vector<int>& keys, Trace& t) {
    Bst root;
    for (int key : keys) insert(root, key, t);
    return root;
}

Bst readBst(const std::string& text, Trace& t) {
    std::vector<int> keys = readInts(text, "Keys", treeKeys, t);
    Trace building;  // the steps of building the tree belong to the insertion algorithm
    return buildBst(keys, building);
}

std::vector<int> inorderKeys(const Bst& root) {
    std::vector<int> keys;
    Trace ignored;
    inorder(root, root.get(), keys, ignored);
    return keys;
}

void runBstInsert(const Input& in, Trace& t) {
    std::vector<int> keys = readInts(in[0], "Keys", treeKeys, t);
    if (!t.error().empty()) return;
    Bst root = buildBst(keys, t);
    t.result("In order: " + join(inorderKeys(root)) + ". Height " + str(height(root)) + ", minimum " + str(minimum(root)));
}

void runBstSearch(const Input& in, Trace& t) {
    Bst root = readBst(in[0], t);
    int key = readInt(in[1], "Target", -9999, 9999, t);
    if (!t.error().empty()) return;
    bool found = search(root, key, t) != nullptr;
    t.result(str(key) + (found ? " found after " : " not found after ") + str(t.comparisons()) + " comparisons");
}

void runBstMirror(const Input& in, Trace& t) {
    Bst root = readBst(in[0], t);
    if (!t.error().empty()) return;
    std::string before = join(inorderKeys(root));
    mirror(root, root.get(), t);
    t.result("In order before: " + before + ". After: " + join(inorderKeys(root)));
}

void runTraversal(const Input& in, Trace& t) {
    Bst root = readBst(in[0], t);
    if (!t.error().empty()) return;
    std::vector<int> output;
    if (in[1] == "inorder") inorder(root, root.get(), output, t);
    if (in[1] == "preorder") preorder(root, root.get(), output, t);
    if (in[1] == "postorder") postorder(root, root.get(), output, t);
    if (in[1] == "level order") levelOrder(root, output, t);
    t.result("Visited: " + join(output));
}

void runExpression(const Input& in, Trace& t) {
    std::string prefix;
    for (char c : in[0]) {
        if (std::isspace(static_cast<unsigned char>(c))) continue;
        if (!std::isalnum(static_cast<unsigned char>(c)) && std::string("+-*/").find(c) == std::string::npos) {
            t.fail("Use single letters or digits and the operators + - * /");
        }
        prefix += c;
    }
    if (prefix.empty()) t.fail("Enter a prefix expression");
    if (prefix.size() > 25) t.fail("Use at most 25 symbols, so the steps stay readable");
    if (!t.error().empty()) return;
    Expression root = buildExpression(prefix, t);
    if (root) t.result("Postfix: " + postorder(root, t));
}

void runDictionary(const Input& in, Trace& t) {
    std::vector<Command> commands = readCommands(in[0], t);
    if (!t.error().empty()) return;
    AvlDictionary dictionary;
    std::vector<std::string> messages;
    for (const Command& command : commands) {
        bool hasMeaning = command.name == "add" || command.name == "update";
        if (!hasMeaning && command.name != "remove" && command.name != "find") {
            return t.fail("Unknown operation '" + command.name + "'. Use add, update, remove or find");
        }
        if (hasMeaning && command.words.size() < 2) return t.fail("Write '" + command.name + "' as: " + command.name + " <word> <meaning>");
        if (!hasMeaning && !expect(command, 1, command.name + " <word>", t)) return;

        const std::string& word = command.words[0];
        if (word.size() > 12) return t.fail("Words can have at most 12 characters");
        std::string meaning = join(std::vector<std::string>(command.words.begin() + 1, command.words.end()));
        if (command.name == "add" && !dictionary.insert(word, meaning, t)) messages.push_back("'" + word + "' already exists");
        if (command.name == "remove" && !dictionary.remove(word, t)) messages.push_back("'" + word + "' is not there to remove");
        if (command.name == "find" || command.name == "update") {
            AvlDictionary::Node* node = dictionary.find(word, t);
            if (!node) {
                messages.push_back("'" + word + "' was not found");
            } else if (command.name == "find") {
                messages.push_back("'" + word + "' means " + node->meaning);
            } else {
                node->meaning = meaning;
                messages.push_back("'" + word + "' updated");
            }
        }
    }
    std::vector<std::string> entries = dictionary.ascending();
    t.result((messages.empty() ? "" : join(messages, "\n") + "\n") + "Height " + str(dictionary.height()) + ", words in order: " +
             (entries.empty() ? "none" : join(entries, "; ")));
}

void describeTree(const OptimalBst& tree, int i, int j, const std::string& relation, std::vector<std::string>& out) {
    if (i > j) return;
    int r = tree.root[i][j];
    std::string key = "k" + str(r);
    out.push_back(key + relation);
    describeTree(tree, i, r - 1, " is the left child of " + key, out);
    describeTree(tree, r + 1, j, " is the right child of " + key, out);
}

void runOptimalBst(const Input& in, Trace& t) {
    std::vector<double> p = readProbabilities(in[0], t);
    if (!t.error().empty()) return;
    OptimalBst best = optimalBst(p, t);
    std::vector<std::string> lines;
    describeTree(best, 1, static_cast<int>(p.size()), " is the root", lines);
    t.result("Expected comparisons per search: " + str(best.cost) + "\n" + join(lines, "\n"));
}

void runHeap(const Input& in, Trace& t) {
    std::vector<int> values = readInts(in[0], "Values", treeKeys, t);
    if (!t.error().empty()) return;
    buildMaxHeap(values, t);
    t.result("Max heap: " + join(values) + ". Largest: " + str(values[0]));
}

template <std::vector<int> (*walk)(const Graph&, int, Trace&)>
void runWalk(const Input& in, Trace& t) {
    Graph graph = readGraph(in[0], false, t);
    if (!t.error().empty()) return;
    int start = readNode(graph, in[1], t);
    if (!t.error().empty()) return;
    std::vector<int> order = walk(graph, start, t);
    std::string result = "Order: " + join(graph.namesOf(order));
    int missed = graph.size() - static_cast<int>(order.size());
    if (missed) result += ". " + str(missed) + " nodes cannot be reached";
    t.result(result);
}

void runPrim(const Input& in, Trace& t) {
    Graph graph = readGraph(in[0], true, t);
    if (!t.error().empty()) return;
    int start = readNode(graph, in[1], t);
    if (!t.error().empty()) return;
    SpanningTree tree = minimumSpanningTree(graph, start, t);
    std::vector<std::string> names;
    for (int i : tree.edges) names.push_back(graph.names[graph.edges[i].from] + "-" + graph.names[graph.edges[i].to]);
    std::string result = "Total cost " + str(tree.cost) + ": " + join(names, ", ");
    if (tree.reached < graph.size()) {
        result += "\nThe graph is not connected: only " + str(tree.reached) + " of " + str(graph.size()) + " nodes are linked";
    }
    t.result(result);
}

std::string describe(const Record& record) { return str(record.id) + " " + record.name + " " + record.city; }

void runSequentialFile(const Input& in, Trace& t) {
    std::vector<Command> commands = readCommands(in[0], t);
    if (!t.error().empty()) return;
    std::stringstream storage(std::ios::in | std::ios::out | std::ios::binary);
    SequentialFile file(storage);
    std::vector<std::string> messages;
    for (const Command& command : commands) {
        if (command.name == "add" || command.name == "update") {
            Record record = readRecordCommand(command, t);
            if (!t.error().empty()) return;
            bool adding = command.name == "add";
            if (!(adding ? file.add(record, t) : file.update(record, t))) {
                messages.push_back("Id " + str(record.id) + (adding ? " already exists" : " was not found"));
            }
        } else if (command.name == "find" || command.name == "remove") {
            if (!expect(command, 1, command.name + " <id>", t)) return;
            int id = readInt(command.words[0], "Id", 0, 9999, t);
            if (!t.error().empty()) return;
            int place = command.name == "find" ? file.find(id, t) : (file.remove(id, t) ? 0 : -1);
            if (place < 0) {
                messages.push_back("Id " + str(id) + " was not found");
            } else if (command.name == "find") {
                messages.push_back("Found: " + describe(file.records()[place]));
            }
        } else {
            return t.fail("Unknown operation '" + command.name + "'. Use add, update, remove or find");
        }
    }
    messages.push_back(str(static_cast<int>(file.records().size())) + " records in the file");
    t.result(join(messages, "\n"));
}

void runDirectFile(const Input& in, Trace& t) {
    std::vector<Command> commands = readCommands(in[0], t);
    if (!t.error().empty()) return;
    std::stringstream storage(std::ios::in | std::ios::out | std::ios::binary);
    DirectAccessFile file(storage);
    std::vector<std::string> messages;
    for (const Command& command : commands) {
        if (command.name == "add" || command.name == "update") {
            Record record = readRecordCommand(command, t);
            if (!t.error().empty()) return;
            bool adding = command.name == "add";
            bool wasFull = file.full();
            if (!(adding ? file.add(record, t) : file.update(record, t))) {
                messages.push_back("Id " + str(record.id) + (!adding ? " was not found" : wasFull ? " rejected: the index is full" : " already exists"));
            }
        } else if (command.name == "find") {
            if (!expect(command, 1, "find <id>", t)) return;
            int id = readInt(command.words[0], "Id", 0, 9999, t);
            if (!t.error().empty()) return;
            std::optional<Record> record = file.read(id, t);
            messages.push_back(record ? "Found: " + describe(*record) : "Id " + str(id) + " was not found");
        } else {
            return t.fail("Unknown operation '" + command.name + "'. Use add, update or find");
        }
    }
    t.result(messages.empty() ? "All records stored" : join(messages, "\n"));
}

const Field sortValues{"Values", Field::Line, "38, 27, 43, 3, 9, 82, 10, 19"};
const Field keysField{"Keys, in insertion order", Field::Line, "50, 30, 70, 20, 40, 60, 80, 65"};
const Field hashKeys{"Keys", Field::Line, "10, 15, 20, 26, 11, 7"};
const Field hashSize{"Table size", Field::Line, "10"};
const Field edgesField{"Edges", Field::Line, "Gate-Library, Gate-Cafe, Library-Theatre, Cafe-Garden, Garden-Stadium, Theatre-Stadium"};
const Field startField{"Start node", Field::Line, "Gate"};

}  // namespace

const std::vector<Algorithm>& algorithms() {
    static const std::vector<Algorithm> all{
        {"bubble-sort", "Bubble sort", "Sorting", "bubble_sort.hpp", "O(n²), O(n) if already sorted", "O(1)",
         "Compares neighbours and swaps them when they are out of order, so the largest remaining value moves to the end on every pass. Nothing after the last swap can be out of order, so the next pass stops there.",
         {sortValues}, runSort<bubbleSort>},
        {"selection-sort", "Selection sort", "Sorting", "selection_sort.hpp", "O(n²)", "O(1)",
         "Finds the smallest value in the unsorted part and swaps it to the front of that part. It always makes the same number of comparisons, but at most one swap per pass.",
         {sortValues}, runSort<selectionSort>},
        {"insertion-sort", "Insertion sort", "Sorting", "insertion_sort.hpp", "O(n²), O(n) if already sorted", "O(1)",
         "Grows a sorted prefix one value at a time. Larger values shift right until the gap is where the new value belongs. It is fast on short or nearly sorted input.",
         {sortValues}, runSort<insertionSort>},
        {"merge-sort", "Merge sort", "Sorting", "merge_sort.hpp", "O(n log n)", "O(n)",
         "Splits the array in half until the parts have one value, then merges sorted parts by repeatedly taking the smaller front value. Equal values keep their order.",
         {sortValues}, runSort<mergeSort>},
        {"quick-sort", "Quick sort", "Sorting", "quick_sort.hpp", "O(n log n) on average, O(n²) at worst", "O(log n) on average",
         "Picks a pivot, moves smaller values to its left, and repeats on both sides. This version uses the middle value as pivot, which avoids the worst case on sorted input.",
         {sortValues}, runSort<quickSort>},
        {"heap-sort", "Heap sort", "Sorting", "heap_sort.hpp", "O(n log n)", "O(1)",
         "Builds a max heap inside the array, then repeatedly swaps the largest value behind the heap and repairs what is left.",
         {sortValues}, runSort<heapSort>},

        {"linear-search", "Linear search", "Searching", "linear_search.hpp", "O(n)", "O(1)",
         "Checks every value in turn. It is the only option when the values are in no particular order.",
         {{"Values", Field::Line, "42, 17, 8, 99, 23, 4"}, {"Target", Field::Line, "23"}}, runSearch<linearSearch>},
        {"binary-search", "Binary search", "Searching", "binary_search.hpp", "O(log n)", "O(1)",
         "Looks at the middle of a sorted array and discards the half that cannot contain the target.",
         {{"Values, ascending", Field::Line, "3, 8, 15, 21, 29, 34, 47, 52, 68, 71, 90"}, {"Target", Field::Line, "68"}}, runSearch<binarySearch>},

        {"balanced-brackets", "Balanced brackets", "Stacks and queues", "balanced_brackets.hpp", "O(n)", "O(n)",
         "Pushes each opening bracket. A closing bracket must match the one on top of the stack, because the bracket opened last has to close first.",
         {{"Text", Field::Line, "{a[i] + (b - c)} * [d"}}, runBrackets},
        {"infix-to-postfix", "Infix to postfix", "Stacks and queues", "infix_to_postfix.hpp", "O(n)", "O(n)",
         "The shunting-yard algorithm. Operands go straight to the output. Operators wait on a stack until one that binds less tightly, or a closing bracket, arrives.",
         {{"Infix expression", Field::Line, "a + b * (c ^ d - e) / 2"}}, runInfix},
        {"evaluate-postfix", "Evaluate postfix", "Stacks and queues", "evaluate_postfix.hpp", "O(n)", "O(n)",
         "Pushes numbers. An operator pops two values and pushes the result, so no brackets or precedence rules are needed.",
         {{"Postfix expression", Field::Line, "5 1 2 + 4 * + 3 -"}}, runPostfix},
        {"circular-queue", "Circular queue", "Stacks and queues", "circular_queue.hpp", "O(1) per operation", "O(capacity)",
         "Stores a queue in a fixed array. The front moves forward on removal, and positions wrap around, so freed slots are used again.",
         {{"Capacity", Field::Line, "4"}, {"Operations", Field::Line, "push 10, push 20, push 30, pop, push 40, push 50, push 60, pop"}}, runQueue},

        {"linked-list", "Singly linked list", "Linked lists", "linked_list.hpp", "O(1) prepend, O(n) append, remove, reverse", "O(n)",
         "Each node owns the next one. Removing a value redirects a single link. Reversing moves the nodes one by one to the front of a second list.",
         {{"Operations", Field::Line, "append 10, append 20, append 30, prepend 5, remove 20, reverse"}}, runList},

        {"linear-probing", "Linear probing", "Hashing", "linear_probing.hpp", "O(1) on average, O(n) as the table fills", "O(size)",
         "The key modulo the table size gives its home slot. If that is taken, the next slots are tried in order.",
         {hashKeys, hashSize}, runHash<linearProbing>},
        {"probing-with-replacement", "Linear probing with replacement", "Hashing", "probing_with_replacement.hpp", "O(1) on average, O(n) as the table fills", "O(size)",
         "Like linear probing, except that a key may evict an occupant that is not in its own home slot. The evicted key moves to the next free slot.",
         {hashKeys, hashSize}, runHash<probingWithReplacement>},
        {"quadratic-probing", "Quadratic probing", "Hashing", "quadratic_probing.hpp", "O(1) on average, O(n) as the table fills", "O(size)",
         "Tries slots at distances 1, 4, 9 and so on, which breaks up clusters. The sequence does not reach every slot, so a key can fail to find a place even when there is room.",
         {hashKeys, hashSize}, runHash<quadraticProbing>},

        {"set-operations", "Set operations", "Sets", "set_operations.hpp", "O(n · m)", "O(n + m)",
         "Combines two sets by testing each value for membership in the other set.",
         {{"Set A", Field::Line, "1, 2, 3, 4, 5"}, {"Set B", Field::Line, "4, 5, 6, 7"}, {"Operation", Field::Choice, "union", {"union", "intersection", "difference"}}}, runSet},

        {"book-index", "Book index", "Trees", "book_index.hpp", "O(n)", "O(n)",
         "A general tree, where a node can have any number of children. Walking it from the top gives every chapter and section its number.",
         {{"Outline, two spaces per level", Field::Lines, "Linear structures\n  Arrays\n  Lists\n    Singly linked\n    Doubly linked\nTrees\n  Binary trees\n  Heaps"}}, runBook},
        {"bst-insert", "BST insertion", "Trees", "bst_insert.hpp", "O(height) per key", "O(n)",
         "Walks down from the root, left for smaller keys and right otherwise, and attaches the new key at the first free position. Sorted input makes the tree a chain.",
         {keysField}, runBstInsert},
        {"bst-search", "BST search", "Trees", "bst_search.hpp", "O(height)", "O(1)",
         "Each comparison rules out one whole subtree.",
         {keysField, {"Target", Field::Line, "65"}}, runBstSearch},
        {"bst-mirror", "BST mirror", "Trees", "bst_mirror.hpp", "O(n)", "O(height)",
         "Swaps the children of every node. The result reads from largest to smallest, so it no longer follows the search tree ordering.",
         {keysField}, runBstMirror},
        {"tree-traversals", "Tree traversals", "Trees", "tree_traversals.hpp", "O(n)", "O(height), O(n) for level order",
         "Four orders for visiting every node. Inorder lists a search tree's keys in ascending order. Level order uses a queue instead of recursion.",
         {keysField, {"Order", Field::Choice, "inorder", {"inorder", "preorder", "postorder", "level order"}}}, runTraversal},
        {"expression-tree", "Expression tree", "Trees", "expression_tree.hpp", "O(n)", "O(n)",
         "Reads a prefix expression from right to left, joining subtrees on a stack. A postorder walk with two stacks then prints it in postfix form.",
         {{"Prefix expression", Field::Line, "+--a*bc/def"}}, runExpression},
        {"avl-dictionary", "AVL dictionary", "Trees", "avl_dictionary.hpp", "O(log n) per operation", "O(n)",
         "A search tree that rotates nodes whenever the heights of two sibling subtrees differ by more than one, so it cannot turn into a chain.",
         {{"Operations", Field::Line, "add apple fruit, add bee insect, add cat animal, add dog animal, add egg food, add fig fruit, remove apple, find dog"}}, runDictionary},
        {"optimal-bst", "Optimal BST", "Trees", "optimal_bst.hpp", "O(n³)", "O(n²)",
         "Dynamic programming over key ranges. For each range it tries every key as the root and keeps the cheapest, reusing the results for shorter ranges.",
         {{"Access probabilities, in key order", Field::Line, "0.15, 0.10, 0.05, 0.10, 0.20"}}, runOptimalBst},

        {"max-heap", "Max heap", "Heaps", "max_heap.hpp", "O(n)", "O(1)",
         "Treats the array as a binary tree and pushes values down, starting from the last parent, until every parent is at least as large as its children.",
         {{"Values", Field::Line, "35, 62, 48, 91, 27, 74, 55, 80"}}, runHeap},

        {"breadth-first", "Breadth-first search", "Graphs", "breadth_first.hpp", "O(V + E)", "O(V)",
         "Visits nodes in order of their distance from the start, using a queue and an adjacency list.",
         {edgesField, startField}, runWalk<breadthFirst>},
        {"depth-first", "Depth-first search", "Graphs", "depth_first.hpp", "O(V²) with an adjacency matrix", "O(V)",
         "Follows one path as far as it goes, then backtracks to the last node with an unvisited neighbour. The matrix itself takes O(V²) space.",
         {edgesField, startField}, runWalk<depthFirst>},
        {"prim", "Prim's spanning tree", "Graphs", "prim.hpp", "O(V · E)", "O(V + E)",
         "Grows a tree from the start node, always adding the cheapest edge that leads out of it.",
         {{"Edges with costs", Field::Line, "Pune-Mumbai:4, Pune-Nashik:7, Mumbai-Nashik:5, Mumbai-Surat:9, Nashik-Surat:6, Nashik-Nagpur:12, Surat-Nagpur:14"}, {"Start node", Field::Line, "Pune"}}, runPrim},

        {"sequential-file", "Sequential file", "Files", "sequential_file.hpp", "O(n) per operation", "O(1) in memory",
         "Fixed-length records in arrival order. Finding a record reads the file from the start, and removing one moves all later records forward. The browser version uses an in-memory file.",
         {{"Operations", Field::Line, "add 7 Asha Pune, add 10 Ravi Mumbai, add 4 Meera Nashik, find 4, remove 7, update 10 Ravi Nagpur"}}, runSequentialFile},
        {"direct-access-file", "Direct-access file", "Files", "direct_access_file.hpp", "O(1) on average", "O(slots) for the index",
         "A hashed index stores where each record lives, so a lookup jumps straight to the right byte. The browser version uses an in-memory file.",
         {{"Operations", Field::Line, "add 1 Asha Pune, add 11 Ravi Mumbai, add 24 Meera Nashik, find 11, update 1 Asha Nagpur, find 31"}}, runDirectFile},
    };
    return all;
}

const Algorithm* findAlgorithm(const std::string& id) {
    for (const Algorithm& algorithm : algorithms()) {
        if (algorithm.id == id) return &algorithm;
    }
    return nullptr;
}

Trace runAlgorithm(const Algorithm& algorithm, const std::vector<std::string>& input) {
    Trace t;
    if (input.size() != algorithm.fields.size()) {
        t.fail(algorithm.title + " takes " + str(static_cast<int>(algorithm.fields.size())) + " inputs");
        return t;
    }
    for (std::size_t i = 0; i < input.size(); i++) {
        const Field& field = algorithm.fields[i];
        if (input[i].size() > 2000) t.fail(field.label + ": the text is too long");
        if (field.kind == Field::Choice && std::find(field.options.begin(), field.options.end(), input[i]) == field.options.end()) {
            t.fail(field.label + " must be one of: " + join(field.options, ", "));
        }
    }
    if (t.error().empty()) algorithm.run(input, t);
    return t;
}

std::string catalogueJson() {
    static const char* const kinds[] = {"line", "lines", "choice"};
    return jsonArray(algorithms(), [](const Algorithm& a) {
        return "{\"id\":" + quote(a.id) + ",\"title\":" + quote(a.title) + ",\"category\":" + quote(a.category) +
               ",\"file\":" + quote(a.file) + ",\"time\":" + quote(a.time) + ",\"space\":" + quote(a.space) +
               ",\"explanation\":" + quote(a.explanation) + ",\"fields\":" + jsonArray(a.fields, [](const Field& f) {
                   return "{\"label\":" + quote(f.label) + ",\"kind\":" + quote(kinds[f.kind]) + ",\"example\":" +
                          quote(f.example) + ",\"options\":" + jsonArray(f.options, quote) + "}";
               }) + "}";
    });
}

}  // namespace dsal
