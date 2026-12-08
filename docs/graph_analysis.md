# Graph Theory Laboratory

## Objective
This lab introduces a simple graph representation and explores core graph operations and algorithms.

## Required operations
Students must implement:

- addVertex
- addEdge
- removeVertex
- removeEdge
- containsVertex
- containsEdge
- neighbors
- weight
- BFS
- DFS
- hasPath
- shortestPath

## Analysis expectations
Students should explain:

- the adjacency list representation and its benefits;
- the time complexity of graph traversal operations;
- the difference between BFS and DFS;
- why shortest path is more complex than connectivity testing;
- how edge weights affect shortest path calculations;
- how graph algorithms scale for large networks.

## Big-O focus
Students should discuss:

- vertex insertion and lookup cost;
- adjacency list traversal cost;
- BFS and DFS complexity;
- path detection and shortest-path complexity;
- space complexity for a sparse graph representation.

## Short writing prompt
Explain why adjacency lists are often preferred over adjacency matrices for sparse graphs, and describe a scenario where a weighted graph is more realistic than an unweighted one.


# Lab 15 — Graph Analysis

## 1. How the Graph Is Stored

This graph is **weighted** and **directed**. It is built on an adjacency list made of two hash maps:

| Member        | Type                                                   | What it holds                                |
|---------------|--------------------------------------------------------|----------------------------------------------|
| `adjacency_`  | `unordered_map<string, vector<string>>`                | maps a vertex to the vertices it points to   |
| `weights_`    | `unordered_map<pair<string,string>, int, PairHash>`    | maps an edge `(from, to)` to its weight      |

Throughout this write-up, **V** is the vertex count, **E** is the edge count, and **deg(v)** is the
number of edges leaving `v`. Lookups in a hash map take O(1) time on average. In the unlikely case
where many keys collide, a lookup can degrade to O(n).

**Adjacency list vs. adjacency matrix.** A matrix always reserves O(V²) space, even when most of
those cells are empty. An adjacency list only stores the edges that actually exist, so its memory
is O(V + E). That matters for sparse graphs, where E is far smaller than V². The usual advantage of
a matrix is an O(1) answer to "does u→v exist?" This implementation keeps that advantage by checking
the `(u, v)` key in `weights_` rather than searching through u's neighbor list.

**Choices made in the implementation**
- Every edge points in one direction only. Calling `addEdge("A","B")` does not add `B → A`. The
  tests depend on this: after adding `A→B` and `B→C`, `hasPath("C","A")` must return false.
- When `addEdge` is given an endpoint that doesn't exist yet, it adds that vertex first. Adding an
  edge that already exists fails, and the first weight stays in place.
- Each neighbor list stays in the order its edges were added, so BFS and DFS produce the same
  output every time.
- Asking for the `weight()` of an edge that isn't there throws `std::out_of_range`.
- `shortestPath` finds the route with the smallest **total weight** using Dijkstra's algorithm,
  rather than the route with the fewest edges. It expects every weight to be zero or positive.

## 2. Running Time of Each Operation

| Operation            | Average time            | Explanation                                                         |
|----------------------|-------------------------|---------------------------------------------------------------------|
| `addVertex`          | O(1)                    | a single insert into the hash map                                   |
| `addEdge`            | O(1)                    | check `weights_` for a duplicate, then append to the vector         |
| `removeEdge`         | O(deg(from))            | searches `from`'s neighbor vector one element at a time             |
| `removeVertex`       | O(V + E)                | every neighbor list has to be checked for edges pointing in         |
| `containsVertex`     | O(1)                    | one hash lookup                                                     |
| `containsEdge`       | O(1)                    | one hash lookup in `weights_`                                       |
| `weight`             | O(1)                    | one hash lookup in `weights_`                                       |
| `neighbors`          | O(deg(v))               | returns a copy of the neighbor vector                               |
| `vertexCount`/`empty`| O(1)                    | reads the map's size                                                |
| `edgeCount`          | O(V)                    | adds up every list's size; a running counter would make this O(1)   |
| `vertices`           | O(V log V)              | gathers the vertices, then sorts them                               |
| `edges`              | O(E log E)              | gathers the edges, then sorts them                                  |
| `bfs` / `dfs`        | O(V + E)                | each vertex is processed once and each edge is looked at once       |
| `hasPath`            | O(V + E) worst case     | a BFS that quits early once it reaches the target                   |
| `shortestPath`       | O((V + E) log V)        | Dijkstra backed by a binary-heap priority queue                     |

**Memory:** Storing the graph itself takes O(V + E). BFS, DFS and `hasPath` need O(V) more for the
visited set plus their queue or stack. Dijkstra can need up to O(V + E) more. That's because it
never removes outdated heap entries. It just skips them when they come out, so the heap can hold
as many entries as there were successful edge relaxations.

## 3. Traversal Algorithms

### BFS (breadth-first search)
BFS works with a **queue** and explores the graph one layer at a time. First comes the starting
vertex, then everything one edge from it, then everything two edges from it, and so on. A vertex
is marked as visited as soon as it's added to the queue (not when it's removed), so it can never
be queued twice. In a graph without weights, the order BFS discovers vertices gives the path with
the fewest edges to each one.

For the edges A→B, A→C, B→D, C→E, running BFS from A gives `A B C D E`.

### DFS (depth-first search)
DFS works with a **stack**. This version manages the stack itself instead of using recursion, so
a graph with a very long chain can't cause a stack overflow. DFS keeps going down one branch until
it runs out of new vertices, then backs up and tries the next branch. The neighbors are pushed
onto the stack in reverse, so the neighbor that was added first comes off first. This gives the
same order a recursive DFS would.

For the same edges, running DFS from A gives `A B D C E`.

Each traversal takes O(V + E) time. The visited set guarantees every vertex is handled only once.
Each vertex's neighbor list is scanned only once, and all the lists together hold E entries.

## 4. Reachability and Shortest Paths

**`hasPath(from, to)`** does a BFS starting at `from` and returns true the moment it finds `to`.
In the worst case, where `to` can't be reached, it explores everything reachable from `from`, which
is still O(V + E). Any vertex counts as having a path to itself.

**`shortestPath(from, to)`** is an implementation of **Dijkstra's algorithm**:
1. Give `from` a distance of 0 and add `(0, from)` to a min-heap.
2. Take out the vertex with the lowest distance. If that heap entry is outdated (it has a larger
   distance than the best one already recorded), ignore it.
3. Look at each edge `current → next` with weight `w`. If going through `current` gives a total of
   `dist[current] + w` that is lower than `dist[next]`, save the new distance, set
   `previous[next] = current`, and add the new entry to the heap.
4. As soon as `to` comes out of the heap, stop. Its distance can't improve after that.
5. To build the path, start at `to`, follow the `previous` links back to `from`, and reverse the list.

Every successful relaxation can push one entry onto the heap at O(log V) each. That gives a total
of O((V + E) log V).

**Why BFS isn't enough here.** BFS finds the path with the fewest edges, but it ignores weights.
Take the test graph A→B (1), A→C (5), B→D (2), C→D (1). Both routes to D use two edges, but
A→B→D costs 3 and A→C→D costs 6. Dijkstra picks `A B D`, the cheaper one. Now take A→B (10),
A→C (1), C→D (1), D→B (1). BFS would choose the single edge A→B, which costs 10. Dijkstra finds
A→C→D→B, which costs only 3.

**Limitation:** Dijkstra can give wrong answers when an edge has a negative weight. Graphs like that
need Bellman-Ford instead, which runs in O(V·E).

## 5. Ways This Could Be Improved
- Keep a running count of edges so `edgeCount()` becomes O(1).
- Store a second list of incoming edges for each vertex. Then `removeVertex` would only take
  O(deg_in + deg_out) rather than O(V + E), but the graph would use more memory.
- Store each vertex's neighbors in an `unordered_set` instead of a vector. That makes `removeEdge`
  O(1), but traversal order would no longer be predictable.

## 6. Testing
The code passes all 14 Catch2 test cases (56 assertions). It was compiled with
`-Wall -Wextra -Wpedantic` and run with AddressSanitizer and UndefinedBehaviorSanitizer turned on.
Extra checks were also run for graphs with cycles, a start vertex that doesn't exist,
`from == to`, `weight()` throwing on a missing edge, and a graph where the cheapest path has more
edges than the direct one.