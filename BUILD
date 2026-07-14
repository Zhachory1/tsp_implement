filegroup(
    name = "test_files",
    srcs = glob(["*.txt"]),
)

TSP_LIB_DEPS = [
    "@com_google_absl//absl/status:status",
    "@com_google_absl//absl/status:statusor",
    "@com_google_absl//absl/strings:strings",
]

TSP_CLI_DEPS = [
    "@com_google_absl//absl/flags:flag",
    "@com_google_absl//absl/flags:parse",
    "@com_google_absl//absl/flags:usage",
    "@com_github_google_glog//:glog",
]

cc_library(
    name = "tsp_lib",
    srcs = ["tsp.cc"],
    hdrs = ["tsp.h"],
    deps = TSP_LIB_DEPS,
)

cc_binary(
    name = "tsp_main",
    srcs = ["main.cc"],
    data = [":test_files"],
    deps = [":tsp_lib"] + TSP_CLI_DEPS,
)

cc_test(
    name = "tsp_test",
    srcs = ["tsp_test.cc"],
    deps = [":tsp_lib"],
)
