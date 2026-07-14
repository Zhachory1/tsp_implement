#define UNIT_TESTING
#include "test.cc"

#include <cassert>
#include <cstdlib>
#include <fstream>
#include <string>

void assert_closed_tour(const std::string& path) {
  const std::string separator = "--->";
  const size_t first_separator = path.find(separator);
  assert(first_separator != std::string::npos);
  const std::string start = path.substr(0, first_separator);
  assert(path.rfind(separator + start) == path.size() - start.size() - separator.size());
}

void assert_known_three_city_graph() {
  Graph graph = {
      {"A", {{"B", 1}, {"C", 10}}},
      {"B", {{"A", 1}, {"C", 2}}},
      {"C", {{"A", 10}, {"B", 2}}},
  };

  auto brute = brute_force(graph);
  assert(brute.ok());
  assert(brute->second == 13);
  assert_closed_tour(brute->first);

  auto nearest = closest_neighbor(graph);
  assert(nearest.ok());
  assert(nearest->second == 13);
  assert_closed_tour(nearest->first);
}

void assert_known_four_city_graph() {
  Graph graph = {
      {"A", {{"B", 10}, {"C", 15}, {"D", 20}}},
      {"B", {{"A", 10}, {"C", 35}, {"D", 25}}},
      {"C", {{"A", 15}, {"B", 35}, {"D", 30}}},
      {"D", {{"A", 20}, {"B", 25}, {"C", 30}}},
  };

  auto brute = brute_force(graph);
  assert(brute.ok());
  assert(brute->second == 80);
  assert_closed_tour(brute->first);

  auto nearest = closest_neighbor(graph);
  assert(nearest.ok());
  assert(nearest->second == 80);
  assert_closed_tour(nearest->first);
}

void assert_parse_algorithm() {
  auto closest = parseAlgorithm("closest_neighbor");
  assert(closest.ok() && closest.value() == Algorithm::kClosestNeighbor);

  auto closest_numeric = parseAlgorithm("2");
  assert(closest_numeric.ok() && closest_numeric.value() == Algorithm::kClosestNeighbor);

  auto brute = parseAlgorithm("brute_force");
  assert(brute.ok() && brute.value() == Algorithm::kBruteForce);

  auto brute_numeric = parseAlgorithm("1");
  assert(brute_numeric.ok() && brute_numeric.value() == Algorithm::kBruteForce);

  auto invalid = parseAlgorithm("held_karp");
  assert(!invalid.ok());
}

void assert_parse_graph_file() {
  const char* test_tmpdir = std::getenv("TEST_TMPDIR");
  const std::string path = std::string(test_tmpdir ? test_tmpdir : "/tmp") +
                           "/tsp_graph_test.txt";
  std::ofstream out(path);
  out << "A\nB\n\nA B 7\n";
  out.close();
  auto parsed = readInGraph(path);
  assert(parsed.ok());
  assert(parsed->at("A").at("B") == 7);
}

int main() {
  assert_known_three_city_graph();
  assert_known_four_city_graph();
  assert_parse_algorithm();
  assert_parse_graph_file();

  return 0;
}
