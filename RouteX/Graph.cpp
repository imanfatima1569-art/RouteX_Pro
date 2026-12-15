#include "Graph.h"
#include "DataStructures.h"

Graph::Graph() : n(0) {
    for (int i = 0; i < MAX_NODES; ++i) { adj[i] = nullptr; xs[i] = ys[i] = 0; }
}

Graph::~Graph() { clearEdges(); }

int Graph::addVertex(const QString& nm, int px, int py) {
    if (n >= MAX_NODES) return -1;
    names[n] = nm;
    xs[n] = px;
    ys[n] = py;
    return n++;
}

void Graph::clearEdges() {
    for (int i = 0; i < MAX_NODES; ++i) {
        EdgeNode* e = adj[i];
        while (e) { EdgeNode* t = e; e = e->next; delete t; }
        adj[i] = nullptr;
    }
}

void Graph::addRoad(int a, int b, int dist, RoadStatus status) {
    EdgeNode* e1 = new EdgeNode{b, dist, status, adj[a]};
    adj[a] = e1;
    EdgeNode* e2 = new EdgeNode{a, dist, status, adj[b]};
    adj[b] = e2;
}

double Graph::edgeCost(int dist, RoadStatus s, bool emergency) {
    switch (s) {
    case ROAD_OPEN:      return dist;
    case ROAD_CONGESTED: return emergency ? dist * 1.5 : dist * 3.0;
    default:             return -1.0;   // blocked
    }
}

const EdgeNode* Graph::edgeBetween(int a, int b) const {
    for (const EdgeNode* e = adj[a]; e; e = e->next)
        if (e->to == b) return e;
    return nullptr;
}

// parent[] -> route. A Stack reverses dst..src into src..dst.
void Graph::fillResult(RouteResult& r, const int* parent, int src, int dst) const {
    Stack<int> st;
    for (int v = dst; v != -1; v = parent[v]) {
        st.push(v);
        if (v == src) break;
    }
    r.len = 0;
    int prev = -1;
    int v;
    r.distance = 0;
    r.cost = 0.0;
    while (st.pop(v)) {
        if (r.len < MAX_NODES) r.nodes[r.len++] = v;
        if (prev != -1) {
            const EdgeNode* e = edgeBetween(prev, v);
            if (e) {
                r.distance += e->dist;
                r.cost     += edgeCost(e->dist, e->status, r.emergency);
            }
        }
        prev = v;
    }
    r.found = (r.len > 0 && r.nodes[0] == src && r.nodes[r.len - 1] == dst);
}

RouteResult Graph::shortestPath(int src, int dst, bool emergency) const {
    RouteResult r;
    r.from = src; r.to = dst; r.emergency = emergency;
    r.algo = emergency ? "Dijkstra (Emergency priority)" : "Dijkstra (Traffic-aware)";
    if (src < 0 || dst < 0 || src >= n || dst >= n) return r;

    const double INF = 1e18;
    double dist[MAX_NODES];
    bool   done[MAX_NODES];
    int    parent[MAX_NODES];
    for (int i = 0; i < n; ++i) { dist[i] = INF; done[i] = false; parent[i] = -1; }
    dist[src] = 0;

    for (int it = 0; it < n; ++it) {
        int u = -1;
        for (int i = 0; i < n; ++i)
            if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1) break;
        done[u] = true;
        if (u == dst) break;
        for (const EdgeNode* e = adj[u]; e; e = e->next) {
            double c = edgeCost(e->dist, e->status, emergency);
            if (c < 0) continue;                         // blocked road
            if (dist[u] + c < dist[e->to]) {
                dist[e->to]   = dist[u] + c;
                parent[e->to] = u;
            }
        }
    }
    if (dist[dst] >= INF) return r;                       // unreachable
    fillResult(r, parent, src, dst);
    return r;
}

RouteResult Graph::fewestRoads(int src, int dst) const {
    RouteResult r;
    r.from = src; r.to = dst; r.emergency = false;
    r.algo = "BFS (Fewest roads)";
    if (src < 0 || dst < 0 || src >= n || dst >= n) return r;

    bool seen[MAX_NODES];
    int  parent[MAX_NODES];
    for (int i = 0; i < n; ++i) { seen[i] = false; parent[i] = -1; }

    Queue<int> q;
    q.enqueue(src);
    seen[src] = true;
    int u;
    while (q.dequeue(u)) {
        if (u == dst) break;
        for (const EdgeNode* e = adj[u]; e; e = e->next) {
            if (e->status == ROAD_BLOCKED || seen[e->to]) continue;
            seen[e->to] = true;
            parent[e->to] = u;
            q.enqueue(e->to);
        }
    }
    if (!seen[dst]) return r;
    fillResult(r, parent, src, dst);
    return r;
}
