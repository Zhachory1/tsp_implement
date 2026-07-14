#include "tsp.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <exception>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"

absl::StatusOr<Algorithm> parseAlgorithm(const std::string& algorithm) {
  if (algorithm == "brute_force" || algorithm == "brute-force" || algorithm == "1") {
    return Algorithm::kBruteForce;
  }
  if (algorithm == "closest_neighbor" || algorithm == "closest-neighbor" ||
      algorithm == "nearest_neighbor" || algorithm == "nearest-neighbor" ||
      algorithm == "2") {
    return Algorithm::kClosestNeighbor;
  }
  return absl::InvalidArgumentError(
      absl::StrCat("Unknown algorithm '", algorithm,
                   "'. Use brute_force or closest_neighbor."));
}

template<typename InputIt>
std::string join(InputIt begin,
                 InputIt end,
                 const std::string & separator =", ",
                 const std::string & concluder ="")
{
    std::ostringstream ss;

    if(begin != end)
    {
        ss << *begin++;
    }

    while(begin != end)
    {
        ss << separator;
        ss << *begin++;
    }

    ss << concluder;
    return ss.str();
}

static inline std::string &ltrim(std::string &s) {
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](int c) {return !std::isspace(c);}));
    return s;
}

static inline std::string &rtrim(std::string &s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](int c) {return !std::isspace(c);}).base(), s.end());
    return s;
}

static inline std::string &trim(std::string &s) {
    return ltrim(rtrim(s));
}

std::vector<std::string> split(const std::string& s, char delimiter) {
  std::vector<std::string> tokens;
  std::string token;
  std::istringstream tokenStream(s);
  while ( std::getline(tokenStream, token, delimiter) ) {
    tokens.push_back(trim(token));
  }
  return tokens;
}

std::string least(const Graph& graph, const FoundCities& completed, std::string current_city, int& cost) {
  std::string nc;
  int min = INT_MAX;
  auto cities = graph.find(current_city);
  if (cities != graph.end()) {
    for (auto const& connected_city: cities->second) {
      std::string next_city = connected_city.first;
      if (completed.find(next_city) == completed.end()) {
        if (graph.at(current_city).at(next_city) < min) {
          min = graph.at(current_city).at(next_city);
          nc = next_city;
        }
      }
    }
    if (min != INT_MAX) {
      cost += min;
    }
  }
  return nc;
}

absl::StatusOr<TspResult> closest_neighbor(const Graph& graph) {
  TspResult best_result = {"", INT_MAX};
  for(auto it = graph.begin(); it != graph.end(); ++it) {
    std::string start_city = it->first;
    std::string current_city = start_city;
    FoundCities completed;
    completed.insert(start_city);
    int cost = 0;
    std::string path = current_city;
    while (completed.size() < graph.size()) {
      std::string next_city = least(graph, completed, current_city, cost);
      if (next_city.empty()) {
        return absl::FailedPreconditionError("Graph is not complete.");
      }
      path.append("--->");
      path.append(next_city);
      completed.insert(next_city);
      current_city = next_city;
    }
    auto return_edge = graph.at(current_city).find(start_city);
    if (return_edge == graph.at(current_city).end()) {
      return absl::FailedPreconditionError("Graph is not complete.");
    }
    cost += return_edge->second;
    path.append("--->");
    path.append(start_city);
    if (cost < best_result.second) {
      best_result.first = path;
      best_result.second = cost;
    }
  }
  return best_result;
}

absl::StatusOr<TspResult> brute_force(const Graph& graph) {
  TspResult best_result = {"", INT_MAX};
  std::vector<std::string> keys;
  keys.reserve(graph.size());

  for( auto kv : graph ) {
      keys.push_back(kv.first);
  }

  std::sort(keys.begin(), keys.end());

  do {
    int cost = 0;
    auto current = keys[0];
    bool validPath = true;
    for ( auto next : keys ) {
      const auto current_edges = graph.at(current);
      if ( next == current ) {
        continue;
      } else if (current_edges.find(next) != current_edges.end()) {
        cost += current_edges.at(next);
        current = next;
      } else  {
        validPath = false;
      }
      if (!validPath) {
        break;
      }
    }
    if (validPath) {
      const auto return_edge = graph.at(current).find(keys[0]);
      if (return_edge == graph.at(current).end()) {
        validPath = false;
      } else {
        cost += return_edge->second;
      }
    }
    if (validPath && cost < best_result.second) {
      best_result.second = cost;
      best_result.first = join(keys.begin(), keys.end(), "--->", "--->" + keys[0]);
    }
  } while(std::next_permutation(keys.begin(), keys.end()));

  if (best_result.second == INT_MAX) {
    return absl::FailedPreconditionError("Graph is not complete.");
  }
  return best_result;
}

absl::StatusOr<Graph> readInGraph(std::string filename) {
  if (filename.empty()) {
    return absl::InvalidArgumentError("--graph_file is required.");
  }

  Graph graph;
  std::string line;
  std::ifstream f(filename);
  if (!f.is_open()) {
    return absl::NotFoundError(absl::StrCat("Could not open graph file: ", filename));
  }

  bool doneWithNodes = false;
  int line_number = 0;
  while (std::getline(f, line)) {
    line_number++;
    std::string trimmed = trim(line);
    if (trimmed.empty()) {
      doneWithNodes = true;
      continue;
    }

    if (doneWithNodes) {
      auto tokens = split(trimmed, ' ');
      if (tokens.size() != 3) {
        return absl::InvalidArgumentError(
            absl::StrCat("Invalid edge on line ", line_number,
                         ": expected '<city_a> <city_b> <cost>'."));
      }
      int cost;
      try {
        cost = std::stoi(tokens[2]);
      } catch (const std::exception&) {
        return absl::InvalidArgumentError(
            absl::StrCat("Invalid edge cost on line ", line_number, ": ", tokens[2]));
      }
      if (cost < 0) {
        return absl::InvalidArgumentError(
            absl::StrCat("Invalid negative edge cost on line ", line_number, "."));
      }
      auto a_edges = graph.find(tokens[0]);
      auto b_edges = graph.find(tokens[1]);
      if (a_edges == graph.end() || b_edges == graph.end()) {
        return absl::InvalidArgumentError(
            absl::StrCat("Unknown city in edge on line ", line_number, "."));
      }
      a_edges->second.insert({tokens[1], cost});
      b_edges->second.insert({tokens[0], cost});
    } else {
      if (graph.find(trimmed) != graph.end()) {
        return absl::InvalidArgumentError(
            absl::StrCat("Duplicate city on line ", line_number, ": ", trimmed));
      }
      std::unordered_map<std::string, int> temp;
      graph.insert(std::make_pair(trimmed, temp));
    }
  }

  if (graph.empty()) {
    return absl::InvalidArgumentError("Graph file does not contain any cities.");
  }
  return graph;
}
