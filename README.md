# Low-Latency Limit Order Book & Matching Engine (C++20)

A deterministic, zero-allocation **Price-Time Priority (FIFO)** Limit Order Book and matching engine built in C++20, engineered for low tail latency and cache locality.

## Key Features
- **Order Types & Exchange Semantics:** Supports `Limit`, `Market`, $O(1)$ `Cancel`, and exchange-standard `Modify` (preserves time priority on quantity reduction; cancels and re-inserts on price change or quantity increase).
- **Zero-Allocation Hot Path:** Eliminates dynamic heap allocations (`new`/`delete`) across matching, order insertion, cancellation, and modification.
- **Deterministic & Verified:** Validated across 6 automated **GoogleTest** suites covering resting order FIFO priority, partial/multi-level sweeps at maker prices, non-resting market orders, cancel edge cases, and modify time-priority rules.

---

## Architecture

```text
OrderBook
 ├── pool_          : OrderPool (contiguous std::vector<OrderNode>, O(1) free-list)
 ├── askbook_       : std::vector<PriceLevel> (flat price-indexed array, tracks best_ask_)
 ├── bidbook_       : std::vector<PriceLevel> (flat price-indexed array, tracks best_bid_)
 └── order_lookup_  : std::vector<OrderNode*> (direct-indexed O(1) order lookup, 8B/entry)
```

Each `PriceLevel` is a lightweight **intrusive doubly-linked list** (`head*`, `tail*` — 16 bytes) pointing directly into nodes owned by `OrderPool`, achieving $O(1)$ FIFO matching at the head and $O(1)$ arbitrary cancellation in the middle without pointer-chasing heap fragmentation.

---

## Performance Optimization & Benchmarks

- **Workload:** 200,000 randomized operations (`seed=1105`: 65% Limit, 5% Market, 25% Cancel, 5% Modify) with warm-up passes, producing identical deterministic output (`116,712` trades, `5,462` cancellations) across all phases.
- **Environment:** Apple Silicon, C++20, Release (`-O3`), `std::chrono::steady_clock`.

| Optimization Stage | Throughput (ops/sec) | Avg (ns) | p50 (ns) | p99 (ns) | p99.9 (ns) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Phase 1: STL Baseline** (`std::map`, `std::list`, `std::unordered_map`) | 7.16M | 119 | 83 | 375 | 4,791 |
| **Phase 2.1: Reusable Trade Buffer** (0 allocs per trade) | 8.75M | 97 | 83 | 334 | 3,459 |
| **Phase 2.2: `OrderPool` + Intrusive `PriceLevel`** (0 node allocs) | 9.53M | 87 | 83 | 333 | 1,209 |
| **Phase 2.3: Flat $O(1)$ Price & Lookup Arrays (5-Run Median)** | **13.06M** | **57** | **42** | **250** | **958** |
| **Phase 2.3: Peak Run** | **14.83M** | **49** | **42** | **167** | **958** |

- **Overall Improvement (Baseline → 5-Run Median):** **+82.4% (1.82×)** throughput, **-52.1%** average latency, **-80.0% (5.0×)** p99.9 tail latency.
- *Note on OS Jitter:* Benchmarks were run on macOS without CPU core pinning (`isolcpus` / `pthread_setaffinity_np`), so occasional OS scheduler preemptions appear in `MAX` latency while `p50` remains locked at 42 ns across all runs.

---

## Design Tradeoffs & Production Scalability

Replacing `std::map` and `std::unordered_map` with direct-indexed flat arrays trades modest contiguous memory (~3 MB for 20K price ticks and 300K orders, fitting comfortably in L2/L3 cache) for $O(1)$ deterministic access and zero rehashing spikes.

For production exchange feeds with unbounded price ranges or non-sequential 64-bit `OrderId`s, this design extends cleanly to:
1. **Hybrid Price Book:** A flat sliding-window array centered around the mid-price (`index = price - min_price`) backed by a fallback `std::map` for deep out-of-the-money orders.
2. **Open-Addressing Hash Table:** Replacing the flat `order_lookup_` array with a cache-friendly flat hash map (e.g., Robin Hood hashing) to handle sparse 64-bit IDs without pointer chasing.

---

## Build, Test & Benchmark

```bash
# 1. Configure & run unit tests (Debug)
cmake -B build -G Ninja
cmake --build build && ./build/lob_tests

# 2. Configure & run latency benchmark (Release -O3)
cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target lob_bench
./build-release/lob_bench
```
