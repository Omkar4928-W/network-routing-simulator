\
#include <bits/stdc++.h>
using namespace std;

static const int INF = numeric_limits<int>::max() / 4;

// -----------------------------
// Network model
// -----------------------------
class Network {
public:
    // Adjacency: node -> (neighbor -> cost)
    unordered_map<string, unordered_map<string, int>> adj;

    // Failure simulation
    unordered_set<string> disabledRouters;                       // routers down
    set<pair<string,string>> disabledLinksUndirectedNormalized;  // normalized (min,max) for undirected

    // --- Topology ops ---
    void addRouter(const string& r) {
        adj.emplace(r, unordered_map<string,int>{});
    }

    bool hasRouter(const string& r) const {
        return adj.find(r) != adj.end();
    }

    void addLink(const string& a, const string& b, int cost) {
        if (!hasRouter(a)) addRouter(a);
        if (!hasRouter(b)) addRouter(b);
        adj[a][b] = cost;
        adj[b][a] = cost; // undirected
    }

    void removeLink(const string& a, const string& b) {
        if (hasRouter(a)) adj[a].erase(b);
        if (hasRouter(b)) adj[b].erase(a);
        auto k = normUndirected(a,b);
        disabledLinksUndirectedNormalized.erase(k);
    }

    void removeRouter(const string& r) {
        if (!hasRouter(r)) return;
        // erase edges to r
        for (auto& [u, nbrs] : adj) {
            if (u == r) continue;
            nbrs.erase(r);
        }
        adj.erase(r);
        disabledRouters.erase(r);

        // purge disabled links involving r
        vector<pair<string,string>> toErase;
        for (auto &p : disabledLinksUndirectedNormalized) {
            if (p.first == r || p.second == r) toErase.push_back(p);
        }
        for (auto &p : toErase) disabledLinksUndirectedNormalized.erase(p);
    }

    vector<string> routers() const {
        vector<string> r;
        r.reserve(adj.size());
        for (auto& kv : adj) r.push_back(kv.first);
        sort(r.begin(), r.end());
        return r;
    }

    // Neighbors visible to routing (respecting failures)
    vector<pair<string,int>> neighborsUp(const string& u) const {
        vector<pair<string,int>> out;
        if (!hasRouter(u)) return out;
        if (isRouterDown(u)) return out;
        for (auto& [v, w] : adj.at(u)) {
            if (isRouterDown(v)) continue;
            if (isLinkDown(u, v)) continue;
            out.emplace_back(v, w);
        }
        return out;
    }

    // --- Failure simulation ---
    void disableRouter(const string& r) {
        if (hasRouter(r)) disabledRouters.insert(r);
    }
    void enableRouter(const string& r) {
        disabledRouters.erase(r);
    }
    bool isRouterDown(const string& r) const {
        return disabledRouters.count(r) > 0;
    }

    void disableLink(const string& a, const string& b) {
        if (!hasRouter(a) || !hasRouter(b)) return;
        disabledLinksUndirectedNormalized.insert(normUndirected(a,b));
    }
    void enableLink(const string& a, const string& b) {
        disabledLinksUndirectedNormalized.erase(normUndirected(a,b));
    }
    bool isLinkDown(const string& a, const string& b) const {
        return disabledLinksUndirectedNormalized.count(normUndirected(a,b)) > 0;
    }

    // --- I/O ---
    // File format (lines):
    // LINK A B 5
    // ROUTER X
    // (Routers are auto-created by LINK lines as well.)
    bool saveToFile(const string& path) const {
        ofstream out(path);
        if (!out) return false;

        // Emit routers that might be isolated
        for (auto &r : routers()) out << "ROUTER " << r << "\n";

        // Emit undirected links without duplicates
        set<pair<string,string>> seen;
        for (auto &kv : adj) {
            for (auto &nb : kv.second) {
                auto k = normUndirected(kv.first, nb.first);
                if (seen.insert(k).second) {
                    out << "LINK " << k.first << " " << k.second << " " << nb.second << "\n";
                }
            }
        }

        // Failures
        for (auto &r : disabledRouters) out << "DOWN_ROUTER " << r << "\n";
        for (auto &p : disabledLinksUndirectedNormalized)
            out << "DOWN_LINK " << p.first << " " << p.second << "\n";

        return true;
    }

    bool loadFromFile(const string& path) {
        ifstream in(path);
        if (!in) return false;
        // Reset
        adj.clear();
        disabledRouters.clear();
        disabledLinksUndirectedNormalized.clear();

        string type;
        while (in >> type) {
            if (type == "ROUTER") {
                string r; in >> r; addRouter(r);
            } else if (type == "LINK") {
                string a,b; int w; in >> a >> b >> w; addLink(a,b,w);
            } else if (type == "DOWN_ROUTER") {
                string r; in >> r; disableRouter(r);
            } else if (type == "DOWN_LINK") {
                string a,b; in >> a >> b; disableLink(a,b);
            } else {
                string rest; getline(in, rest);
            }
        }
        return true;
    }

    // Export current UP-view topology to Graphviz DOT
    bool exportDOT(const string& path) const {
        ofstream out(path);
        if (!out) return false;
        out << "graph G {\n";
        out << "  node [shape=circle];\n";
        // nodes
        for (auto &r : routers()) {
            out << "  \"" << r << "\"";
            if (isRouterDown(r)) out << " [style=dashed,color=gray]";
            out << ";\n";
        }
        // edges (undirected unique)
        set<pair<string,string>> seen;
        for (auto &kv : adj) {
            const string &u = kv.first;
            for (auto &nb : kv.second) {
                const string &v = nb.first; int w = nb.second;
                auto k = normUndirected(u,v);
                if (!seen.insert(k).second) continue;
                bool down = isLinkDown(u,v) || isRouterDown(u) || isRouterDown(v);
                out << "  \"" << k.first << "\" -- \"" << k.second << "\" [label=\"" << w << "\"";
                if (down) out << ",style=dashed,color=gray";
                out << "];\n";
            }
        }
        out << "}\n";
        return true;
    }

    void printTopology() const {
        cout << "\n=== Network Topology (UP view) ===\n";
        for (auto &r : routers()) {
            cout << "Router " << r;
            if (isRouterDown(r)) cout << " [DOWN]";
            cout << " -> { ";
            bool first = true;
            if (!isRouterDown(r)) {
                for (auto &p : adj.at(r)) {
                    if (isRouterDown(p.first)) continue;
                    if (isLinkDown(r, p.first)) continue;
                    if (!first) cout << ", ";
                    cout << p.first << ":" << p.second;
                    first = false;
                }
            }
            cout << " }\n";
        }
        cout << "Disabled links: ";
        if (disabledLinksUndirectedNormalized.empty()) cout << "(none)\n";
        else {
            bool first=true;
            for (auto &p : disabledLinksUndirectedNormalized) {
                if (!first) cout << ", ";
                cout << "(" << p.first << "-" << p.second << ")";
                first=false;
            }
            cout << "\n";
        }
        cout << "===============================\n";
    }

    // For Bellman-Ford: edge list (UP view, undirected -> two directed)
    vector<tuple<string,string,int>> upEdgesDirected() const {
        vector<tuple<string,string,int>> E;
        for (auto &kv : adj) {
            const string &u = kv.first;
            if (isRouterDown(u)) continue;
            for (auto &nb : kv.second) {
                const string &v = nb.first;
                int w = nb.second;
                if (isRouterDown(v)) continue;
                if (isLinkDown(u, v)) continue;
                E.emplace_back(u, v, w);
            }
        }
        return E;
    }

private:
    static pair<string,string> normUndirected(const string& a, const string& b) {
        return (a < b) ? make_pair(a,b) : make_pair(b,a);
    }
};

// -----------------------------
// Routing algorithms (Strategy)
// -----------------------------
class RoutingResult {
public:
    int cost = INF;
    vector<string> path;
    string algorithm;
    bool negativeCycle = false;
};

class RoutingAlgorithm {
public:
    virtual ~RoutingAlgorithm() = default;
    virtual string name() const = 0;
    virtual RoutingResult shortestPath(const Network& net,
                                       const string& src,
                                       const string& dst) = 0;
};

class DijkstraRouting : public RoutingAlgorithm {
public:
    string name() const override { return "Dijkstra"; }

    RoutingResult shortestPath(const Network& net,
                               const string& src,
                               const string& dst) override {
        RoutingResult res; res.algorithm = name();
        if (!net.hasRouter(src) || !net.hasRouter(dst)) return res;
        if (net.isRouterDown(src) || net.isRouterDown(dst)) return res;

        unordered_map<string,int> dist;
        unordered_map<string,string> prev;
        struct State { int d; string u; };
        struct Cmp { bool operator()(const State& a, const State& b) const { return a.d > b.d; } };
        priority_queue<State, vector<State>, Cmp> pq;

        for (auto &r : net.routers()) dist[r] = INF;
        dist[src] = 0;
        pq.push({0, src});

        unordered_set<string> visited;

        while (!pq.empty()) {
            auto [d,u] = pq.top(); pq.pop();
            if (visited.count(u)) continue;
            visited.insert(u);
            if (d > dist[u]) continue;
            if (u == dst) break;

            for (auto &[v,w] : net.neighborsUp(u)) {
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    prev[v] = u;
                    pq.push({dist[v], v});
                }
            }
        }

        if (dist[dst] == INF) return res;
        res.cost = dist[dst];
        // reconstruct
        vector<string> rev;
        for (string at = dst; at != src; at = prev[at]) {
            rev.push_back(at);
            if (!prev.count(at)) { rev.clear(); break; }
        }
        if (rev.empty()) {
            if (src == dst) res.path = {src};
            else return res;
        } else {
            rev.push_back(src);
            reverse(rev.begin(), rev.end());
            res.path = rev;
        }
        return res;
    }
};

class BellmanFordRouting : public RoutingAlgorithm {
public:
    string name() const override { return "Bellman-Ford"; }

    RoutingResult shortestPath(const Network& net,
                               const string& src,
                               const string& dst) override {
        RoutingResult res; res.algorithm = name();
        if (!net.hasRouter(src) || !net.hasRouter(dst)) return res;
        if (net.isRouterDown(src) || net.isRouterDown(dst)) return res;

        auto nodes = net.routers();
        unordered_map<string,int> dist;
        unordered_map<string,string> prev;
        for (auto &n : nodes) dist[n] = INF;
        dist[src] = 0;

        auto edges = net.upEdgesDirected();

        // Relax V-1 times
        for (size_t i=1; i<nodes.size(); ++i) {
            bool changed = false;
            for (auto &[u,v,w] : edges) {
                if (dist[u] == INF) continue;
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    prev[v] = u;
                    changed = true;
                }
            }
            if (!changed) break;
        }

        // Detect negative cycles reachable from src
        for (auto &[u,v,w] : edges) {
            if (dist[u] != INF && dist[u] + w < dist[v]) {
                res.negativeCycle = true;
                break;
            }
        }

        if (dist[dst] == INF) return res;
        res.cost = dist[dst];

        // reconstruct
        vector<string> rev;
        for (string at = dst; at != src; at = prev[at]) {
            rev.push_back(at);
            if (!prev.count(at)) { rev.clear(); break; }
        }
        if (rev.empty()) {
            if (src == dst) res.path = {src};
            else return res;
        } else {
            rev.push_back(src);
            reverse(rev.begin(), rev.end());
            res.path = rev;
        }
        return res;
    }
};

// -----------------------------
// CLI helpers
// -----------------------------
void printMenu() {
    cout << R"(

======== Network Routing Simulator ========
1) Add router
2) Add/Update link (undirected)
3) Remove link
4) Remove router
5) List topology
6) Shortest path (Dijkstra)
7) Shortest path (Bellman-Ford)
8) Disable router
9) Enable router
10) Disable link
11) Enable link
12) Save topology to file
13) Load topology from file
14) Export Graphviz DOT
0) Exit
> )";
}

class RoutingResult;
void printResult(const RoutingResult& r, const string& src, const string& dst);

int readInt() {
    long long x;
    while (!(cin >> x)) { cin.clear(); cin.ignore(numeric_limits<streamsize>::max(), '\n'); cout << "Enter an integer: "; }
    return (int)x;
}

void printResult(const RoutingResult& r, const string& src, const string& dst) {
    cout << "\n[" << r.algorithm << "]";
    if (r.negativeCycle) {
        cout << " Warning: negative cycle detected (paths may be unreliable).";
    }
    if (r.cost == INF || r.path.empty()) {
        cout << "\nNo available path from " << src << " to " << dst << " under current failures.\n";
    } else {
        cout << "\nShortest path " << src << " -> " << dst << ": ";
        for (size_t i=0;i<r.path.size();++i) {
            if (i) cout << " -> ";
            cout << r.path[i];
        }
        cout << "  (Cost: " << r.cost << ")\n";
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Network net;
    DijkstraRouting dijk;
    BellmanFordRouting bellman;

    // Seed with a sample topology
    net.addLink("A","B",4);
    net.addLink("A","C",2);
    net.addLink("B","C",5);
    net.addLink("B","D",10);
    net.addLink("C","E",3);
    net.addLink("E","D",4);
    net.addLink("D","F",11);

    while (true) {
        printMenu();
        int choice = readInt();
        if (choice == 0) break;

        if (choice == 1) {
            cout << "Router name: ";
            string r; cin >> r;
            net.addRouter(r);
            cout << "Added router " << r << "\n";
        } else if (choice == 2) {
            cout << "Link endpoints and cost (u v w): ";
            string u,v; int w; cin >> u >> v >> w;
            net.addLink(u,v,w);
            cout << "Link " << u << "-" << v << " set to cost " << w << "\n";
        } else if (choice == 3) {
            cout << "Remove link (u v): ";
            string u,v; cin >> u >> v;
            net.removeLink(u,v);
            cout << "Removed link " << u << "-" << v << "\n";
        } else if (choice == 4) {
            cout << "Remove router: ";
            string r; cin >> r;
            net.removeRouter(r);
            cout << "Removed router " << r << "\n";
        } else if (choice == 5) {
            net.printTopology();
        } else if (choice == 6 || choice == 7) {
            cout << "Source and Destination (src dst): ";
            string s,t; cin >> s >> t;
            RoutingResult res = (choice == 6) ? dijk.shortestPath(net, s, t)
                                              : bellman.shortestPath(net, s, t);
            printResult(res, s, t);
        } else if (choice == 8) {
            cout << "Disable router: ";
            string r; cin >> r; net.disableRouter(r);
            cout << "Router " << r << " disabled.\n";
        } else if (choice == 9) {
            cout << "Enable router: ";
            string r; cin >> r; net.enableRouter(r);
            cout << "Router " << r << " enabled.\n";
        } else if (choice == 10) {
            cout << "Disable link (u v): ";
            string u,v; cin >> u >> v; net.disableLink(u,v);
            cout << "Link " << u << "-" << v << " disabled.\n";
        } else if (choice == 11) {
            cout << "Enable link (u v): ";
            string u,v; cin >> u >> v; net.enableLink(u,v);
            cout << "Link " << u << "-" << v << " enabled.\n";
        } else if (choice == 12) {
            cout << "File path to save: ";
            string p; cin >> p;
            cout << (net.saveToFile(p) ? "Saved.\n" : "Failed to save.\n");
        } else if (choice == 13) {
            cout << "File path to load: ";
            string p; cin >> p;
            cout << (net.loadFromFile(p) ? "Loaded.\n" : "Failed to load.\n");
        } else if (choice == 14) {
            cout << "DOT file path to export: ";
            string p; cin >> p;
            cout << (net.exportDOT(p) ? "Exported DOT.\n" : "Failed to export DOT.\n");
        } else {
            cout << "Unknown option.\n";
        }
    }

    cout << "Bye.\n";
    return 0;
}
