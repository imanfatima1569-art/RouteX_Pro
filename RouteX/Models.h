#ifndef MODELS_H
#define MODELS_H
#include <QString>

const int MAX_NODES = 32;

enum RoadStatus { ROAD_OPEN = 0, ROAD_CONGESTED = 1, ROAD_BLOCKED = 2 };

inline QString statusName(RoadStatus s) {
    switch (s) {
    case ROAD_OPEN:      return "Open";
    case ROAD_CONGESTED: return "Congested";
    default:             return "Blocked";
    }
}
inline RoadStatus nextStatus(RoadStatus s) {
    return static_cast<RoadStatus>((static_cast<int>(s) + 1) % 3);
}

// Stored in the DOUBLY linked list
struct Road {
    int        a;
    int        b;
    int        dist;     // km
    RoadStatus status;
};

// Stored in the SINGLY linked list
struct Vehicle {
    QString id;
    QString type;
    int     location;     // graph vertex
    int     destination;  // graph vertex
    bool    emergency;
};

// Stored in the CIRCULAR linked list
struct SignalPhase {
    QString name;      // Green / Yellow / Red ...
    int     duration;  // seconds (ticks)
};

// Stored in the QUEUES
struct QueuedVehicle {
    QString id;
    bool    emergency;
};

// Result of a route search; also the element stored on the history STACK
struct RouteResult {
    bool    found = false;
    int     nodes[MAX_NODES];
    int     len = 0;
    int     distance = 0;     // total km
    double  cost = 0.0;       // weighted cost (traffic aware)
    bool    emergency = false;
    int     from = -1;
    int     to = -1;
    QString algo;
    RouteResult() { for (int i = 0; i < MAX_NODES; ++i) nodes[i] = -1; }
};

#endif // MODELS_H
