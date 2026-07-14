#ifndef TSP_IMPLEMENT_TSP_H_
#define TSP_IMPLEMENT_TSP_H_

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "absl/status/statusor.h"

using Graph = std::unordered_map<std::string, std::unordered_map<std::string, int>>;
using TspResult = std::pair<std::string, int>;
using FoundCities = std::unordered_set<std::string>;

enum class Algorithm { kUndefined, kBruteForce, kClosestNeighbor };

absl::StatusOr<Algorithm> parseAlgorithm(const std::string& algorithm);
absl::StatusOr<TspResult> closest_neighbor(const Graph& graph);
absl::StatusOr<TspResult> brute_force(const Graph& graph);
absl::StatusOr<Graph> readInGraph(std::string filename);
std::vector<std::string> split(const std::string& s, char delimiter);

#endif  // TSP_IMPLEMENT_TSP_H_
