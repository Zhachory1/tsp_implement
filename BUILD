filegroup(
    name = "test_files",
    srcs = glob(["*.txt"]),
)

TSP_DEPS = [
    "@com_google_absl//absl/flags:flag",
    "@com_google_absl//absl/flags:parse",
    "@com_google_absl//absl/flags:usage",
    "@com_google_absl//absl/status:status",
    "@com_google_absl//absl/status:statusor",
    "@com_google_absl//absl/strings:strings",
    "@com_github_google_glog//:glog",
]

cc_binary(
    name = "tsp_main",
    deps = TSP_DEPS,
    srcs = ["test.cc", "tsp.h"],
    data = [":test_files"],
)

cc_test(
    name = "tsp_test",
    deps = TSP_DEPS,
    srcs = ["tsp_test.cc", "tsp.h"],
)