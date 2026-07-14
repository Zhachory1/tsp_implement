#include "tsp.h"

#include <cassert>
#include <cstdlib>
#include <fstream>
#include <string>

int main() {
  Graph graph = {
      {"A", {{"B", 1}, {"C", 10}}},
      {"B", {{"A", 1}, {"C", 2}}},
      {"C", {{"A", 10}, {"B", 2}}},
  };

  auto brute = brute_force(graph);
  assert(brute.ok());
  assert(brute->second == 13);
  assert(brute->first.rfind("--->A") == brute->first.size() - 5);

  auto nearest = closest_neighbor(graph);
  assert(nearest.ok());
  assert(nearest->second == 13);
  assert(nearest->first.find("--->") != std::string::npos);

  auto algo = parseAlgorithm("closest_neighbor");
  assert(algo.ok() && algo.value() == Algorithm::kClosestNeighbor);

  const char* test_tmpdir = std::getenv("TEST_TMPDIR");
  const std::string path = std::string(test_tmpdir ? test_tmpdir : "/tmp") +
                           "/tsp_graph_test.txt";
  std::ofstream out(path);
  out << "A\nB\n\nA B 7\n";
  out.close();
  auto parsed = readInGraph(path);
  assert(parsed.ok());
  assert(parsed->at("A").at("B") == 7);

  return 0;
}
