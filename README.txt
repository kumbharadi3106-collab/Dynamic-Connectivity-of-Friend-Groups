Case Study No. 63: Dynamic Connectivity of Friend Groups
Topic: Disjoint Set Union (DSU)

What This Program Does:
Tracks friend groups as participants meet (UNION a b) and answers whether two
participants are connected through a chain of meetings (FIND a b).

Algorithms Implemented (in main.cpp):
1. Graph BFS: Adjacency list that recomputes connected components using BFS on
   every FIND query.
2. Optimized DSU: Uses parent[] and size[] arrays with Path Compression and
   Union by Size.

Requirements:
- A C++17 compiler (such as g++ or clang++)

Compilation Command:
  g++ -std=c++17 main.cpp -o main

Execution Commands:
1. Quick built-in demo (no typing needed):
   ./main --demo

2. Interactive / standard input mode:
   ./main

   Input format (M is optional):
   First line: N (or N M)
   Commands:   u a b (or UNION a b)  |  f a b (or FIND a b)  |  q to quit

   Short example:
   5
   u 0 1
   f 0 1
   f 0 2
   q

3. Run correctness test suite (12 test cases):
   ./main --test

4. Run performance benchmarks (5 runs per dataset, optional CSV output):
   ./main --bench ../Submission_Documents/benchmark_results.csv
