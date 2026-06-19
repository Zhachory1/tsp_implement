// test.cc
// Solve the traveling Salesman problem.
//
// To compile, use this command:
//  bazel build :tsp_main
// To run, use this command:
//  bazel run :tsp_main -- --graph_file=file_name.txt

#include <algorithm>
#include <cctype>
#include <climits>
#include <exception>
#include <fstream>
#include <functional>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"
#include "absl/status/status.h"
#include "absl/status/statusor.h"
#include "absl/strings/str_cat.h"
#include "glog/logging.h"
#include "tsp.h"

ABSL_FLAG(std::string, graph_file, "", "File with input graph");
ABSL_FLAG(std::string, algorithm, "closest_neighbor",
          "Algorithm to choose: brute_force, closest_neighbor, 1, or 2.");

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

template<typename K, typename V>
void print_map(std::unordered_map<K,V> const &m) {
    for (auto const& pair: m) {
        LOG(INFO) << "{" << pair.first << ": " << pair.second << "}";
    }
}

template<typename InputIt>
std::string join(InputIt begin,
                 InputIt end,
                 const std::string & separator =", ",  // see 1.
                 const std::string & concluder ="")    // see 1.
{
    std::ostringstream ss;

    if(begin != end)
    {
        ss << *begin++; // see 3.
    }

    while(begin != end) // see 3.
    {
        ss << separator;
        ss << *begin++;
    }

    ss << concluder;
    return ss.str();
}

// trim from start
static inline std::string &ltrim(std::string &s) {
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), [](int c) {return !std::isspace(c);}));
    return s;
}

// trim from end
static inline std::string &rtrim(std::string &s) {
    s.erase(std::find_if(s.rbegin(), s.rend(), [](int c) {return !std::isspace(c);}).base(), s.end());
    return s;
}

// trim from both ends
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

// closest_neigher hueristically solves TSP by making a graph of closest neighbors
//
// params:
//  graph -> Graph object with entire graph in map<key, map<key, cost>> structure
//
// returns:
//  statusor<TspResult> containing an error if something fails. else the best tsp
//    result found
//
// Basically, we go through all the nodes as the start city. From the start city,
//  we choose the closest neighbor and go through. We continue until we have went
//  through all the citys. Store path and cost. Try the next start_city. If that
//  result is better than the last result, switch them. repeat until all start
//  cities have been done. Return result.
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

// brute_force greedily solves TSP by making checking all permutations
//
// params:
//  graph -> Graph object with entire graph in map<key, map<key, cost>> structure
//
// returns:
//  statusor<TspResult> containing an error if something fails. else the best tsp
//    result found
//
// Basically I just create a permutation of nodes 1 by 1. If the permutation is
//  valid path, I check it with my current best and store it if it's better. The
//  algo ends when I have checked all the permutations.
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

#ifndef UNIT_TESTING
int main(int argc, char** argv) {
  google::InitGoogleLogging(argv[0]);
  absl::SetProgramUsageMessage(
    "This program solves TSP with an algorithm of your choosing.");
  absl::ParseCommandLine(argc, argv);

  absl::StatusOr<Graph> graph_or = readInGraph(absl::GetFlag(FLAGS_graph_file));
  if (!graph_or.ok()) {
    std::cout << graph_or.status().ToString() << "\n";
    return 1;
  }
  const Graph& graph = graph_or.value();
  LOG(INFO) << "Graph size: " << graph.size();

  absl::StatusOr<Algorithm> algo_or = parseAlgorithm(absl::GetFlag(FLAGS_algorithm));
  if (!algo_or.ok()) {
    std::cout << algo_or.status().ToString() << "\n";
    return 1;
  }
  const Algorithm algo = algo_or.value();

  absl::StatusOr<TspResult> result;
  double duration;
  std::clock_t start = std::clock();
  switch (algo) {
    case Algorithm::kBruteForce:
      LOG(INFO) << "Running the brute force algorithm...";
      result = brute_force(graph);
      break;
    case Algorithm::kClosestNeighbor:
      LOG(INFO) << "Running the closest neighbor algorithm...";
      result = closest_neighbor(graph);
      break;
    default:
      LOG(ERROR) << "Please input a valid algorithm.";
      return 1;
  }
  duration = ( std::clock() - start ) / (double) CLOCKS_PER_SEC;


  if (result.ok()) {
    std::cout << "Path: " << result->first << "\n";
    std::cout << "Cost of this path is: " << result->second << "\n";
    std::cout << "Seconds it took: "<< duration <<'\n';
  } else {
    std::cout << result.status().ToString() << "\n";
  }
  return 0;
}
#endif
