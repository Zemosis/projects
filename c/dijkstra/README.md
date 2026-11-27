# Dijkstra's Algorithm (C)

Single-source shortest paths for the CS 483 project. Reads a weighted graph from an
edge-list file, prints the distance array, parent array and min-heap after every
iteration, then prints the shortest path from the start node to every reachable node.

## Build

    make

## Run

    ./dijkstra <graph-file> <directed|undirected> <start-node> [--trace | --no-trace]

The graph file has one edge per line, `u v w` separated by white space (two node ids
and a non-negative weight). Node ids can be 0-based, 1-based or sparse. Blank lines and
lines starting with `#` or `%` are skipped, and a missing weight counts as 1.

The per-iteration output is on by default for graphs with 100 nodes or fewer.
`--trace` turns it on for any size and `--no-trace` turns it off.

    ./dijkstra tests/small_undirected.txt undirected 1
    ./dijkstra tests/small_directed.txt directed 0

Runs in O((n + m) log n). A graph with 1,000,000 nodes and 5,000,000 edges takes
about 4.5 seconds, most of it reading the file and printing the paths.

## Files

- `main.c` command-line handling and driver
- `graph.c / include/graph.h` reads the edge list and builds the adjacency list
- `heap.c / include/heap.h` indexed binary min-heap with decrease-key
- `dijkstra.c / include/dijkstra.h` the algorithm and the output
- `util.c / include/util.h` small helpers
- `tools/gen_graph.py` generates random test graphs
- `tools/verify.py` checks the output against a Python heapq reference

## Testing

    python3 tools/gen_graph.py 1000000 5000000 big.txt
    ./dijkstra big.txt undirected 0 > out.txt
    python3 tools/verify.py big.txt undirected 0 out.txt
