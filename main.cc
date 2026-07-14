#include <ctime>
#include <iostream>
#include <string>

#include "absl/flags/flag.h"
#include "absl/flags/parse.h"
#include "absl/flags/usage.h"
#include "glog/logging.h"
#include "tsp.h"

ABSL_FLAG(std::string, graph_file, "", "File with input graph");
ABSL_FLAG(std::string, algorithm, "closest_neighbor",
          "Algorithm to choose: brute_force, closest_neighbor, 1, or 2.");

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
