From broad to specific:
- Benchmarking: how fast is it under a specific workload?
- Profiling: where are time and resources going?
- Tracing: what happened exactly, in what order?

Instrumentation / observability: measurement and analysis of data collection

Benchmarking:
    Google Benchmark

Profiling:
    perf
    VTune
    Tracy

Tracing:
    Perfetto
    ftrace
    Tracy
    strace (syscalls)

Simulation:
    Cachegrind
    llvm-mca

Dynamic analysis:
    Valgrind
    sanitizers

# Process
1. Goal: a metric (throughput, p99 latency), a representative workload, and a target. Without a target there is no stopping point.
2. Baseline: a benchmark that reproduces the number in one command, with known run-to-run noise.
3. Characterize (`perf stat`): what kind of slow is it?
4. Locate (`perf record` / `perf report`): where is it?
5. Hypothesize: a specific cause plus the counter it should move ("pointer chasing makes this loop memory-bound; a contiguous array should cut LLC misses").
6. Change one thing and re-run the same benchmark. Keep it only if the gain exceeds the noise and the predicted counter moved; otherwise revert.
7. Repeat from 3, since the bottleneck moves after every fix. Stop at the target or when the profile is flat.

## Baseline
- Build as shipped, plus symbols: `-O2 -g -fno-omit-frame-pointer`
- Quiet machine: pinned core (`taskset -c N`), performance governor, nothing else running
- Microbenchmark one hot piece for fast iteration (benchmarking.md), then confirm every win on the end-to-end workload

## Characterize: perf stat
    perf stat ./bench                  task-clock, context switches, migrations, page faults, cycles, instructions, branch misses
    perf stat -d ./bench               + L1 / LLC loads and misses
    perf stat --topdown ./bench        retiring / bad speculation / frontend / backend split
    perf stat -r 10 ./bench            repeat, print mean and stddev
    perf stat -e <event,...> ./bench   chosen events (`perf list`)

How to read:
Pass 0: Check no context switches / CPU migrations (single core)
- "CPUs utilized" well below 1 means it is waiting (IO, locks, syscalls), not computing: trace it instead of profiling the CPU
Pass 1: look at runtime, cycles, instructions, and page faults. Cycles per second (hertz) and instructions per cycle (IPC) are useful
Pass 2: Look at work breakdown (what was the outcome of micro-ops, aka uops which are the smallest hardware ops). Categories and fixes in profiling.md

## Locate: perf record / perf report
    perf record -g ./bench                   sample stacks through frame pointers
    perf record --call-graph dwarf ./bench   stacks without frame pointers, much larger perf.data
    perf record -e cache-misses -g ./bench   sample on an event: where the misses are, not where the time is
    perf report                              children = function + callees, self = function's own code
    perf report --no-children                sort by self
    perf annotate <symbol>                   samples per instruction
    perf diff old.data new.data              what moved between two runs

- Using perf report is helpful for a breakdown, but can be a little imprecise since "now" is not a very precise concept (skid: a sample lands a few instructions after the one that caused it)
- Flame graph: width = share of samples. Useful when the cost is spread over a call tree rather than in one function

# Profiling techniques
## Sampling (statistical)
Taking random samples of stack trace to probabilistically measure how long we spend in each function (perf)
- Probably the most effective
- Cons: inline functions are invisible

## Instrumentation
Add timers / hooks to explicitly record metrics
- Cons: more comprehensive, but more expensive and difficult to implement. Need some care to not add too much overhead

## Program simulation
Cachegrind = simulator, for deterministic measure of "work" for comparison
- Replaces "interesting" instructions with software data structures that mock the hardware (20x slowdown)
- Doesn't need code since just inspects the binary
- Naming scheme: I = instruction, D = data, B = branch. 1 = L1, L = last level, m = miss, r = read, w = write, c = conditional

LLVM-mca = Machine Code analyzer, for determining what piece of hardware (functional unit) is causing the bottleneck for a specific section of code

# Agents on a performance investigation
The process is mechanical once every step is a command with text output; that is what lets agents run it.

Make it drivable:
- One command that builds, runs the benchmark, and prints the metric with its noise
- Text / JSON output everywhere: `perf report --stdio`, `perf annotate --stdio`, `perf stat -j`, `--benchmark_format=json`
- A correctness test suite as the guard: an agent optimizing a number will otherwise change behavior to move it

Human keeps: the metric, workload, target, what must not change (API, semantics), and the final review. Agents run steps 3-7.

Growing from one agent to several:
- One agent runs the whole process serially. Enough for most investigations.
- Parallel investigators: one hypothesis each, each in its own worktree. Hypotheses are independent but measurements are not: concurrent benchmarks on one machine contaminate each other, so runs queue for one pinned quiet core (or a dedicated machine).
- Independent verifier: re-measures a claimed win from the diff alone, without the investigator's reasoning. An agent handed the hypothesis tends to confirm it.
- Shared log: hypothesis, evidence, change, before / after, verdict. Dead ends included so they are not retried.

Failure modes:
- Noise reported as a win -> require repetitions and a gain beyond the noise
- Overfitting the benchmark (special-casing its input, dropping work it does not check) -> tests plus the end-to-end workload
- Wins that do not add up, each measured against the original baseline while overlapping -> re-baseline after every merge
