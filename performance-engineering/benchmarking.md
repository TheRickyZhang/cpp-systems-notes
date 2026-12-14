When benchmarking cheap operations, measure a batch.

Be aware of potential compiler optimizations for unused values.

# Google Benchmark
```cpp
static void BM_Sum(benchmark::State& state) {
  std::vector<int> v(state.range(0), 1);          // setup, untimed
  for (auto _ : state)                            // timed; iteration count chosen automatically (the batch)
    benchmark::DoNotOptimize(std::accumulate(v.begin(), v.end(), 0));   // keeps the unused result alive
}
BENCHMARK(BM_Sum)->Range(1 << 10, 1 << 20);
BENCHMARK_MAIN();
```

    --benchmark_filter=<regex>              run a subset
    --benchmark_repetitions=10              adds mean / median / stddev / cv rows
    --benchmark_report_aggregates_only=true
    --benchmark_format=json                 machine-readable
    --benchmark_out=<file>                  also write results to a file

`tools/compare.py benchmarks old.json new.json`: per-benchmark delta, plus a U-test p-value when both sides have repetitions
