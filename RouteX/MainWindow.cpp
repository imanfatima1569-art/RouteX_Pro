#include "MainWindow.h"
#include "Theme.h"
#include "Effects.h"

#include <QShortcut>
#include <QScrollBar>
#include <QApplication>

#include <QFrame>
#include <QStyle>
#include <QScrollArea>
#include <QButtonGroup>
#include <QTabBar>

#include <QTabWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QListWidget>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QMessageBox>
#include <QStatusBar>
#include <QTimer>
#include <QTime>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

// ---------------------------------------------------------------------------
//  small UI helpers
// ---------------------------------------------------------------------------
static QTableWidget* makeTable(const QStringList& headers) {
    QTableWidget* t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->setShowGrid(false);
    t->verticalHeader()->setDefaultSectionSize(36);
    t->horizontalHeader()->setHighlightSections(false);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    return t;
}

static QTableWidgetItem* cell(const QString& text, Qt::Alignment a = Qt::AlignCenter) {
    QTableWidgetItem* it = new QTableWidgetItem(text);
    it->setTextAlignment(a);
    return it;
}

static QColor statusColor(RoadStatus s) {
    if (s == ROAD_OPEN)      return QColor(theme().panel);
    if (s == ROAD_CONGESTED) return QColor(theme().rowCongested);
    return QColor(theme().rowBlocked);
}

bool MainWindow::isEmergencyType(const QString& t) {
    return t == "Ambulance" || t == "Fire Truck" || t == "Police Car";
}
bool MainWindow::isGreen(const SignalPhase& p) {
    return p.name.compare("Green", Qt::CaseInsensitive) == 0;
}

// ---------------------------------------------------------------------------
//  construction
// ---------------------------------------------------------------------------
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), roadCursor(nullptr), ticksLeft(0), tickCount(0) {
    lastQuery = {-1, -1, false, false, false};
    setWindowTitle("RouteX - Intelligent Traffic & Emergency Route Optimization System");
    resize(1320, 860);

    buildCityData();
    buildUi();
    loadSampleVehicles();
    loadSamplePhases();
    refreshAll();
    log("RouteX started. Sample city, vehicles and signal phases loaded.");
    statusBar()->showMessage("Ready");
}

void MainWindow::buildCityData() {
    // ---- vertices (intersections) ----
    int cityHall   = graph.addVertex("City Hall",        480, 110);
    int central    = graph.addVertex("Central Station",  480, 300);
    int market     = graph.addVertex("Market Square",    680, 200);
    int mall       = graph.addVertex("Mall Road Jn",     680, 390);
    int hospital   = graph.addVertex("City Hospital",    250, 110);
    int clinic     = graph.addVertex("Clinic Road Jn",   250, 300);
    int university = graph.addVertex("University Gate",  100, 200);
    int factory    = graph.addVertex("Factory Gate",     880, 110);
    int fireSt     = graph.addVertex("Fire Station",     890, 300);
    int port       = graph.addVertex("Port Terminal",    880, 480);
    int greenPark  = graph.addVertex("Green Park",       300, 430);
    int sunrise    = graph.addVertex("Sunrise Colony",   520, 520);
    int lake       = graph.addVertex("Lakeview",         110, 545);

    // ---- hierarchy (tree) ----
    TreeNode* root = tree.setRoot("RouteX City");
    TreeNode* z, *a;
    z = tree.addChild(root, "Downtown", "Zone");
    a = tree.addChild(z, "Civic Area", "Area");
    tree.addChild(a, "City Hall", "Intersection", cityHall);
    tree.addChild(a, "Central Station", "Intersection", central);
    a = tree.addChild(z, "Commercial Area", "Area");
    tree.addChild(a, "Market Square", "Intersection", market);
    tree.addChild(a, "Mall Road Jn", "Intersection", mall);
    z = tree.addChild(root, "Medical District", "Zone");
    a = tree.addChild(z, "Hospital Area", "Area");
    tree.addChild(a, "City Hospital", "Intersection", hospital);
    tree.addChild(a, "Clinic Road Jn", "Intersection", clinic);
    a = tree.addChild(z, "Education Area", "Area");
    tree.addChild(a, "University Gate", "Intersection", university);
    z = tree.addChild(root, "Industrial Zone", "Zone");
    a = tree.addChild(z, "Works Area", "Area");
    tree.addChild(a, "Factory Gate", "Intersection", factory);
    tree.addChild(a, "Fire Station", "Intersection", fireSt);
    a = tree.addChild(z, "Harbour Area", "Area");
    tree.addChild(a, "Port Terminal", "Intersection", port);
    z = tree.addChild(root, "Residential Zone", "Zone");
    a = tree.addChild(z, "Green Park Area", "Area");
    tree.addChild(a, "Green Park", "Intersection", greenPark);
    tree.addChild(a, "Sunrise Colony", "Intersection", sunrise);
    a = tree.addChild(z, "Lakeside Area", "Area");
    tree.addChild(a, "Lakeview", "Intersection", lake);

    // ---- roads (doubly linked list) ----
    struct R { int a, b, d; } sample[] = {
        {cityHall, central, 4}, {cityHall, market, 5}, {cityHall, hospital, 6},
        {central, market, 5},   {central, mall, 4},    {central, clinic, 5},
        {central, greenPark, 7},{central, sunrise, 6}, {market, mall, 4},
        {market, factory, 6},   {mall, fireSt, 6},     {mall, sunrise, 7},
        {mall, port, 8},        {hospital, clinic, 4}, {hospital, university, 4},
        {clinic, university, 4},{clinic, greenPark, 5},{factory, fireSt, 4},
        {fireSt, port, 4},      {greenPark, sunrise, 4},{greenPark, lake, 4},
        {sunrise, lake, 8}
    };
    for (const R& r : sample) roads.pushBack(Road{r.a, r.b, r.d, ROAD_OPEN});
    rebuildGraph();
}

// lets a page scroll on small screens instead of forcing a taller window
static QWidget* scrollable(QWidget* page) {
    QScrollArea* area = new QScrollArea;
    area->setWidget(page);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    return area;
}

void MainWindow::buildUi() {
    QWidget* central = new QWidget;
    QHBoxLayout* shell = new QHBoxLayout(central);
    shell->setContentsMargins(0, 0, 0, 0);
    shell->setSpacing(0);

    logView = new QPlainTextEdit;
    logView->setReadOnly(true);
    logView->setMaximumBlockCount(500);
    logView->setFixedHeight(76);

    // the tab widget still switches pages; the sidebar replaces its tab bar
    tabs = new QTabWidget;
    tabs->setDocumentMode(true);
    tabs->addTab(scrollable(buildMapTab()), "City map");
    tabs->addTab(scrollable(buildVehicleTab()), "Vehicles");
    tabs->addTab(scrollable(buildRoadTab()), "Roads");
    tabs->addTab(scrollable(buildSignalTab()), "Traffic signal");
    tabs->addTab(scrollable(buildTreeTab()), "City hierarchy");
    tabs->tabBar()->hide();

    // ---- sidebar ----
    QFrame* side = new QFrame;
    side->setObjectName("sidebar");
    side->setStyleSheet("QFrame#sidebar{background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #14233f,stop:1 #070e1c);}");
    side->setFixedWidth(228);
    QVBoxLayout* nav = new QVBoxLayout(side);
    nav->setContentsMargins(12, 18, 12, 12);
    nav->setSpacing(6);
    QLabel* brand = new QLabel("RouteX");
    brand->setStyleSheet("color:white;font-size:27px;font-weight:800;padding:4px 8px 0 8px;");
    QLabel* brandSub = new QLabel("Traffic control centre");
    brandSub->setStyleSheet("color:#67e8f9;padding:0 8px 14px 8px;");
    nav->addWidget(brand);
    nav->addWidget(brandSub);

    const QStringList items = {"City map", "Vehicles", "Roads", "Traffic signal", "City hierarchy"};
    const QStringList kinds = {"Graph and stack", "Singly linked list", "Doubly linked list",
                               "Circular list and queues", "Tree"};
    const QStringList subtitles = {"Plan routes and block roads to see the path change",
                                   "Add, update, search and delete vehicle records",
                                   "Manage roads and walk the list in both directions",
                                   "Run the signal cycle and serve waiting vehicles",
                                   "Browse zones, areas and intersections"};
    QButtonGroup* group = new QButtonGroup(this);
    for (int i = 0; i < items.size(); ++i) {
        NavButton* btn = new NavButton(i, items[i], kinds[i]);
        group->addButton(btn, i);
        nav->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [this, i] { tabs->setCurrentIndex(i); });
    }
    group->button(0)->setChecked(true);
    nav->addStretch();
    QPushButton* demo  = new QPushButton("Run live demo");
    QPushButton* mode  = new QPushButton("Light theme");
    QLabel* keys = new QLabel("Ctrl+1 to 5: pages\nF11: full screen");
    keys->setStyleSheet("color:#7f91b8; padding:6px 4px;");
    demo->setStyleSheet("QPushButton{background:#0ea5a4;border:none;color:white;font-weight:600;padding:11px;}"
                        "QPushButton:hover{background:#14b8a6;}");
    mode->setStyleSheet("QPushButton{background:transparent;border:1px solid #33466e;color:#c9d4ea;}"
                        "QPushButton:hover{border-color:#67e8f9;}");
    demo->setCursor(Qt::PointingHandCursor);
    mode->setCursor(Qt::PointingHandCursor);
    nav->addWidget(demo);
    nav->addWidget(mode);
    nav->addWidget(keys);
    shell->addWidget(side);
    connect(demo, &QPushButton::clicked, this, [this] { runDemo(); });
    connect(mode, &QPushButton::clicked, this, [this, mode] {
        darkMode() = !darkMode();
        applyTheme(*qApp);
        mode->setText(darkMode() ? "Light theme" : "Dark theme");
        refreshAll();          // repaint rows with the new colours
        map->update();
    });
    for (int i = 0; i < 5; ++i) {
        QShortcut* sc = new QShortcut(QKeySequence(QString("Ctrl+%1").arg(i + 1)), this);
        connect(sc, &QShortcut::activated, this, [this, i] { tabs->setCurrentIndex(i); });
    }
    QShortcut* full = new QShortcut(QKeySequence(Qt::Key_F11), this);
    connect(full, &QShortcut::activated, this, [this] { isFullScreen() ? showMaximized() : showFullScreen(); });

    // ---- page area ----
    QVBoxLayout* main = new QVBoxLayout;
    main->setContentsMargins(18, 14, 18, 10);
    main->setSpacing(10);

    QHBoxLayout* head = new QHBoxLayout;
    QVBoxLayout* titles = new QVBoxLayout;
    titles->setSpacing(2);
    QLabel* title = new QLabel(tabs->tabText(0));
    title->setObjectName("pageTitle");
    QLabel* sub = new QLabel(subtitles[0]);
    sub->setObjectName("pageSub");
    titles->addWidget(title);
    titles->addWidget(sub);
    head->addLayout(titles, 1);
    statVehicles = new StatCard("Vehicles", "#38bdf8");
    statRoads    = new StatCard("Blocked roads", "#f87171");
    statWaiting  = new StatCard("Waiting at signal", "#fbbf24");
    head->addWidget(statVehicles);
    head->addWidget(statRoads);
    head->addWidget(statWaiting);
    main->addLayout(head);
    main->addWidget(tabs, 1);

    QLabel* lg = new QLabel("Activity log");
    lg->setObjectName("muted");
    main->addWidget(lg);
    main->addWidget(logView);
    shell->addLayout(main, 1);
    setCentralWidget(central);

    connect(tabs, &QTabWidget::currentChanged, this, [this, group, title, sub, subtitles](int i) {
        if (isVisible() && shownPage != i) {
            QWidget* old = tabs->widget(shownPage);
            old->resize(tabs->widget(i)->size());
            new PageFade(tabs->widget(i), old->grab());
        }
        shownPage = i;
        group->button(i)->setChecked(true);
        title->setText(tabs->tabText(i));
        sub->setText(subtitles[i]);
    });

    // button emphasis: one main action per card, destructive actions in red
    const QStringList primary = {"Find Best Route (Dijkstra)", "Add Vehicle", "Add Road", "Add",
                                 "Enqueue Vehicle", "Start Auto", "Find"};
    for (QPushButton* btn : central->findChildren<QPushButton*>()) {
        if (primary.contains(btn->text()))        btn->setProperty("role", "primary");
        else if (btn->text().startsWith("Delete")) btn->setProperty("role", "danger");
        btn->style()->unpolish(btn);    // re-read the stylesheet for the new role
        btn->style()->polish(btn);
        if (primary.contains(btn->text())) new HoverGlow(btn);
    }
    toast = new Toast(this);

    // fill all location combos now that everything exists
    fillLocationCombo(fromCombo);  fillLocationCombo(toCombo);
    fillLocationCombo(vLoc);       fillLocationCombo(vDest);
    fillLocationCombo(rFrom);      fillLocationCombo(rTo);
    toCombo->setCurrentIndex(1);
    vDest->setCurrentIndex(1);
    rTo->setCurrentIndex(1);
    map->setEndpoints(0, 1);
}

// ----------------------------- MAP TAB -----------------------------
QWidget* MainWindow::buildMapTab() {
    QWidget* w = new QWidget;
    QHBoxLayout* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(12);

    map = new MapWidget;
    map->setData(&graph, &roads);
    h->addWidget(map, 1);

    QWidget* side = new QWidget;
    side->setFixedWidth(340);
    QVBoxLayout* v = new QVBoxLayout(side);
    v->setContentsMargins(0, 0, 0, 0);

    QGroupBox* g = new QGroupBox("Route Planner");
    QFormLayout* f = new QFormLayout(g);
    fromCombo = new QComboBox;
    toCombo   = new QComboBox;
    modeCombo = new QComboBox;
    modeCombo->addItems({"Normal vehicle", "Emergency vehicle (priority)"});
    f->addRow("From:", fromCombo);
    f->addRow("To:", toCombo);
    f->addRow("Mode:", modeCombo);
    QPushButton* bFind = new QPushButton("Find Best Route (Dijkstra)");
    QPushButton* bBfs  = new QPushButton("Fewest Roads (BFS)");
    QPushButton* bUndo = new QPushButton("Undo route (Stack)");
    QPushButton* bClr  = new QPushButton("Clear route");
    bUndo->setToolTip("Pops the latest route from the stack");
    f->addRow(bFind);
    f->addRow(bBfs);
    QHBoxLayout* extra = new QHBoxLayout;
    extra->addWidget(bUndo);
    extra->addWidget(bClr);
    f->addRow(extra);
    v->addWidget(g);

    QGroupBox* g2 = new QGroupBox("Route Details");
    QVBoxLayout* l2 = new QVBoxLayout(g2);
    routeInfo = new QTextEdit;
    routeInfo->setReadOnly(true);
    routeInfo->setMinimumHeight(96);
    routeInfo->setMaximumHeight(170);
    routeInfo->setPlaceholderText("Choose From / To and press 'Find Best Route'.");
    l2->addWidget(routeInfo);
    v->addWidget(g2);

    QGroupBox* g3 = new QGroupBox("Route History (Stack - latest on top)");
    QVBoxLayout* l3 = new QVBoxLayout(g3);
    historyList = new QListWidget;
    historyList->setMinimumHeight(60);
    historyList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    l3->addWidget(historyList);
    v->addWidget(g3, 1);
    h->addWidget(side);

    connect(bFind, &QPushButton::clicked, this, [this] {
        computeRoute(fromCombo->currentData().toInt(), toCombo->currentData().toInt(),
                     modeCombo->currentIndex() == 1, false, false);
    });
    connect(bBfs, &QPushButton::clicked, this, [this] {
        computeRoute(fromCombo->currentData().toInt(), toCombo->currentData().toInt(),
                     modeCombo->currentIndex() == 1, true, false);
    });
    connect(bUndo, &QPushButton::clicked, this, [this] { undoRoute(); });
    connect(bClr, &QPushButton::clicked, this, [this] {
        map->clearRoute();
        routeInfo->clear();
        lastQuery.valid = false;
        ok("Route display cleared.");
    });
    auto syncEnds = [this] {
        map->setEndpoints(fromCombo->currentData().toInt(), toCombo->currentData().toInt());
    };
    connect(fromCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, syncEnds);
    connect(toCombo,   QOverload<int>::of(&QComboBox::currentIndexChanged), this, syncEnds);

    connect(map, &MapWidget::nodeClicked, this, [this](int vtx, bool left) {
        if (left) setComboVertex(fromCombo, vtx); else setComboVertex(toCombo, vtx);
        ok(QString("%1 set to '%2'.").arg(left ? "Start" : "Destination", graph.name(vtx)));
    });
    connect(map, &MapWidget::roadClicked, this, [this](int a, int b) {
        auto* n = roads.findIf([=](const Road& r) { return (r.a == a && r.b == b) || (r.a == b && r.b == a); });
        if (!n) return;
        n->data.status = nextStatus(n->data.status);
        onRoadsChanged(QString("Road %1 - %2 is now %3.")
                       .arg(graph.name(a), graph.name(b), statusName(n->data.status)));
    });
    return w;
}

// ----------------------------- VEHICLE TAB -----------------------------
QWidget* MainWindow::buildVehicleTab() {
    QWidget* w = new QWidget;
    QHBoxLayout* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(12);

    QWidget* side = new QWidget;
    side->setFixedWidth(340);
    QVBoxLayout* v = new QVBoxLayout(side);
    v->setContentsMargins(0, 0, 0, 0);

    QGroupBox* g = new QGroupBox("Vehicle Record");
    QFormLayout* f = new QFormLayout(g);
    vId = new QLineEdit;
    vId->setPlaceholderText("e.g. AMB-101");
    vId->setValidator(new QRegularExpressionValidator(QRegularExpression("[A-Za-z0-9-]{0,12}"), vId));
    vType = new QComboBox;
    vType->addItems({"Car", "Bus", "Truck", "Motorbike", "Ambulance", "Fire Truck", "Police Car"});
    vLoc  = new QComboBox;
    vDest = new QComboBox;
    vEmerg = new QCheckBox("Emergency vehicle (set by type)");
    vEmerg->setEnabled(false);
    f->addRow("Vehicle ID:", vId);
    f->addRow("Type:", vType);
    f->addRow("Current location:", vLoc);
    f->addRow("Destination:", vDest);
    f->addRow(vEmerg);
    QPushButton* bAdd = new QPushButton("Add Vehicle");
    QPushButton* bUpd = new QPushButton("Update Vehicle");
    QPushButton* bDel = new QPushButton("Delete Vehicle");
    QPushButton* bClr = new QPushButton("Clear Form");
    f->addRow(bAdd); f->addRow(bUpd); f->addRow(bDel); f->addRow(bClr);
    v->addWidget(g);

    QGroupBox* g2 = new QGroupBox("Actions on selected vehicle");
    QVBoxLayout* l2 = new QVBoxLayout(g2);
    QPushButton* bRoute = new QPushButton("Calculate Route for Vehicle");
    QPushButton* bQueue = new QPushButton("Send to Signal Queue");
    l2->addWidget(bRoute);
    l2->addWidget(bQueue);
    v->addWidget(g2);
    v->addStretch();
    h->addWidget(side);

    QVBoxLayout* right = new QVBoxLayout;
    QHBoxLayout* sr = new QHBoxLayout;
    vSearch = new QLineEdit;
    vSearch->setPlaceholderText("Search by ID, type or location...");
    QPushButton* bSearch = new QPushButton("Search");
    QPushButton* bAll    = new QPushButton("Show All");
    sr->addWidget(vSearch, 1); sr->addWidget(bSearch); sr->addWidget(bAll);
    right->addLayout(sr);
    vTable = makeTable({"Vehicle ID", "Type", "Current Location", "Destination", "Emergency"});
    right->addWidget(vTable, 1);
    vCount = new QLabel;
    right->addWidget(vCount);
    h->addLayout(right, 1);

    connect(vType, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this] { vEmerg->setChecked(isEmergencyType(vType->currentText())); });
    vEmerg->setChecked(false);
    connect(bAdd, &QPushButton::clicked, this, [this] { addVehicle(); });
    connect(bUpd, &QPushButton::clicked, this, [this] { updateVehicle(); });
    connect(bDel, &QPushButton::clicked, this, [this] { deleteVehicle(); });
    connect(bClr, &QPushButton::clicked, this, [this] { vId->clear(); vTable->clearSelection(); vId->setFocus(); });
    connect(bSearch, &QPushButton::clicked, this, [this] { searchVehicle(); });
    connect(vSearch, &QLineEdit::returnPressed, this, [this] { searchVehicle(); });
    connect(bAll, &QPushButton::clicked, this, [this] { vSearch->clear(); vFilter.clear(); refreshVehicleTable(); ok("Showing all vehicles."); });
    connect(vTable, &QTableWidget::itemSelectionChanged, this, [this] { vehicleSelected(); });
    connect(bRoute, &QPushButton::clicked, this, [this] { routeSelectedVehicle(); });
    connect(bQueue, &QPushButton::clicked, this, [this] {
        QString id = selectedVehicleId();
        if (id.isEmpty()) id = vId->text().trimmed().toUpper();
        if (id.isEmpty()) { err("No vehicle selected", "Select a vehicle in the table (or type its ID) first."); return; }
        addVehicleToQueue(id);
    });
    return w;
}

// ----------------------------- ROAD TAB -----------------------------
QWidget* MainWindow::buildRoadTab() {
    QWidget* w = new QWidget;
    QHBoxLayout* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(12);

    QWidget* side = new QWidget;
    side->setFixedWidth(340);
    QVBoxLayout* v = new QVBoxLayout(side);
    v->setContentsMargins(0, 0, 0, 0);

    QGroupBox* g = new QGroupBox("Road Record");
    QFormLayout* f = new QFormLayout(g);
    rFrom = new QComboBox;
    rTo   = new QComboBox;
    rDist = new QSpinBox;
    rDist->setRange(1, 999);
    rDist->setSuffix(" km");
    rDist->setValue(5);
    rStatus = new QComboBox;
    rStatus->addItems({"Open", "Congested", "Blocked"});
    f->addRow("From:", rFrom);
    f->addRow("To:", rTo);
    f->addRow("Distance:", rDist);
    f->addRow("Status:", rStatus);
    QPushButton* bAdd = new QPushButton("Add Road");
    QPushButton* bUpd = new QPushButton("Update Road");
    QPushButton* bDel = new QPushButton("Delete Road");
    f->addRow(bAdd); f->addRow(bUpd); f->addRow(bDel);
    v->addWidget(g);

    QGroupBox* g2 = new QGroupBox("Cursor navigation (prev / next pointers)");
    QVBoxLayout* l2 = new QVBoxLayout(g2);
    QHBoxLayout* nav = new QHBoxLayout;
    QPushButton* bHead = new QPushButton("|<  Head");
    QPushButton* bPrev = new QPushButton("<  Prev");
    QPushButton* bNext = new QPushButton("Next  >");
    QPushButton* bTail = new QPushButton("Tail  >|");
    for (QPushButton* nb : {bHead, bPrev, bNext, bTail}) {
        nb->setStyleSheet("padding:6px 2px;");
        nav->addWidget(nb);
    }
    l2->addLayout(nav);
    rCursorLabel = new QLabel("Cursor: (none)");
    rCursorLabel->setWordWrap(true);
    l2->addWidget(rCursorLabel);
    v->addWidget(g2);
    v->addStretch();
    h->addWidget(side);

    QVBoxLayout* right = new QVBoxLayout;
    QHBoxLayout* sr = new QHBoxLayout;
    rSearch = new QLineEdit;
    rSearch->setPlaceholderText("Search by location name or status...");
    QPushButton* bSearch = new QPushButton("Search");
    QPushButton* bAll    = new QPushButton("Show All");
    rReverse = new QCheckBox("Display backwards (tail -> head)");
    sr->addWidget(rSearch, 1); sr->addWidget(bSearch); sr->addWidget(bAll); sr->addWidget(rReverse);
    right->addLayout(sr);
    rTable = makeTable({"#", "From", "To", "Distance (km)", "Status"});
    right->addWidget(rTable, 1);
    QLabel* hint = new QLabel("Tip: You can also click a road on the City Map to cycle Open -> Congested -> Blocked.");
    hint->setObjectName("muted");
    right->addWidget(hint);
    h->addLayout(right, 1);

    connect(bAdd, &QPushButton::clicked, this, [this] { addRoad(); });
    connect(bUpd, &QPushButton::clicked, this, [this] { updateRoad(); });
    connect(bDel, &QPushButton::clicked, this, [this] { deleteRoad(); });
    connect(bSearch, &QPushButton::clicked, this, [this] { searchRoad(); });
    connect(rSearch, &QLineEdit::returnPressed, this, [this] { searchRoad(); });
    connect(bAll, &QPushButton::clicked, this, [this] { rSearch->clear(); rFilter.clear(); refreshRoadTable(); ok("Showing all roads."); });
    connect(rReverse, &QCheckBox::toggled, this, [this] { refreshRoadTable(); });
    connect(rTable, &QTableWidget::itemSelectionChanged, this, [this] { roadSelected(); });
    connect(bHead, &QPushButton::clicked, this, [this] { cursorMove(0); });
    connect(bPrev, &QPushButton::clicked, this, [this] { cursorMove(1); });
    connect(bNext, &QPushButton::clicked, this, [this] { cursorMove(2); });
    connect(bTail, &QPushButton::clicked, this, [this] { cursorMove(3); });
    return w;
}

// ----------------------------- SIGNAL TAB -----------------------------
QWidget* MainWindow::buildSignalTab() {
    QWidget* w = new QWidget;
    QHBoxLayout* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(12);

    // ---- left: phases ----
    QWidget* left = new QWidget;
    left->setFixedWidth(430);
    QVBoxLayout* lv = new QVBoxLayout(left);
    lv->setContentsMargins(0, 0, 0, 0);

    QGroupBox* g = new QGroupBox("Signal Phases (circular ring)");
    QVBoxLayout* gl = new QVBoxLayout(g);
    QFormLayout* f = new QFormLayout;
    phName = new QLineEdit;
    phName->setPlaceholderText("Green / Yellow / Red / ...");
    phDur = new QSpinBox;
    phDur->setRange(1, 60);
    phDur->setValue(3);
    phDur->setSuffix(" s");
    f->addRow("Phase name:", phName);
    f->addRow("Duration:", phDur);
    gl->addLayout(f);
    QHBoxLayout* pb = new QHBoxLayout;
    QPushButton* bAdd = new QPushButton("Add");
    QPushButton* bUpd = new QPushButton("Update");
    QPushButton* bDel = new QPushButton("Delete");
    pb->addWidget(bAdd); pb->addWidget(bUpd); pb->addWidget(bDel);
    gl->addLayout(pb);
    phTable = makeTable({"Order", "Phase", "Duration", "Pointer"});
    phTable->setMinimumHeight(150);
    phTable->setMaximumHeight(180);
    phTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    gl->addWidget(phTable);
    QLabel* note = new QLabel("The last phase links back to the first one, so the signal cycles forever.");
    note->setWordWrap(true);
    note->setObjectName("muted");
    gl->addWidget(note);

    QGroupBox* g2 = new QGroupBox("Signal simulation");
    QVBoxLayout* sl = new QVBoxLayout(g2);
    signalLabel = new QLabel("-");
    signalLabel->setAlignment(Qt::AlignCenter);
    signalLabel->setMinimumHeight(64);
    countdownLabel = new QLabel("-");
    countdownLabel->setAlignment(Qt::AlignCenter);
    QHBoxLayout* lamp = new QHBoxLayout;
    signalLight = new TrafficLight;
    QVBoxLayout* state = new QVBoxLayout;
    state->addStretch();
    state->addWidget(signalLabel);
    state->addWidget(countdownLabel);
    state->addStretch();
    lamp->addWidget(signalLight);
    lamp->addLayout(state, 1);
    sl->addLayout(lamp);
    QHBoxLayout* tb = new QHBoxLayout;
    QPushButton* bTick = new QPushButton("Tick (+1 s)");
    autoBtn = new QPushButton("Start Auto");
    tb->addWidget(bTick); tb->addWidget(autoBtn);
    sl->addLayout(tb);
    preemptCheck = new QCheckBox("Emergency pre-emption (force green)");
    preemptCheck->setChecked(true);
    sl->addWidget(preemptCheck);
    lv->addWidget(g2);     // live signal first, so it stays visible on small screens
    lv->addWidget(g);
    lv->addStretch();
    h->addWidget(left);

    // ---- right: queues ----
    QVBoxLayout* right = new QVBoxLayout;
    QGroupBox* g3 = new QGroupBox("Vehicles waiting at the signal (Queues)");
    QVBoxLayout* ql = new QVBoxLayout(g3);
    QHBoxLayout* addRow = new QHBoxLayout;
    qVehicleCombo = new QComboBox;
    QPushButton* bEnq = new QPushButton("Enqueue Vehicle");
    QPushButton* bDeq = new QPushButton("Remove Selected From Queue");
    addRow->addWidget(qVehicleCombo, 1); addRow->addWidget(bEnq); addRow->addWidget(bDeq);
    ql->addLayout(addRow);
    queueInfo = new QLabel;
    ql->addWidget(queueInfo);
    QHBoxLayout* lists = new QHBoxLayout;
    QVBoxLayout* c1 = new QVBoxLayout;
    c1->addWidget(new QLabel("<b>Waiting</b> (served top to bottom; emergency first)"));
    waitList = new QListWidget;
    c1->addWidget(waitList);
    QVBoxLayout* c2 = new QVBoxLayout;
    c2->addWidget(new QLabel("<b>Passed through the junction</b>"));
    passedList = new QListWidget;
    c2->addWidget(passedList);
    lists->addLayout(c1, 1); lists->addLayout(c2, 1);
    ql->addLayout(lists, 1);
    right->addWidget(g3, 1);
    h->addLayout(right, 1);

    timer = new QTimer(this);
    timer->setInterval(1000);

    connect(bAdd, &QPushButton::clicked, this, [this] { addPhase(); });
    connect(bUpd, &QPushButton::clicked, this, [this] { updatePhase(); });
    connect(bDel, &QPushButton::clicked, this, [this] { deletePhase(); });
    connect(phTable, &QTableWidget::itemSelectionChanged, this, [this] { phaseSelected(); });
    connect(bTick, &QPushButton::clicked, this, [this] { tick(); });
    connect(timer, &QTimer::timeout, this, [this] { tick(); });
    connect(autoBtn, &QPushButton::clicked, this, [this] {
        if (timer->isActive()) { timer->stop(); autoBtn->setText("Start Auto"); ok("Automatic simulation stopped."); }
        else { timer->start(); autoBtn->setText("Stop Auto"); ok("Automatic simulation started."); }
    });
    connect(bEnq, &QPushButton::clicked, this, [this] {
        if (qVehicleCombo->count() == 0) { err("No vehicles", "The vehicle registry is empty. Add a vehicle first."); return; }
        addVehicleToQueue(qVehicleCombo->currentText());
    });
    connect(bDeq, &QPushButton::clicked, this, [this] {
        int row = waitList->currentRow();
        if (row < 0) { err("Nothing selected", "Select a waiting vehicle in the list first."); return; }
        QString id = waitList->currentItem()->data(Qt::UserRole).toString();
        bool r = emergencyQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; });
        if (!r) r = normalQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; });
        if (r) { refreshQueueUi(); ok(QString("Vehicle %1 removed from the waiting queue.").arg(id)); }
    });
    return w;
}

// ----------------------------- TREE TAB -----------------------------
QWidget* MainWindow::buildTreeTab() {
    QWidget* w = new QWidget;
    QVBoxLayout* v = new QVBoxLayout(w);
    v->setContentsMargins(0, 0, 0, 0);
    QHBoxLayout* sr = new QHBoxLayout;
    treeSearch = new QLineEdit;
    treeSearch->setPlaceholderText("Find a zone, area or intersection (depth-first search)...");
    QPushButton* bFind = new QPushButton("Find");
    QPushButton* bExp  = new QPushButton("Expand All");
    QPushButton* bCol  = new QPushButton("Collapse All");
    sr->addWidget(treeSearch, 1); sr->addWidget(bFind); sr->addWidget(bExp); sr->addWidget(bCol);
    v->addLayout(sr);

    treeWidget = new QTreeWidget;
    treeWidget->setColumnCount(2);
    treeWidget->setHeaderLabels({"Location", "Level"});
    treeWidget->setAlternatingRowColors(true);
    treeWidget->setColumnWidth(0, 360);
    v->addWidget(treeWidget, 1);

    treePath = new QLabel("Path: -");
    treePath->setObjectName("chip");
    v->addWidget(treePath);

    QHBoxLayout* b = new QHBoxLayout;
    QPushButton* bStart = new QPushButton("Use selected as Route START");
    QPushButton* bDest  = new QPushButton("Use selected as Route DESTINATION");
    b->addWidget(bStart); b->addWidget(bDest); b->addStretch();
    v->addLayout(b);

    connect(bFind, &QPushButton::clicked, this, [this] { treeFind(); });
    connect(treeSearch, &QLineEdit::returnPressed, this, [this] { treeFind(); });
    connect(bExp, &QPushButton::clicked, this, [this] { treeWidget->expandAll(); });
    connect(bCol, &QPushButton::clicked, this, [this] { treeWidget->collapseAll(); });
    connect(treeWidget, &QTreeWidget::itemSelectionChanged, this, [this] { treeSelectionChanged(); });
    connect(bStart, &QPushButton::clicked, this, [this] { treeUseSelected(true); });
    connect(bDest,  &QPushButton::clicked, this, [this] { treeUseSelected(false); });

    fillTreeWidget();
    return w;
}

// ---------------------------------------------------------------------------
//  helpers
// ---------------------------------------------------------------------------
void MainWindow::updateStats() {
    int blocked = 0;
    for (auto* n = roads.headNode(); n; n = n->next)
        if (n->data.status == ROAD_BLOCKED) ++blocked;
    static_cast<StatCard*>(statVehicles)->setValue(vehicles.size());
    static_cast<StatCard*>(statRoads)->setValue(blocked);
    static_cast<StatCard*>(statWaiting)->setValue(emergencyQ.size() + normalQ.size());
}
void MainWindow::log(const QString& msg) {
    updateStats();
    logView->appendPlainText(QTime::currentTime().toString("HH:mm:ss") + "   " + msg);
    logView->verticalScrollBar()->setValue(logView->verticalScrollBar()->maximum());
}
void MainWindow::ok(const QString& msg) {
    statusBar()->showMessage(msg, 6000);
    log(msg);
    if (isVisible() && toast) static_cast<Toast*>(toast)->popup(msg);
}
void MainWindow::err(const QString& title, const QString& msg) {
    log("ERROR - " + msg);
    statusBar()->showMessage(msg, 6000);
    QMessageBox::warning(this, title, msg);
}
void MainWindow::fillLocationCombo(QComboBox* c) {
    c->clear();
    for (int v = 0; v < graph.vertexCount(); ++v) c->addItem(graph.name(v), v);
}
void MainWindow::setComboVertex(QComboBox* c, int v) {
    int i = c->findData(v);
    if (i >= 0) c->setCurrentIndex(i);
}
void MainWindow::refreshAll() {
    refreshVehicleTable();
    refreshVehicleCombo();
    refreshRoadTable();
    refreshSignalUi();
    refreshQueueUi();
    refreshHistory();
}
void MainWindow::rebuildGraph() {
    graph.clearEdges();
    for (auto* n = roads.headNode(); n; n = n->next)
        graph.addRoad(n->data.a, n->data.b, n->data.dist, n->data.status);
}

// A road changed (added / removed / status / distance): rebuild the graph,
// refresh every view and automatically search an alternative route.
void MainWindow::onRoadsChanged(const QString& reason) {
    rebuildGraph();
    refreshRoadTable();
    map->update();
    ok(reason);
    if (lastQuery.valid)
        computeRoute(lastQuery.from, lastQuery.to, lastQuery.emergency, lastQuery.bfs, true);
}

// ---------------------------------------------------------------------------
//  routing
// ---------------------------------------------------------------------------
void MainWindow::computeRoute(int from, int to, bool emergency, bool bfs, bool reroute) {
    if (from < 0 || to < 0) return;
    if (from == to) {
        if (!reroute) err("Invalid route", "Start and destination must be different locations.");
        return;
    }
    RouteResult r = bfs ? graph.fewestRoads(from, to) : graph.shortestPath(from, to, emergency);
    if (bfs) r.emergency = emergency;      // only affects the colour of the highlighted route
    lastQuery = {from, to, emergency, bfs, true};

    if (!r.found) {
        map->clearRoute();
        routeInfo->setHtml(QString("<b style='color:#c00'>No route available.</b><br>Every path from "
                                   "<b>%1</b> to <b>%2</b> is blocked.")
                           .arg(graph.name(from), graph.name(to)));
        QString m = QString("No route from %1 to %2: all paths are blocked.").arg(graph.name(from), graph.name(to));
        if (reroute) log(m); else err("No route found", m);
        return;
    }

    if (reroute) {
        RouteResult prev;
        bool same = history.peek(prev) && prev.found && prev.len == r.len && prev.from == r.from
                    && prev.to == r.to && prev.cost == r.cost;
        for (int i = 0; same && i < r.len; ++i) if (prev.nodes[i] != r.nodes[i]) same = false;
        if (same) {
            showRoute(r);
            log("Traffic changed - the current route is still the best choice.");
            return;
        }
        log("Traffic changed - an alternative route was calculated automatically.");
    }
    history.push(r);
    showRoute(r);
    refreshHistory();
    ok(QString("Route found: %1 -> %2 (%3 km, cost %4)")
       .arg(graph.name(from), graph.name(to)).arg(r.distance).arg(r.cost, 0, 'f', 1));
}

void MainWindow::showRoute(const RouteResult& r) {
    map->setRoute(r);
    setComboVertex(fromCombo, r.from);
    setComboVertex(toCombo, r.to);
    modeCombo->setCurrentIndex(r.emergency ? 1 : 0);

    QString path;
    int congested = 0;
    for (int i = 0; i < r.len; ++i) {
        if (i) path += " &rarr; ";
        path += graph.name(r.nodes[i]);
        if (i + 1 < r.len) {
            int a = r.nodes[i], b = r.nodes[i + 1];
            auto* n = roads.findIf([=](const Road& x) { return (x.a == a && x.b == b) || (x.a == b && x.b == a); });
            if (n && n->data.status == ROAD_CONGESTED) ++congested;
        }
    }
    routeInfo->setHtml(QString("<b>%1</b><br>%2<br><br>Roads: <b>%3</b> &nbsp; Distance: <b>%4 km</b><br>"
                               "Traffic-weighted cost: <b>%5</b><br>Congested roads used: <b>%6</b>")
                       .arg(r.algo, path).arg(r.len - 1).arg(r.distance)
                       .arg(r.cost, 0, 'f', 1).arg(congested));
}

void MainWindow::refreshHistory() {
    historyList->clear();
    int i = history.size();
    for (auto* n = history.topPtr(); n; n = n->next, --i) {
        const RouteResult& r = n->data;
        QString t = QString("%2 to %3\n#%1, %4 km%5").arg(i).arg(graph.name(r.from), graph.name(r.to))
                        .arg(r.distance).arg(r.emergency ? ", emergency" : "");
        QListWidgetItem* it = new QListWidgetItem(t);
        if (i == history.size()) { QFont f = it->font(); f.setBold(true); it->setFont(f); }
        historyList->addItem(it);
    }
}

void MainWindow::undoRoute() {
    RouteResult top;
    if (!history.pop(top)) { ok("Nothing to undo - the route history is empty."); return; }
    RouteResult prev;
    if (history.peek(prev)) {
        showRoute(prev);
        lastQuery = {prev.from, prev.to, prev.emergency, prev.algo.startsWith("BFS"), true};
        ok("Undo: returned to the previous route.");
    } else {
        map->clearRoute();
        routeInfo->clear();
        lastQuery.valid = false;
        ok("Undo: history is now empty.");
    }
    refreshHistory();
}

// ---------------------------------------------------------------------------
//  VEHICLES  (singly linked list)
// ---------------------------------------------------------------------------
void MainWindow::refreshVehicleTable() {
    vTable->blockSignals(true);
    vTable->setRowCount(0);
    for (auto* n = vehicles.headNode(); n; n = n->next) {
        const Vehicle& v = n->data;
        QString loc = graph.name(v.location), dst = graph.name(v.destination);
        if (!vFilter.isEmpty() && !v.id.contains(vFilter, Qt::CaseInsensitive)
            && !v.type.contains(vFilter, Qt::CaseInsensitive)
            && !loc.contains(vFilter, Qt::CaseInsensitive)
            && !dst.contains(vFilter, Qt::CaseInsensitive))
            continue;
        int r = vTable->rowCount();
        vTable->insertRow(r);
        vTable->setItem(r, 0, cell(v.id));
        vTable->setItem(r, 1, cell(v.type));
        vTable->setItem(r, 2, cell(loc));
        vTable->setItem(r, 3, cell(dst));
        vTable->setItem(r, 4, cell(v.emergency ? "YES" : "No"));
        if (v.emergency)
            for (int c = 0; c < 5; ++c) vTable->item(r, c)->setBackground(QColor(theme().rowEmergency));
    }
    vTable->blockSignals(false);
    vCount->setText(QString("Showing %1 of %2 vehicle(s)%3").arg(vTable->rowCount()).arg(vehicles.size())
                    .arg(vehicles.isEmpty() ? " - the list is empty" : ""));
}

QString MainWindow::selectedVehicleId() const {
    auto sel = vTable->selectedItems();
    if (sel.isEmpty()) return QString();
    return vTable->item(sel.first()->row(), 0)->text();
}

void MainWindow::vehicleSelected() {
    QString id = selectedVehicleId();
    if (id.isEmpty()) return;
    auto* n = vehicles.findIf([&](const Vehicle& v) { return v.id == id; });
    if (!n) return;
    vId->setText(n->data.id);
    vType->setCurrentText(n->data.type);
    setComboVertex(vLoc, n->data.location);
    setComboVertex(vDest, n->data.destination);
}

void MainWindow::addVehicle() {
    QString id = vId->text().trimmed().toUpper();
    if (id.isEmpty()) { err("Missing ID", "Please enter a Vehicle ID (letters, digits, '-')."); return; }
    if (vehicles.findIf([&](const Vehicle& v) { return v.id == id; })) {
        err("Duplicate vehicle", QString("A vehicle with ID '%1' already exists.").arg(id)); return;
    }
    int loc = vLoc->currentData().toInt(), dst = vDest->currentData().toInt();
    if (loc == dst) { err("Invalid locations", "Current location and destination must be different."); return; }
    QString type = vType->currentText();
    vehicles.pushBack(Vehicle{id, type, loc, dst, isEmergencyType(type)});
    vFilter.clear(); vSearch->clear();
    refreshVehicleTable();
    refreshVehicleCombo();
    vId->clear();
    ok(QString("Vehicle %1 (%2) added to the registry.").arg(id, type));
}

void MainWindow::updateVehicle() {
    QString id = vId->text().trimmed().toUpper();
    if (id.isEmpty()) { err("Missing ID", "Select a vehicle or type the ID of the vehicle to update."); return; }
    auto* n = vehicles.findIf([&](const Vehicle& v) { return v.id == id; });
    if (!n) { err("Vehicle not found", QString("No vehicle with ID '%1' exists.").arg(id)); return; }
    int loc = vLoc->currentData().toInt(), dst = vDest->currentData().toInt();
    if (loc == dst) { err("Invalid locations", "Current location and destination must be different."); return; }
    bool wasEmergency = n->data.emergency;
    n->data.type = vType->currentText();
    n->data.location = loc;
    n->data.destination = dst;
    n->data.emergency = isEmergencyType(n->data.type);
    if (wasEmergency != n->data.emergency) {   // queue priority is no longer valid
        bool r = emergencyQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; });
        r = normalQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; }) || r;
        if (r) log(QString("Vehicle %1 changed priority class and was removed from the signal queue.").arg(id));
        refreshQueueUi();
    }
    refreshVehicleTable();
    ok(QString("Vehicle %1 updated.").arg(id));
}

void MainWindow::deleteVehicle() {
    if (vehicles.isEmpty()) { err("Empty list", "There are no vehicles to delete."); return; }
    QString id = selectedVehicleId();
    if (id.isEmpty()) id = vId->text().trimmed().toUpper();
    if (id.isEmpty()) { err("Nothing selected", "Select a vehicle in the table or type its ID."); return; }
    if (!vehicles.findIf([&](const Vehicle& v) { return v.id == id; })) {
        err("Vehicle not found", QString("No vehicle with ID '%1' exists.").arg(id)); return;
    }
    if (QMessageBox::question(this, "Confirm delete", QString("Delete vehicle %1?").arg(id)) != QMessageBox::Yes) return;
    vehicles.removeIf([&](const Vehicle& v) { return v.id == id; });
    emergencyQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; });
    normalQ.removeIf([&](const QueuedVehicle& q) { return q.id == id; });
    refreshVehicleTable();
    refreshVehicleCombo();
    refreshQueueUi();
    vId->clear();
    ok(QString("Vehicle %1 deleted.").arg(id));
}

void MainWindow::searchVehicle() {
    vFilter = vSearch->text().trimmed();
    refreshVehicleTable();
    if (vFilter.isEmpty()) { ok("Showing all vehicles."); return; }
    if (vTable->rowCount() == 0) err("No match", QString("No vehicle matches '%1'.").arg(vFilter));
    else ok(QString("%1 vehicle(s) match '%2'.").arg(vTable->rowCount()).arg(vFilter));
}

void MainWindow::routeSelectedVehicle() {
    QString id = selectedVehicleId();
    if (id.isEmpty()) id = vId->text().trimmed().toUpper();
    if (id.isEmpty()) { err("Nothing selected", "Select a vehicle in the table first."); return; }
    auto* n = vehicles.findIf([&](const Vehicle& v) { return v.id == id; });
    if (!n) { err("Vehicle not found", QString("No vehicle with ID '%1' exists.").arg(id)); return; }
    tabs->setCurrentIndex(0);
    log(QString("Calculating route for %1 (%2)%3").arg(id, n->data.type, n->data.emergency ? " with emergency priority" : ""));
    computeRoute(n->data.location, n->data.destination, n->data.emergency, false, false);
}

void MainWindow::addVehicleToQueue(const QString& id) {
    auto* n = vehicles.findIf([&](const Vehicle& v) { return v.id == id; });
    if (!n) { err("Vehicle not found", QString("No vehicle with ID '%1' exists.").arg(id)); return; }
    auto same = [&](const QueuedVehicle& q) { return q.id == id; };
    if (emergencyQ.contains(same) || normalQ.contains(same)) {
        err("Already waiting", QString("Vehicle %1 is already in the signal queue.").arg(id)); return;
    }
    QueuedVehicle q{id, n->data.emergency};
    if (q.emergency) emergencyQ.enqueue(q); else normalQ.enqueue(q);
    refreshQueueUi();
    ok(QString("Vehicle %1 joined the %2 queue.").arg(id, q.emergency ? "EMERGENCY" : "normal"));
}

void MainWindow::refreshVehicleCombo() {
    QString keep = qVehicleCombo->currentText();
    qVehicleCombo->clear();
    for (auto* n = vehicles.headNode(); n; n = n->next) qVehicleCombo->addItem(n->data.id);
    int i = qVehicleCombo->findText(keep);
    if (i >= 0) qVehicleCombo->setCurrentIndex(i);
}

// ---------------------------------------------------------------------------
//  ROADS  (doubly linked list)
// ---------------------------------------------------------------------------
void MainWindow::refreshRoadTable() {
    rTable->blockSignals(true);
    rTable->setRowCount(0);
    bool rev = rReverse->isChecked();
    int idx = rev ? roads.size() : 1;
    auto* n = rev ? roads.tailNode() : roads.headNode();     // walk with next OR prev pointers
    int cursorRow = -1;
    while (n) {
        const Road& r = n->data;
        QString A = graph.name(r.a), B = graph.name(r.b), S = statusName(r.status);
        if (rFilter.isEmpty() || A.contains(rFilter, Qt::CaseInsensitive)
            || B.contains(rFilter, Qt::CaseInsensitive) || S.contains(rFilter, Qt::CaseInsensitive)) {
            int row = rTable->rowCount();
            rTable->insertRow(row);
            rTable->setItem(row, 0, cell(QString::number(idx)));
            rTable->setItem(row, 1, cell(A));
            rTable->setItem(row, 2, cell(B));
            rTable->setItem(row, 3, cell(QString::number(r.dist)));
            rTable->setItem(row, 4, cell(S));
            rTable->item(row, 0)->setData(Qt::UserRole, r.a);
            rTable->item(row, 0)->setData(Qt::UserRole + 1, r.b);
            bool isCursor = (n == roadCursor);
            for (int c = 0; c < 5; ++c) {
                rTable->item(row, c)->setBackground(isCursor ? QColor(theme().rowActive) : statusColor(r.status));
                if (isCursor) { QFont f = rTable->item(row, c)->font(); f.setBold(true); rTable->item(row, c)->setFont(f); }
            }
            if (isCursor) cursorRow = row;
        }
        idx += rev ? -1 : 1;
        n = rev ? n->prev : n->next;
    }
    rTable->blockSignals(false);
    if (cursorRow >= 0) rTable->scrollToItem(rTable->item(cursorRow, 0));
    showCursorInfo();
}

void MainWindow::showCursorInfo() {
    if (!roadCursor) { rCursorLabel->setText("Cursor: (none) - press Head / Tail to start."); return; }
    auto desc = [&](DoublyLinkedList<Road>::Node* n) {
        return n ? QString("%1 - %2").arg(graph.name(n->data.a), graph.name(n->data.b)) : QString("NULL");
    };
    rCursorLabel->setText(QString("Cursor: %1 (%2 km, %3)\nprev -> %4\nnext -> %5")
                          .arg(desc(roadCursor)).arg(roadCursor->data.dist).arg(statusName(roadCursor->data.status))
                          .arg(desc(roadCursor->prev), desc(roadCursor->next)));
}

void MainWindow::cursorMove(int where) {
    if (roads.isEmpty()) { err("Empty list", "There are no roads in the list."); return; }
    switch (where) {
    case 0: roadCursor = roads.headNode(); break;
    case 3: roadCursor = roads.tailNode(); break;
    case 1:
        if (!roadCursor) roadCursor = roads.tailNode();
        else if (roadCursor->prev) roadCursor = roadCursor->prev;
        else { ok("Already at the head of the list (prev = NULL)."); return; }
        break;
    case 2:
        if (!roadCursor) roadCursor = roads.headNode();
        else if (roadCursor->next) roadCursor = roadCursor->next;
        else { ok("Already at the tail of the list (next = NULL)."); return; }
        break;
    }
    setComboVertex(rFrom, roadCursor->data.a);
    setComboVertex(rTo, roadCursor->data.b);
    rDist->setValue(roadCursor->data.dist);
    rStatus->setCurrentIndex(roadCursor->data.status);
    refreshRoadTable();
}

void MainWindow::roadSelected() {
    auto sel = rTable->selectedItems();
    if (sel.isEmpty()) return;
    QTableWidgetItem* it = rTable->item(sel.first()->row(), 0);
    int a = it->data(Qt::UserRole).toInt(), b = it->data(Qt::UserRole + 1).toInt();
    auto* n = roads.findIf([=](const Road& r) { return r.a == a && r.b == b; });
    if (!n) return;
    setComboVertex(rFrom, a);
    setComboVertex(rTo, b);
    rDist->setValue(n->data.dist);
    rStatus->setCurrentIndex(n->data.status);
}

void MainWindow::addRoad() {
    int a = rFrom->currentData().toInt(), b = rTo->currentData().toInt();
    if (a == b) { err("Invalid road", "A road must connect two different intersections."); return; }
    if (roads.findIf([=](const Road& r) { return (r.a == a && r.b == b) || (r.a == b && r.b == a); })) {
        err("Duplicate road", QString("A road between %1 and %2 already exists.").arg(graph.name(a), graph.name(b))); return;
    }
    roads.pushBack(Road{a, b, rDist->value(), static_cast<RoadStatus>(rStatus->currentIndex())});
    rFilter.clear(); rSearch->clear();
    onRoadsChanged(QString("Road %1 - %2 (%3 km) added.").arg(graph.name(a), graph.name(b)).arg(rDist->value()));
}

void MainWindow::updateRoad() {
    int a = rFrom->currentData().toInt(), b = rTo->currentData().toInt();
    if (a == b) { err("Invalid road", "Choose two different intersections."); return; }
    auto* n = roads.findIf([=](const Road& r) { return (r.a == a && r.b == b) || (r.a == b && r.b == a); });
    if (!n) { err("Road not found", QString("No road connects %1 and %2. Use 'Add Road' to create it.")
                  .arg(graph.name(a), graph.name(b))); return; }
    n->data.dist = rDist->value();
    n->data.status = static_cast<RoadStatus>(rStatus->currentIndex());
    onRoadsChanged(QString("Road %1 - %2 updated: %3 km, %4.").arg(graph.name(a), graph.name(b))
                   .arg(n->data.dist).arg(statusName(n->data.status)));
}

void MainWindow::deleteRoad() {
    if (roads.isEmpty()) { err("Empty list", "There are no roads to delete."); return; }
    int a = rFrom->currentData().toInt(), b = rTo->currentData().toInt();
    auto sel = rTable->selectedItems();
    if (!sel.isEmpty()) {
        QTableWidgetItem* it = rTable->item(sel.first()->row(), 0);
        a = it->data(Qt::UserRole).toInt();
        b = it->data(Qt::UserRole + 1).toInt();
    }
    auto* n = roads.findIf([=](const Road& r) { return (r.a == a && r.b == b) || (r.a == b && r.b == a); });
    if (!n) { err("Road not found", QString("No road connects %1 and %2.").arg(graph.name(a), graph.name(b))); return; }
    if (QMessageBox::question(this, "Confirm delete",
                              QString("Delete road %1 - %2?").arg(graph.name(a), graph.name(b))) != QMessageBox::Yes) return;
    if (roadCursor == n) roadCursor = n->next ? n->next : n->prev;   // keep cursor valid
    roads.removeNode(n);
    onRoadsChanged(QString("Road %1 - %2 deleted.").arg(graph.name(a), graph.name(b)));
}

void MainWindow::searchRoad() {
    rFilter = rSearch->text().trimmed();
    refreshRoadTable();
    if (rFilter.isEmpty()) { ok("Showing all roads."); return; }
    if (rTable->rowCount() == 0) err("No match", QString("No road matches '%1'.").arg(rFilter));
    else ok(QString("%1 road(s) match '%2'.").arg(rTable->rowCount()).arg(rFilter));
}

// ---------------------------------------------------------------------------
//  SIGNAL PHASES (circular linked list) + QUEUES
// ---------------------------------------------------------------------------
void MainWindow::loadSamplePhases() {
    phases.append(SignalPhase{"Green", 4});
    phases.append(SignalPhase{"Yellow", 1});
    phases.append(SignalPhase{"Red", 5});
    ticksLeft = phases.current()->data.duration;
    // a few waiting vehicles so the priority queue can be demonstrated immediately
    addVehicleToQueue("CAR-301");
    addVehicleToQueue("TRK-501");
    addVehicleToQueue("BUS-401");
    addVehicleToQueue("AMB-101");
    refreshSignalUi();
}

void MainWindow::loadSampleVehicles() {
    auto id = [&](const QString& name) { for (int i = 0; i < graph.vertexCount(); ++i) if (graph.name(i) == name) return i; return 0; };
    vehicles.pushBack(Vehicle{"AMB-101",  "Ambulance",  id("Sunrise Colony"),  id("City Hospital"),  true});
    vehicles.pushBack(Vehicle{"FIRE-201", "Fire Truck", id("Fire Station"),    id("Green Park"),     true});
    vehicles.pushBack(Vehicle{"CAR-301",  "Car",        id("Green Park"),      id("Market Square"),  false});
    vehicles.pushBack(Vehicle{"BUS-401",  "Bus",        id("University Gate"), id("Port Terminal"),  false});
    vehicles.pushBack(Vehicle{"TRK-501",  "Truck",      id("Factory Gate"),    id("City Hall"),      false});
}

void MainWindow::refreshSignalUi() {
    phTable->blockSignals(true);
    phTable->setRowCount(0);
    auto* cur = phases.current();
    auto* n = phases.headNode();
    for (int k = 0; k < phases.size(); ++k, n = n->next) {
        int r = phTable->rowCount();
        phTable->insertRow(r);
        phTable->setItem(r, 0, cell(QString::number(k + 1)));
        phTable->setItem(r, 1, cell(n->data.name));
        phTable->setItem(r, 2, cell(QString("%1 s").arg(n->data.duration)));
        phTable->setItem(r, 3, cell(QString("%1 -> %2").arg(n == cur ? "ACTIVE" : "", n->next->data.name).trimmed()));
        if (n == cur)
            for (int c = 0; c < 4; ++c) {
                phTable->item(r, c)->setBackground(QColor(theme().rowActive));
                QFont f = phTable->item(r, c)->font(); f.setBold(true); phTable->item(r, c)->setFont(f);
            }
    }
    phTable->blockSignals(false);

    if (phases.isEmpty()) {
        signalLabel->setText("NO PHASES");
        signalLabel->setStyleSheet("background:#888;color:white;font-size:26px;font-weight:bold;border-radius:8px;");
        countdownLabel->setText("Add at least one phase (e.g. Green).");
        static_cast<TrafficLight*>(signalLight)->setPhase("");
        return;
    }
    const SignalPhase& p = cur->data;
    QString bg = "#607080", fg = "white";
    if (p.name.compare("Green", Qt::CaseInsensitive) == 0) bg = "#2e9e4f";
    else if (p.name.compare("Yellow", Qt::CaseInsensitive) == 0) { bg = "#f0c000"; fg = "black"; }
    else if (p.name.compare("Red", Qt::CaseInsensitive) == 0) bg = "#d03030";
    static_cast<TrafficLight*>(signalLight)->setPhase(p.name);
    signalLabel->setText(p.name.toUpper());
    signalLabel->setStyleSheet(QString("background:%1;color:%2;font-size:26px;font-weight:bold;border-radius:8px;").arg(bg, fg));
    countdownLabel->setText(QString("%1 s remaining of %2 s   |   tick #%3").arg(ticksLeft).arg(p.duration).arg(tickCount));
}

void MainWindow::refreshQueueUi() {
    waitList->clear();
    int pos = 1;
    for (auto* n = emergencyQ.frontPtr(); n; n = n->next) {
        QListWidgetItem* it = new QListWidgetItem(QString("%1.  %2   [EMERGENCY]").arg(pos++).arg(n->data.id));
        it->setData(Qt::UserRole, n->data.id);
        it->setBackground(QColor(theme().rowEmergency));
        waitList->addItem(it);
    }
    for (auto* n = normalQ.frontPtr(); n; n = n->next) {
        QListWidgetItem* it = new QListWidgetItem(QString("%1.  %2").arg(pos++).arg(n->data.id));
        it->setData(Qt::UserRole, n->data.id);
        waitList->addItem(it);
    }
    queueInfo->setText(QString("Emergency waiting: %1   |   Normal waiting: %2")
                       .arg(emergencyQ.size()).arg(normalQ.size()));
}

void MainWindow::addPhase() {
    QString name = phName->text().trimmed();
    if (name.isEmpty()) { err("Missing name", "Please enter a phase name (e.g. Green)."); return; }
    auto same = [&](const SignalPhase& p) { return p.name.compare(name, Qt::CaseInsensitive) == 0; };
    if (phases.findIf(same)) { err("Duplicate phase", QString("Phase '%1' already exists.").arg(name)); return; }
    phases.append(SignalPhase{name, phDur->value()});
    if (phases.size() == 1) ticksLeft = phDur->value();
    phName->clear();
    refreshSignalUi();
    ok(QString("Phase '%1' (%2 s) appended to the ring.").arg(name).arg(phDur->value()));
}

void MainWindow::updatePhase() {
    QString name = phName->text().trimmed();
    if (name.isEmpty()) { err("Missing name", "Select a phase or type its name."); return; }
    auto* n = phases.findIf([&](const SignalPhase& p) { return p.name.compare(name, Qt::CaseInsensitive) == 0; });
    if (!n) { err("Phase not found", QString("There is no phase named '%1'.").arg(name)); return; }
    n->data.duration = phDur->value();
    if (n == phases.current() && ticksLeft > n->data.duration) ticksLeft = n->data.duration;
    refreshSignalUi();
    ok(QString("Phase '%1' duration changed to %2 s.").arg(n->data.name).arg(n->data.duration));
}

void MainWindow::deletePhase() {
    if (phases.isEmpty()) { err("Empty ring", "There are no phases to delete."); return; }
    QString name = phName->text().trimmed();
    auto sel = phTable->selectedItems();
    if (!sel.isEmpty()) name = phTable->item(sel.first()->row(), 1)->text();
    if (name.isEmpty()) { err("Nothing selected", "Select a phase in the table or type its name."); return; }
    auto same = [&](const SignalPhase& p) { return p.name.compare(name, Qt::CaseInsensitive) == 0; };
    auto* n = phases.findIf(same);
    if (!n) { err("Phase not found", QString("There is no phase named '%1'.").arg(name)); return; }
    if (QMessageBox::question(this, "Confirm delete", QString("Delete phase '%1'?").arg(name)) != QMessageBox::Yes) return;
    bool wasCurrent = (n == phases.current());
    phases.removeIf(same);
    if (phases.isEmpty()) ticksLeft = 0;
    else if (wasCurrent) ticksLeft = phases.current()->data.duration;
    refreshSignalUi();
    ok(QString("Phase '%1' removed; the ring was re-linked.").arg(name));
}

void MainWindow::phaseSelected() {
    auto sel = phTable->selectedItems();
    if (sel.isEmpty()) return;
    QString name = phTable->item(sel.first()->row(), 1)->text();
    auto* n = phases.findIf([&](const SignalPhase& p) { return p.name == name; });
    if (!n) return;
    phName->setText(n->data.name);
    phDur->setValue(n->data.duration);
}

void MainWindow::tick() {
    if (phases.isEmpty()) {
        if (timer->isActive()) { timer->stop(); autoBtn->setText("Start Auto"); }
        err("No signal phases", "Add at least one phase (e.g. Green) before running the simulation.");
        return;
    }
    ++tickCount;
    if (ticksLeft <= 0) ticksLeft = phases.current()->data.duration;

    // emergency pre-emption: jump the rotating pointer straight to the Green phase
    if (preemptCheck->isChecked() && !emergencyQ.isEmpty() && !isGreen(phases.current()->data)) {
        auto* g = phases.findIf([](const SignalPhase& p) { return isGreen(p); });
        if (g) {
            phases.setCurrent(g);
            ticksLeft = g->data.duration;
            log("Emergency pre-emption: signal switched to GREEN for the waiting emergency vehicle.");
        }
    }

    // during green, release one vehicle per tick (emergency queue first)
    if (isGreen(phases.current()->data)) {
        QueuedVehicle q;
        if (emergencyQ.dequeue(q) || normalQ.dequeue(q)) {
            passedList->insertItem(0, QString("t=%1   %2%3").arg(tickCount).arg(q.id).arg(q.emergency ? "   [EMERGENCY]" : ""));
            if (passedList->count() > 100) delete passedList->takeItem(passedList->count() - 1);
            log(QString("Vehicle %1 passed through the junction.").arg(q.id));
        }
    }

    --ticksLeft;
    if (ticksLeft <= 0) {
        phases.advance();                       // circular pointer moves, wraps from last to first
        ticksLeft = phases.current()->data.duration;
    }
    refreshSignalUi();
    refreshQueueUi();
}

// ---------------------------------------------------------------------------
//  TREE
// ---------------------------------------------------------------------------
void MainWindow::fillTreeWidget() {
    treeWidget->clear();
    TreeNode* r = tree.getRoot();
    if (!r) return;
    QTreeWidgetItem* ri = new QTreeWidgetItem(treeWidget, QStringList() << r->name << r->level);
    ri->setData(0, Qt::UserRole, QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(r)));
    addTreeItems(r, ri);
    treeWidget->expandAll();
}

void MainWindow::addTreeItems(TreeNode* n, QTreeWidgetItem* parentItem) {
    for (TreeNode* c = n->firstChild; c; c = c->nextSibling) {
        QTreeWidgetItem* it = new QTreeWidgetItem(parentItem, QStringList() << c->name << c->level);
        it->setData(0, Qt::UserRole, QVariant::fromValue<quintptr>(reinterpret_cast<quintptr>(c)));
        addTreeItems(c, it);
    }
}

static TreeNode* nodeOfItem(QTreeWidgetItem* it) {
    return reinterpret_cast<TreeNode*>(it->data(0, Qt::UserRole).value<quintptr>());
}

void MainWindow::treeFind() {
    QString text = treeSearch->text().trimmed();
    if (text.isEmpty()) { err("Empty search", "Type part of a zone, area or intersection name."); return; }
    TreeNode* node = tree.findByName(text);
    if (!node) { err("Not found", QString("No location matches '%1'.").arg(text)); return; }
    QTreeWidgetItemIterator it(treeWidget);
    while (*it) {
        if (nodeOfItem(*it) == node) {
            for (QTreeWidgetItem* p = (*it)->parent(); p; p = p->parent()) p->setExpanded(true);
            treeWidget->setCurrentItem(*it);
            treeWidget->scrollToItem(*it);
            ok(QString("Found '%1' (%2) in the hierarchy.").arg(node->name, node->level));
            return;
        }
        ++it;
    }
}

void MainWindow::treeSelectionChanged() {
    auto sel = treeWidget->selectedItems();
    if (sel.isEmpty()) return;
    TreeNode* n = nodeOfItem(sel.first());
    QString path;
    for (TreeNode* p = n; p; p = p->parent) path = path.isEmpty() ? p->name : p->name + "  >  " + path;
    treePath->setText("Path: " + path);
}

void MainWindow::treeUseSelected(bool asStart) {
    auto sel = treeWidget->selectedItems();
    if (sel.isEmpty()) { err("Nothing selected", "Select an intersection in the tree first."); return; }
    TreeNode* n = nodeOfItem(sel.first());
    if (n->vertexId < 0) {
        err("Not an intersection", QString("'%1' is a %2. Select an intersection (leaf node).").arg(n->name, n->level.toLower()));
        return;
    }
    setComboVertex(asStart ? fromCombo : toCombo, n->vertexId);
    tabs->setCurrentIndex(0);
    ok(QString("%1 set to '%2'.").arg(asStart ? "Start" : "Destination", n->name));
}

// ---------------------------------------------------------------------------
//  LIVE DEMO: emergency route -> block a road on it -> reroute -> restore
// ---------------------------------------------------------------------------
void MainWindow::runDemo() {
    if (demoRunning) return;
    auto id = [this](const QString& name) {
        for (int i = 0; i < graph.vertexCount(); ++i) if (graph.name(i) == name) return i;
        return 0;
    };
    demoRunning = true;
    tabs->setCurrentIndex(0);
    computeRoute(id("Sunrise Colony"), id("City Hospital"), true, false, false);

    QTimer::singleShot(4000, this, [this] {
        RouteResult r;
        if (!history.peek(r) || r.len < 3) { demoRunning = false; return; }
        const int a = r.nodes[1], b = r.nodes[2];
        auto match = [a, b](const Road& x) { return (x.a == a && x.b == b) || (x.a == b && x.b == a); };
        auto* n = roads.findIf(match);
        if (!n) { demoRunning = false; return; }
        const RoadStatus before = n->data.status;
        n->data.status = ROAD_BLOCKED;
        onRoadsChanged(QString("Demo: road %1 - %2 blocked. Finding another way.").arg(graph.name(a), graph.name(b)));

        QTimer::singleShot(5000, this, [this, match, before] {
            auto* road = roads.findIf(match);
            if (road) { road->data.status = before; onRoadsChanged("Demo finished: road reopened."); }
            demoRunning = false;
        });
    });
}
