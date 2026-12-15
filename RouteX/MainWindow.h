#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#include <QMainWindow>
#include "DataStructures.h"
#include "Graph.h"
#include "Models.h"
#include "MapWidget.h"

class QTabWidget; class QComboBox; class QLineEdit; class QSpinBox; class QCheckBox;
class QTableWidget; class QListWidget; class QTreeWidget; class QTreeWidgetItem;
class QPlainTextEdit; class QTextEdit; class QLabel; class QPushButton; class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    // ======================= DATA STRUCTURES (the "model") =======================
    Graph                        graph;        // weighted graph (adjacency lists)
    LocationTree                 tree;         // City > Zone > Area > Intersection
    DoublyLinkedList<Road>       roads;        // DOUBLY linked list
    SinglyLinkedList<Vehicle>    vehicles;     // SINGLY linked list
    CircularLinkedList<SignalPhase> phases;    // CIRCULAR linked list
    Stack<RouteResult>           history;      // route history / undo
    Queue<QueuedVehicle>         emergencyQ;   // waiting at signal (priority)
    Queue<QueuedVehicle>         normalQ;      // waiting at signal (FIFO)

    DoublyLinkedList<Road>::Node* roadCursor;  // browsing pointer for road list
    int ticksLeft;
    int tickCount;
    struct Query { int from; int to; bool emergency; bool bfs; bool valid; } lastQuery;

    // ============================== UI ==============================
    QTabWidget*     tabs;
    QPlainTextEdit* logView;
    QWidget     *statVehicles, *statRoads, *statWaiting;   // header summary cards
    QWidget*     signalLight;
    QWidget*     toast = nullptr;
    int          shownPage = 0;
    bool         demoRunning = false;

    // map tab
    MapWidget*   map;
    QComboBox   *fromCombo, *toCombo, *modeCombo;
    QTextEdit*   routeInfo;
    QListWidget* historyList;

    // vehicles tab
    QLineEdit   *vId, *vSearch;
    QComboBox   *vType, *vLoc, *vDest;
    QCheckBox*   vEmerg;
    QTableWidget* vTable;
    QLabel*      vCount;
    QString      vFilter;

    // roads tab
    QComboBox   *rFrom, *rTo, *rStatus;
    QSpinBox*    rDist;
    QLineEdit*   rSearch;
    QCheckBox*   rReverse;
    QTableWidget* rTable;
    QLabel*      rCursorLabel;
    QString      rFilter;

    // signal tab
    QLineEdit*   phName;
    QSpinBox*    phDur;
    QTableWidget* phTable;
    QLabel      *signalLabel, *countdownLabel, *queueInfo;
    QCheckBox*   preemptCheck;
    QPushButton* autoBtn;
    QComboBox*   qVehicleCombo;
    QListWidget *waitList, *passedList;
    QTimer*      timer;

    // tree tab
    QTreeWidget* treeWidget;
    QLineEdit*   treeSearch;
    QLabel*      treePath;

    // ============================== builders ==============================
    void buildCityData();
    void buildUi();
    QWidget* buildMapTab();
    QWidget* buildVehicleTab();
    QWidget* buildRoadTab();
    QWidget* buildSignalTab();
    QWidget* buildTreeTab();
    void loadSampleVehicles();
    void loadSamplePhases();

    // ============================== helpers ==============================
    void updateStats();
    void runDemo();
    void log(const QString& msg);
    void ok(const QString& msg);
    void err(const QString& title, const QString& msg);
    void fillLocationCombo(QComboBox* c);
    void setComboVertex(QComboBox* c, int v);
    static bool isEmergencyType(const QString& t);
    void refreshAll();
    void rebuildGraph();
    void onRoadsChanged(const QString& reason);

    // routing
    void computeRoute(int from, int to, bool emergency, bool bfs, bool silent);
    void showRoute(const RouteResult& r);
    void refreshHistory();
    void undoRoute();

    // vehicles (singly list)
    void refreshVehicleTable();
    void addVehicle();
    void updateVehicle();
    void deleteVehicle();
    void searchVehicle();
    void vehicleSelected();
    QString selectedVehicleId() const;
    void routeSelectedVehicle();
    void addVehicleToQueue(const QString& id);

    // roads (doubly list)
    void refreshRoadTable();
    void addRoad();
    void updateRoad();
    void deleteRoad();
    void searchRoad();
    void roadSelected();
    void cursorMove(int where);     // 0=head 1=prev 2=next 3=tail
    void showCursorInfo();

    // signals (circular list + queues)
    void refreshSignalUi();
    void refreshQueueUi();
    void addPhase();
    void updatePhase();
    void deletePhase();
    void phaseSelected();
    void tick();
    void refreshVehicleCombo();
    static bool isGreen(const SignalPhase& p);

    // tree
    void fillTreeWidget();
    void addTreeItems(TreeNode* n, QTreeWidgetItem* parentItem);
    void treeFind();
    void treeSelectionChanged();
    void treeUseSelected(bool asStart);
};

#endif // MAINWINDOW_H
