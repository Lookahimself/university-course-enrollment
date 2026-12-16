// Randomised tests: each hand-written structure is checked against a brute-force
// or standard-library oracle. Prints PASS/FAIL per structure.
#include <algorithm>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <string>
#include <tuple>
#include <unordered_map>
#include <vector>

#include "ds/Digraph.h"
#include "ds/HashMap.h"
#include "ds/IntervalSet.h"
#include "ds/PriorityQueue.h"
#include "Model.h"

static int failures = 0;
#define CHECK(cond, msg)                                     \
    do {                                                     \
        if (!(cond)) {                                       \
            std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); \
            ++failures;                                      \
            return;                                          \
        }                                                    \
    } while (0)

struct IntLess {
    bool operator()(int a, int b) const { return a < b; }
};

void testPriorityQueue() {
    std::mt19937 rng(7);
    for (int round = 0; round < 200; ++round) {
        ds::PriorityQueue<int, IntLess> pq;
        std::multiset<int> oracle;
        for (int op = 0; op < 300; ++op) {
            if (oracle.empty() || rng() % 3) {
                int v = static_cast<int>(rng() % 1000);
                pq.push(v);
                oracle.insert(v);
            } else {
                CHECK(pq.top() == *oracle.begin(), "heap top differs from oracle min");
                CHECK(pq.pop() == *oracle.begin(), "heap pop differs from oracle min");
                oracle.erase(oracle.begin());
            }
            CHECK(pq.size() == oracle.size(), "heap size");
        }
    }
    // Waitlist key: Level desc, request TS asc, GPA desc, ticket asc.
    ds::PriorityQueue<WaitEntry, WaitPriority> wl;
    std::vector<WaitEntry> entries;
    long long ticket = 0;
    for (int i = 0; i < 500; ++i)
        entries.push_back(WaitEntry{i, 1 + static_cast<int>(rng() % 4), static_cast<int>(rng() % 20),
                                    static_cast<double>(rng() % 5), ++ticket});
    for (const auto& e : entries) wl.push(e);
    std::sort(entries.begin(), entries.end(), WaitPriority());
    for (const auto& e : entries) CHECK(wl.pop().ticket == e.ticket, "waitlist order differs from sorted key");
    std::printf("PASS PriorityQueue (binary heap) + waitlist key\n");
}

void testHashMap() {
    std::mt19937 rng(11);
    ds::HashMap<std::string, int> map;
    std::unordered_map<std::string, int> oracle;
    for (int op = 0; op < 50000; ++op) {
        std::string key = "S" + std::to_string(rng() % 3000);
        int kind = static_cast<int>(rng() % 3);
        if (kind == 0) {
            int v = static_cast<int>(rng());
            CHECK(map.put(key, v) == (oracle.find(key) == oracle.end()), "put new/overwrite flag");
            oracle[key] = v;
        } else if (kind == 1) {
            CHECK(map.erase(key) == (oracle.erase(key) == 1), "erase result");
        } else {
            const int* got = map.find(key);
            auto it = oracle.find(key);
            CHECK((got != nullptr) == (it != oracle.end()), "find presence");
            if (got) CHECK(*got == it->second, "find value");
        }
        CHECK(map.size() == oracle.size(), "size");
    }
    ds::HashMap<std::string, int> copy = map;  // deep copy
    copy.put("only-in-copy", 1);
    CHECK(!map.contains("only-in-copy"), "copy is independent");
    ds::HashSet<int> set;
    for (int i = 0; i < 1000; ++i) set.insert(i * 7);
    for (int i = 0; i < 1000; ++i) CHECK(set.contains(i * 7) && !set.contains(i * 7 + 1), "hash set membership");
    std::printf("PASS HashMap / HashSet (separate chaining)\n");
}

void testIntervalSet() {
    std::mt19937 rng(23);
    for (int round = 0; round < 300; ++round) {
        ds::IntervalSet set;
        std::vector<ds::Interval> oracle;
        int nextId = 0;
        for (int op = 0; op < 120; ++op) {
            int s = static_cast<int>(rng() % 200), len = 1 + static_cast<int>(rng() % 40);
            int e = s + len;
            if (oracle.empty() || rng() % 3) {
                ds::Interval iv{s, e, nextId++};
                set.insert(iv);
                oracle.push_back(iv);
            } else {
                std::size_t pick = rng() % oracle.size();
                CHECK(set.erase(oracle[pick].start, oracle[pick].id), "erase existing");
                oracle.erase(oracle.begin() + static_cast<long>(pick));
            }
            CHECK(set.validate(), "AVL balance / order / maxEnd augmentation");
            int exclude = oracle.empty() ? -1 : oracle[rng() % oracle.size()].id;
            int got = set.findOverlap(s, e, exclude);
            bool any = false;
            for (const auto& iv : oracle)
                if (iv.id != exclude && ds::IntervalSet::overlaps(iv.start, iv.end, s, e)) any = true;
            CHECK((got != -1) == any, "overlap query matches brute force");
            if (got != -1) {
                auto it = std::find_if(oracle.begin(), oracle.end(), [&](const ds::Interval& iv) { return iv.id == got; });
                CHECK(it != oracle.end() && ds::IntervalSet::overlaps(it->start, it->end, s, e), "reported interval overlaps");
            }
        }
    }
    ds::IntervalSet touch;
    touch.insert({100, 115, 1});
    CHECK(touch.findOverlap(115, 130) == -1, "half-open: back-to-back slots do not clash");
    CHECK(touch.findOverlap(114, 130) == 1, "one minute overlap clashes");
    std::printf("PASS IntervalSet (AVL interval tree)\n");
}

void testDigraph() {
    ds::Digraph g;
    for (int i = 0; i < 5; ++i) g.addVertex();
    g.addEdge(0, 1);
    g.addEdge(1, 2);
    g.addEdge(0, 3);
    std::vector<int> cycle;
    CHECK(!g.findCycle(cycle), "acyclic graph has no cycle");
    CHECK(g.topologicalOrder().size() == 5, "full topological order");
    CHECK(!g.addEdge(0, 1), "duplicate edge ignored");
    g.addEdge(2, 0);
    CHECK(g.findCycle(cycle) && cycle.size() == 3, "3-cycle found");
    CHECK(g.prerequisitesOf(1).size() == 1 && g.prerequisitesOf(1)[0] == 0, "reverse adjacency");
    std::printf("PASS Digraph (DFS cycle detection, Kahn topo order)\n");
}

int main() {
    testPriorityQueue();
    testHashMap();
    testIntervalSet();
    testDigraph();
    if (failures) {
        std::printf("%d FAILURE(S)\n", failures);
        return 1;
    }
    std::printf("ALL DATA-STRUCTURE TESTS PASSED\n");
    return 0;
}
