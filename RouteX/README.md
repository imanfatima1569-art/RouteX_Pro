# RouteX - Intelligent Traffic & Emergency Route Optimization System
C++ / Qt Widgets (Qt 5.15 or Qt 6). Covers DS Assignment 2 + the RouteX project proposal.

## Build & run
**Qt Creator (easiest):** File > Open File or Project > `CMakeLists.txt` (or `RouteX.pro`) > Configure > Run (Ctrl+R).

**Command line (CMake):**
    mkdir build && cd build
    cmake .. && cmake --build .
    ./RouteX

**Command line (qmake):**
    qmake RouteX.pro && make && ./RouteX

Needs only the Qt *Widgets* module. No database, no external libraries.

## Where each required data structure is used
| Structure | Class (DataStructures.h) | Used for | GUI page (sidebar) |
|---|---|---|---|
| Singly linked list | `SinglyLinkedList<T>` | Vehicle registry (add / update / delete / search / display) | Vehicles |
| Doubly linked list | `DoublyLinkedList<T>` | Road records; forward + backward traversal, prev/next cursor, O(1) node removal | Roads |
| Circular linked list | `CircularLinkedList<T>` | Traffic-signal phases; rotating pointer wraps last -> first | Traffic Signal |
| Stack | `Stack<T>` | Route history, "Undo Last Route"; also reverses Dijkstra/BFS paths | City Map |
| Queue | `Queue<T>` | Vehicles waiting at the signal (emergency queue + normal queue); BFS frontier | Traffic Signal / Graph |
| Graph | `Graph` (Graph.h/.cpp) | Weighted adjacency-list graph; Dijkstra + BFS | City Map |
| Tree | `LocationTree` | City > Zone > Area > Intersection; DFS search | City Hierarchy |

All nodes and pointer operations are written by hand - no `std::list`, `QList`, `QVector`, `std::queue` etc.
are used for any of the structures above. (Qt widgets only *display* the data.)

## UI
- Sidebar navigation, live summary cards, dark and light themes.
- Animated map: the route draws itself, a vehicle drives along it, congested roads flow.
- Page transitions, notifications, hover glow and a glowing traffic light.
- **Run live demo** (sidebar): emergency route, a road gets blocked, the app reroutes, the road reopens.
- Shortcuts: `Ctrl+1` to `Ctrl+5` change pages, `F11` toggles full screen.
- Styling is in `Theme.h`, animations in `Effects.h` and `MapWidget.cpp`.

## How the GUI talks to the data structures (viva notes)
* Every button handler calls one method on the structure (`pushBack`, `findIf`, `removeIf`, `removeNode`, `append`, `advance`, `enqueue`, `dequeue`, `push`, `pop` ...), then calls a `refresh...()` function that re-reads the list by walking its pointers and redraws the table.
* Roads are the single source of truth: whenever a road is added / edited / deleted / clicked on the map, `onRoadsChanged()` rebuilds the graph from the doubly linked list, refreshes all views and, if a route is on screen, automatically computes an **alternative route**.
* Emergency priority: (1) Dijkstra uses a smaller congestion penalty (x1.5 instead of x3) for emergency vehicles, (2) emergency vehicles join a separate priority queue that is always served first, (3) optional signal pre-emption jumps the circular pointer to the Green phase.
* Blocked roads are impassable; if every path is blocked the app reports "No route".

## Handled error cases
Empty lists, duplicate vehicle IDs / roads / phases, missing records, same start & destination, invalid ID characters, empty search results, deleting with confirmation, removing a vehicle that is waiting in a queue, deleting the active signal phase, deleting the cursor road.

## Quick demo script
1. City Map: pick *Sunrise Colony -> City Hospital*, mode *Emergency*, **Find Best Route**.
2. Click a road on the map to block it - the route is recalculated automatically. **Undo** returns to the previous route (stack).
3. Vehicles: add `CAR-777`, search, update, delete. Select `AMB-101` > **Calculate Route for Vehicle**.
4. Roads: Head / Next / Prev / Tail; tick *Display backwards*; add a duplicate road to see the error.
5. Traffic Signal: **Tick** repeatedly - ambulance leaves first; add / delete a phase; watch the ring wrap.
6. City Hierarchy: search "hospital", then use it as start/destination.

The `screenshots/` folder contains sample screenshots of each tab.
