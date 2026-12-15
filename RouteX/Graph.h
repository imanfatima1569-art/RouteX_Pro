#ifndef GRAPH_H
#define GRAPH_H
#include <QString>
#include "Models.h"

// Adjacency-list graph. Each vertex owns a hand-made singly linked list of edges.
struct EdgeNode {
    int        to;
    int        dist;
    RoadStatus status;
    EdgeNode*  next;
};

class Graph {
public:
    Graph();
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int  addVertex(const QString& name, int x, int y);   // returns vertex id
    int  vertexCount() const { return n; }
    QString name(int v) const { return names[v]; }
    int  x(int v) const { return xs[v]; }
    int  y(int v) const { return ys[v]; }

    void clearEdges();
    void addRoad(int a, int b, int dist, RoadStatus status);   // undirected

    // Dijkstra: traffic aware. Emergency vehicles suffer a smaller congestion penalty.
    RouteResult shortestPath(int src, int dst, bool emergency) const;
    // BFS using our own Queue: fewest number of roads (ignores weights, skips blocked)
    RouteResult fewestRoads(int src, int dst) const;

    // cost of using an edge; returns -1 when blocked
    static double edgeCost(int dist, RoadStatus s, bool emergency);

private:
    QString   names[MAX_NODES];
    int       xs[MAX_NODES];
    int       ys[MAX_NODES];
    EdgeNode* adj[MAX_NODES];
    int       n;

    const EdgeNode* edgeBetween(int a, int b) const;
    void fillResult(RouteResult& r, const int* parent, int src, int dst) const;
};

#endif // GRAPH_H
