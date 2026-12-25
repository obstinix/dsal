# dsal

31 data structure and algorithm implementations in C++20, and a site where you step through each of them on your own input.

The animation is not a separate reimplementation. The C++ code records its own steps, is compiled to WebAssembly, and runs in the browser. Each state on screen comes from that run, and the source panel marks the C++ statement that produced it.

![Quick sort, part way through a partition, next to the C++ line being executed](assets/screenshots/quick-sort.png)

[Open the site](https://dsal-xi.vercel.app) | [Demo video (45 seconds)](https://github.com/obstinix/dsal/releases/download/v1.0.0/dsal-demo.mp4)

## What you can do

- Run any algorithm on your own values, graph, expression or list of operations.
- Play, pause, go back and forward, or drag along the strip. The strip has one mark per step: short for comparisons, tall for writes.
- Follow the matching line in the real source file.
- Share a link: the input is part of the address.

| AVL dictionary | Prim's algorithm | On a phone |
|---|---|---|
| ![AVL dictionary after a rotation](assets/screenshots/avl-dictionary.png) | ![Prim's algorithm comparing edges](assets/screenshots/prim.png) | <img src="assets/screenshots/phone.png" alt="Linked list on a phone screen" width="260"> |

## Algorithms

| Category | Implementation | Time | Extra space |
|---|---|---|---|
| Sorting | [Bubble sort](src/algorithms/bubble_sort.hpp) | O(n²), O(n) if already sorted | O(1) |
|  | [Selection sort](src/algorithms/selection_sort.hpp) | O(n²) | O(1) |
|  | [Insertion sort](src/algorithms/insertion_sort.hpp) | O(n²), O(n) if already sorted | O(1) |
|  | [Merge sort](src/algorithms/merge_sort.hpp) | O(n log n) | O(n) |
|  | [Quick sort](src/algorithms/quick_sort.hpp) | O(n log n) on average, O(n²) at worst | O(log n) on average |
|  | [Heap sort](src/algorithms/heap_sort.hpp) | O(n log n) | O(1) |
| Searching | [Linear search](src/algorithms/linear_search.hpp) | O(n) | O(1) |
|  | [Binary search](src/algorithms/binary_search.hpp) | O(log n) | O(1) |
| Stacks and queues | [Balanced brackets](src/algorithms/balanced_brackets.hpp) | O(n) | O(n) |
|  | [Infix to postfix](src/algorithms/infix_to_postfix.hpp) | O(n) | O(n) |
|  | [Evaluate postfix](src/algorithms/evaluate_postfix.hpp) | O(n) | O(n) |
|  | [Circular queue](src/algorithms/circular_queue.hpp) | O(1) per operation | O(capacity) |
| Linked lists | [Singly linked list](src/algorithms/linked_list.hpp) | O(1) prepend, O(n) append, remove, reverse | O(n) |
| Hashing | [Linear probing](src/algorithms/linear_probing.hpp) | O(1) on average, O(n) as the table fills | O(size) |
|  | [Linear probing with replacement](src/algorithms/probing_with_replacement.hpp) | O(1) on average, O(n) as the table fills | O(size) |
|  | [Quadratic probing](src/algorithms/quadratic_probing.hpp) | O(1) on average, O(n) as the table fills | O(size) |
| Sets | [Set operations](src/algorithms/set_operations.hpp) | O(n · m) | O(n + m) |
| Trees | [Book index](src/algorithms/book_index.hpp) | O(n) | O(n) |
|  | [BST insertion](src/algorithms/bst_insert.hpp) | O(height) per key | O(n) |
|  | [BST search](src/algorithms/bst_search.hpp) | O(height) | O(1) |
|  | [BST mirror](src/algorithms/bst_mirror.hpp) | O(n) | O(height) |
|  | [Tree traversals](src/algorithms/tree_traversals.hpp) | O(n) | O(height), O(n) for level order |
|  | [Expression tree](src/algorithms/expression_tree.hpp) | O(n) | O(n) |
|  | [AVL dictionary](src/algorithms/avl_dictionary.hpp) | O(log n) per operation | O(n) |
|  | [Optimal BST](src/algorithms/optimal_bst.hpp) | O(n³) | O(n²) |
| Heaps | [Max heap](src/algorithms/max_heap.hpp) | O(n) | O(1) |
| Graphs | [Breadth-first search](src/algorithms/breadth_first.hpp) | O(V + E) | O(V) |
|  | [Depth-first search](src/algorithms/depth_first.hpp) | O(V²) with an adjacency matrix | O(V) |
|  | [Prim's spanning tree](src/algorithms/prim.hpp) | O(V · E) | O(V + E) |
| Files | [Sequential file](src/algorithms/sequential_file.hpp) | O(n) per operation | O(1) in memory |
|  | [Direct-access file](src/algorithms/direct_access_file.hpp) | O(1) on average | O(slots) for the index |

## How it works

```mermaid
flowchart LR
    A[src/algorithms<br/>one file per algorithm] --> R[registry.cpp<br/>input checks, catalogue]
    T[trace.hpp<br/>records steps as JSON] --- A
    R --> C[main.cpp<br/>command line]
    R --> K[test_dsal.cpp<br/>tests]
    R --> W[wasm.cpp]
    W -- Zig / Clang --> M[dsal.wasm]
    M --> S[web<br/>TypeScript site]
    A -. shown as source .-> S
```

An algorithm reports a step with `t.before(...)`, which describes the next statement, or `t.after(...)`, which describes the previous one:

```cpp
t.before(Op::Compare, "Is " + str(a[j]) + " less than " + str(pivot) + "?", {row("Array", a, ...)});
if (a[j] < pivot) {
    std::swap(a[boundary], a[j]);
```

`std::source_location` stores the line of each call. The site uses it to mark the statement next to the call, and hides the calls themselves unless you ask to see them. A test checks that every line recorded for the examples still matches the source.

## Command line

Needs CMake 3.20 and a C++20 compiler.

```bash
cmake -B build
cmake --build build
./build/dsal list
./build/dsal run binary-search "2 4 6 8 10 12" 10 --steps
```

```text
Compare the middle value 6 with 10
Compare the middle value 10 with 10
10 is at position 4
2 compare steps, 0 write steps
```

Without input, `run` uses the algorithm's example. `--json` prints the full trace.

## Site

Needs Node.js 22.

```bash
cd web
npm ci
npm run dev
```

The compiled module is committed, so this works without a WebAssembly toolchain. After changing C++ code, rebuild it from the repository root:

```bash
pip install ziglang==0.17.1
node scripts/build-wasm.mjs
```

The site is static. `vercel.json` holds its build settings.

## Tests

```bash
ctest --test-dir build --output-on-failure
npm test --prefix web
```

The C++ tests compare each algorithm with an independent reference on random input: sorts with `std::sort`, Prim with Kruskal, the AVL dictionary with `std::map` plus a balance check after every change, optimal trees with exhaustive search, and record files with a map. The site tests run the WebAssembly module itself.

## Limitations

- Inputs are capped (for example 16 values for a sort, 12 graph nodes) so that the steps stay readable. The caps are in the input checks, not in the algorithms.
- Step counts are the steps the code reports. Copying a merged run back counts as one write, for instance, so the counts are not a benchmark.
- The two file algorithms accept any C++ stream, including real files. The command line and the site give them an in-memory one.
- Balanced brackets and expressions accept ASCII only.
