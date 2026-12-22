// Copyright (c) 2026 shadow345340 (MIT License)

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "../include/tiny_gc.hpp"

struct Node : tiny_gc::GcObject {
    int id = 0;
    Node* peer = nullptr;

    explicit Node(int node_id) : id(node_id) {}

    void trace(tiny_gc::Tracer& tracer) override {
        tracer.mark(peer);
    }
};

struct StageSnapshot {
    const char* stage;
    std::size_t live;
    std::size_t freed;
};

void print_ascii_report(const std::vector<StageSnapshot>& rows, std::size_t max_live, bool ok) {
    const int bar_width = 28;
    std::cout << "+----------------------------------------------------------------------+\n";
    std::cout << "| tiny-gc-cpp | mark-and-sweep cycle & auto-threshold demo             |\n";
    std::cout << "+----------------------------------------------------------------------+\n";
    for (const auto& r : rows) {
        int filled = max_live == 0 ? 0
            : static_cast<int>(std::round((static_cast<double>(r.live) / max_live) * bar_width));
        filled = std::clamp(filled, 0, bar_width);
        std::string bar(filled, '#');
        bar.append(bar_width - filled, '.');
        std::cout << "| " << std::left << std::setw(18) << r.stage
                  << " [" << bar << "] live="
                  << std::right << std::setw(3) << r.live
                  << " freed=" << std::setw(3) << r.freed << " |\n";
    }
    std::cout << "+----------------------------------------------------------------------+\n";
    std::cout << "| Verification: " << (ok ? "PASS" : "FAIL")
              << " (cycles A <-> B reclaimed with zero manual delete)  |\n";
    std::cout << "+----------------------------------------------------------------------+\n";
}

int main() {
    tiny_gc::Heap heap(12);
    std::vector<StageSnapshot> snapshots;

    // Keep one live cycle (A <-> B) anchored by a Root handle.
    tiny_gc::Root<Node> keep_a(heap, heap.alloc<Node>(1));
    Node* keep_b = heap.alloc<Node>(2);
    keep_a->peer = keep_b;
    keep_b->peer = keep_a.get();

    // Create 20 unreachable cycles (40 nodes) inside a temporary scope.
    for (int i = 0; i < 20; ++i) {
        tiny_gc::Root<Node> tmp(heap, heap.alloc<Node>(100 + i * 2));
        Node* partner = heap.alloc<Node>(101 + i * 2);
        tmp->peer = partner;
        partner->peer = tmp.get();
    }

    auto s1 = heap.stats();
    snapshots.push_back({"after auto-alloc", s1.live_objects, s1.total_freed});

    heap.collect();
    auto s2 = heap.stats();
    snapshots.push_back({"after collect()", s2.live_objects, s2.total_freed});

    // Drop the last root so even the anchored A <-> B cycle becomes garbage.
    keep_a.reset(nullptr);
    heap.collect();
    auto s3 = heap.stats();
    snapshots.push_back({"after drop root", s3.live_objects, s3.total_freed});

    std::size_t peak = std::max({s1.live_objects, s2.live_objects, s3.live_objects, std::size_t{1}});
    bool ok = (s2.live_objects == 2) && (s3.live_objects == 0) && (s3.total_freed == s3.total_allocated);
    print_ascii_report(snapshots, peak, ok);
    return ok ? 0 : 1;
}