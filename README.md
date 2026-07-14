# TSP Implementations
Zhach's Implementation and Optimization of the TSP problem

## Goals
The main goal is to combine some TSP solutions together in C++ and try to compare them.

## How
I want to make a structure where I can read in a graph, choose and algorithm with a group of enums, and then it can run said algorithm.

The idea is really just to have a plug an play option with algorithms. All I need to do is send them is a "Graph" structure and then I expect either a string of the shortest path or an error with the graph (like it's not a completed graph).

## Build and run

This repo currently uses Bazel.

```bash
bazel build :tsp_main
bazel test :tsp_test
```

Run both supported algorithms against the same graph and compare the printed `Path` and `Cost of this path is` lines:

```bash
bazel run :tsp_main -- --graph_file=graph5.txt --algorithm=closest_neighbor
bazel run :tsp_main -- --graph_file=graph5.txt --algorithm=brute_force
```

`--algorithm` accepts named values (`closest_neighbor`, `brute_force`) and the older numeric values (`2`, `1`) for compatibility.

Graph files are plain text:

1. One city name per line.
2. A blank line.
3. One edge per line: `<city_a> <city_b> <cost>`.

The parser validates missing files, malformed edges, unknown cities, duplicate cities, and invalid/negative costs.

## Structure
The structure is simple enough.

1. Read in arguments
2. Parse in graph file into an object
3. Send graph to chosen algorithm
4. Include the return-to-start edge in the tour path/cost
5. Time the algorithm
6. Get result and print out path and time it took

## Supported algorithms

This MVP supports and tests two algorithms:

1. Brute force: checks all city permutations and returns the cheapest complete tour.
2. Closest neighbor heuristic: tries each city as a start and repeatedly visits the cheapest unvisited neighbor.

## Deferred roadmap

Keep the repo focused on correctness for the current MVP before adding more TSP algorithms. Future candidates from [Traveling Salesman Problem: An Overview of Applications, Formulations, and Solution Approaches](https://cdn.intechopen.com/pdfs/12736/intechtraveling_salesman_problem_an_overview_of_applications_formulations_and_solution_approaches.pdf) are deferred:

1. Held–Karp algorithm
2. Shortest edge heuristic
3. Subtour heuristic
4. Genetic algorithm
5. Ant colony
6. Christofides heuristic
