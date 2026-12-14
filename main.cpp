#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <string>
#include <vector>

using namespace std;

struct Op {
    string type;
    int a, b;
};

int findRoot(int x, vector<int>& parent) {
    if (parent[x] != x) parent[x] = findRoot(parent[x], parent); // path compression
    return parent[x];
}

void uniteDSU(int a, int b, vector<int>& parent, vector<int>& sz) {
    a = findRoot(a, parent);
    b = findRoot(b, parent);
    if (a == b) return;
    if (sz[a] < sz[b]) swap(a, b); // union by size
    parent[b] = a;
    sz[a] += sz[b];
}

bool connectedBFS(int a, int b, int n, const vector<vector<int>>& adj) {
    vector<int> comp(n, -1);
    queue<int> q;
    int id = 0;

    for (int i = 0; i < n; i++) {
        if (comp[i] != -1) continue;
        comp[i] = id;
        q.push(i);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (int v : adj[u]) {
                if (comp[v] == -1) {
                    comp[v] = id;
                    q.push(v);
                }
            }
        }
        id++;
    }
    return comp[a] == comp[b];
}

vector<string> runGraph(int n, const vector<Op>& ops, double& ms, size_t& mem) {
    vector<string> out;
    auto t1 = chrono::steady_clock::now();
    vector<vector<int>> adj(n);
    for (const auto& op : ops) {
        if (op.a < 0 || op.a >= n || op.b < 0 || op.b >= n) {
            out.push_back("INVALID");
        } else if (op.type == "UNION") {
            if (op.a != op.b) {
                adj[op.a].push_back(op.b);
                adj[op.b].push_back(op.a);
            }
        } else {
            out.push_back(connectedBFS(op.a, op.b, n, adj) ? "YES" : "NO");
        }
    }
    ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t1).count();
    mem = adj.capacity() * sizeof(vector<int>) + n * sizeof(int);
    for (int i = 0; i < n; i++) mem += adj[i].capacity() * sizeof(int);
    return out;
}

vector<string> runDSU(int n, const vector<Op>& ops, double& ms, size_t& mem) {
    vector<string> out;
    auto t1 = chrono::steady_clock::now();
    vector<int> parent(n), sz(n, 1);
    for (int i = 0; i < n; i++) parent[i] = i;

    for (const auto& op : ops) {
        if (op.a < 0 || op.a >= n || op.b < 0 || op.b >= n) {
            out.push_back("INVALID");
        } else if (op.type == "UNION") {
            uniteDSU(op.a, op.b, parent, sz);
        } else {
            out.push_back(findRoot(op.a, parent) == findRoot(op.b, parent) ? "YES" : "NO");
        }
    }
    ms = chrono::duration<double, milli>(chrono::steady_clock::now() - t1).count();
    mem = (parent.capacity() + sz.capacity()) * sizeof(int);
    return out;
}

int runTests() {
    struct Test { string name; int n; vector<Op> ops; vector<string> exp; };
    vector<Test> tests = {
        {"Test 1: Basic connectivity", 5, {{"UNION", 0, 1}, {"UNION", 1, 2}, {"FIND", 0, 2}}, {"YES"}},
        {"Test 2: Disconnected participants", 5, {{"UNION", 0, 1}, {"FIND", 0, 4}}, {"NO"}},
        {"Test 3: Repeated union", 4, {{"UNION", 0, 1}, {"UNION", 0, 1}, {"FIND", 0, 1}, {"FIND", 0, 2}}, {"YES", "NO"}},
        {"Test 4: Self-query", 4, {{"FIND", 2, 2}}, {"YES"}},
        {"Test 5: Query before any merge", 5, {{"FIND", 1, 3}}, {"NO"}},
        {"Test 6: Multiple components", 5, {{"UNION", 0, 1}, {"UNION", 2, 3}, {"FIND", 0, 1}, {"FIND", 2, 3}, {"FIND", 0, 3}}, {"YES", "YES", "NO"}},
        {"Test 7: All connected", 5, {{"UNION", 0, 1}, {"UNION", 1, 2}, {"UNION", 2, 3}, {"UNION", 3, 4}, {"FIND", 0, 4}, {"FIND", 1, 3}}, {"YES", "YES"}},
        {"Test 8: Empty operations (N=0)", 0, {}, {}},
        {"Test 9: Single participant", 1, {{"FIND", 0, 0}}, {"YES"}},
        {"Test 10: Invalid IDs", 4, {{"UNION", -1, 2}, {"FIND", 0, 4}, {"UNION", 1, 2}, {"FIND", 1, 2}}, {"INVALID", "INVALID", "YES"}},
        {"Test 11: Spec example", 6, {{"FIND", 0, 1}, {"UNION", 0, 1}, {"UNION", 1, 2}, {"FIND", 0, 2}, {"UNION", 3, 4}, {"FIND", 0, 4}, {"FIND", 3, 4}}, {"NO", "YES", "NO", "YES"}}
    };

    vector<Op> chain;
    for (int i = 0; i < 498; i++) chain.push_back({"UNION", i, i + 1});
    chain.push_back({"UNION", 0, 1});
    chain.push_back({"FIND", 0, 498});
    chain.push_back({"FIND", 0, 499});
    tests.push_back({"Test 12: Large chain & unreachable node", 500, chain, {"YES", "NO"}});

    int passed = 0;
    double ms = 0;
    size_t mem = 0;
    cout << "=== CORRECTNESS TESTS ===\n";
    for (const auto& t : tests) {
        bool ok = (runGraph(t.n, t.ops, ms, mem) == t.exp) && (runDSU(t.n, t.ops, ms, mem) == t.exp);
        cout << (ok ? "[PASS] " : "[FAIL] ") << t.name << "\n";
        passed += ok;
    }
    cout << "Passed " << passed << "/" << tests.size() << " tests.\n";
    return passed == static_cast<int>(tests.size()) ? 0 : 1;
}

unsigned int nextRand(unsigned int& s) {
    return s = s * 1664525u + 1013904223u;
}

vector<Op> makeWorkload(int n, int numOps, unsigned int seed) {
    vector<Op> ops;
    vector<pair<int, int>> hist;
    for (int i = 0; i < max(5, numOps / 20) && (int)ops.size() < numOps; i++) {
        ops.push_back({"FIND", (int)(nextRand(seed) % n), (int)(nextRand(seed) % n)});
    }
    while ((int)ops.size() < numOps) {
        if ((int)(nextRand(seed) % 100) < 65) {
            if (!hist.empty() && (nextRand(seed) % 100) < 15) {
                auto p = hist[nextRand(seed) % hist.size()];
                ops.push_back({"UNION", p.first, p.second});
            } else {
                int a = nextRand(seed) % n, b = nextRand(seed) % n;
                ops.push_back({"UNION", a, b});
                hist.push_back({a, b});
            }
        } else {
            int q = nextRand(seed) % 100;
            if (q < 10) {
                int a = nextRand(seed) % n;
                ops.push_back({"FIND", a, a});
            } else if (q < 45 && !hist.empty()) {
                auto p = hist[nextRand(seed) % hist.size()];
                ops.push_back({"FIND", p.first, p.second});
            } else {
                ops.push_back({"FIND", (int)(nextRand(seed) % n), (int)(nextRand(seed) % n)});
            }
        }
    }
    return ops;
}

int runBenchmarks(const string& csvPath) {
    vector<int> sizes = {100, 500, 1000, 5000, 10000, 50000};
    int runs = 5;
    unsigned int seed = 632026u;

    ofstream csv;
    if (!csvPath.empty()) {
        csv.open(csvPath);
        csv << "Dataset_Size,Number_of_Operations,Number_of_Union_Operations,Number_of_Find_Queries,"
               "Approach,Average_Runtime_ms,Memory_Observation,Correctness\n";
    }

    cout << left << setw(8) << "N" << setw(8) << "Ops" << setw(13) << "Graph_ms"
         << setw(13) << "DSU_ms" << setw(12) << "Graph_KB" << setw(12) << "DSU_KB" << "Match\n";

    for (int n : sizes) {
        int numOps = min(n, 10000);
        vector<Op> ops = makeWorkload(n, numOps, seed + n);
        int unions = count_if(ops.begin(), ops.end(), [](const Op& o) { return o.type == "UNION"; });
        int finds = numOps - unions;

        double gSum = 0, dSum = 0;
        size_t gMem = 0, dMem = 0;
        bool ok = true;

        for (int r = 0; r < runs; r++) {
            double gMs = 0, dMs = 0;
            if (runGraph(n, ops, gMs, gMem) != runDSU(n, ops, dMs, dMem)) ok = false;
            gSum += gMs;
            dSum += dMs;
        }

        double gAvg = gSum / runs, dAvg = dSum / runs;
        double gKB = gMem / 1024.0, dKB = dMem / 1024.0;
        string status = ok ? "PASS" : "FAIL";

        cout << left << setw(8) << n << setw(8) << numOps << fixed << setprecision(4)
             << setw(13) << gAvg << setw(13) << dAvg << setprecision(2)
             << setw(12) << gKB << setw(12) << dKB << status << "\n";

        if (csv.is_open()) {
            csv << n << "," << numOps << "," << unions << "," << finds << ",Graph BFS,"
                << fixed << setprecision(4) << gAvg << "," << setprecision(2) << gKB << " KB (adj+comp)," << status << "\n";
            csv << n << "," << numOps << "," << unions << "," << finds << ",Optimized DSU,"
                << fixed << setprecision(4) << dAvg << "," << setprecision(2) << dKB << " KB (parent+size)," << status << "\n";
        }
    }
    return 0;
}

int runDemo() {
    vector<Op> ops = {
        {"FIND", 0, 1}, {"UNION", 0, 1}, {"UNION", 1, 2}, {"FIND", 0, 2},
        {"UNION", 3, 4}, {"FIND", 0, 4}, {"FIND", 3, 4}
    };
    int n = 6;
    vector<int> parent(n), sz(n, 1);
    for (int i = 0; i < n; i++) parent[i] = i;
    vector<vector<int>> adj(n);

    cout << "Demo (N=6):\n";
    for (const auto& op : ops) {
        cout << op.type << " " << op.a << " " << op.b;
        if (op.type == "UNION") {
            uniteDSU(op.a, op.b, parent, sz);
            if (op.a != op.b) { adj[op.a].push_back(op.b); adj[op.b].push_back(op.a); }
            cout << "\n";
        } else {
            bool ans = (findRoot(op.a, parent) == findRoot(op.b, parent));
            if (ans != connectedBFS(op.a, op.b, n, adj)) return 1;
            cout << " -> " << (ans ? "YES" : "NO") << "\n";
        }
    }
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc >= 2 && string(argv[1]) == "--test") return runTests();
    if (argc >= 2 && string(argv[1]) == "--bench") return runBenchmarks(argc >= 3 ? argv[2] : "");
    if (argc >= 2 && string(argv[1]) == "--demo") return runDemo();

    int n;
    if (!(cin >> n) || n < 0) return 0;

    int m = -1;
    string firstCmd;
    if (cin >> firstCmd) {
        bool isNum = !firstCmd.empty() && all_of(firstCmd.begin(), firstCmd.end(), ::isdigit);
        if (isNum) { m = stoi(firstCmd); firstCmd.clear(); }
    }

    vector<int> parent(n), sz(n, 1);
    for (int i = 0; i < n; i++) parent[i] = i;
    vector<vector<int>> adj(n);

    for (int i = 0; m < 0 || i < m; i++) {
        string cmd = firstCmd;
        firstCmd.clear();
        if (cmd.empty() && !(cin >> cmd)) break;
        if (cmd == "q" || cmd == "Q") break;
        int a, b;
        if (!(cin >> a >> b)) break;
        if (a < 0 || a >= n || b < 0 || b >= n) {
            cout << "Error: Invalid participant ID (" << a << ", " << b << ").\n";
            continue;
        }
        if (cmd == "u" || cmd == "U" || cmd == "UNION" || cmd == "union") {
            uniteDSU(a, b, parent, sz);
            if (a != b) { adj[a].push_back(b); adj[b].push_back(a); }
        } else if (cmd == "f" || cmd == "F" || cmd == "FIND" || cmd == "find") {
            bool ans = (findRoot(a, parent) == findRoot(b, parent));
            if (ans != connectedBFS(a, b, n, adj)) return 1;
            cout << (ans ? "YES" : "NO") << "\n";
        }
    }
    return 0;
}
