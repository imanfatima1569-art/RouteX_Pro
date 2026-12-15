#include "MapWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QtMath>
#include <cmath>
#include <QTimer>
#include "Theme.h"

static const double LOGICAL_W = 1000.0;
static const double LOGICAL_H = 600.0;

MapWidget::MapWidget(QWidget* parent)
    : QWidget(parent), graph(nullptr), roads(nullptr), startV(-1), endV(-1) {
    setMinimumSize(520, 340);
    clock.start();
    routeClock.start();
    QTimer* frame = new QTimer(this);
    connect(frame, &QTimer::timeout, this, [this] { if (isVisible()) update(); });
    frame->start(33);
}

// Vehicle that keeps driving along the current route.
void MapWidget::drawTraveller(QPainter& p, double seconds) {
    if (!route.found || route.len < 2) return;
    double total = 0;
    for (int i = 0; i + 1 < route.len; ++i)
        total += QLineF(toScreen(route.nodes[i]), toScreen(route.nodes[i + 1])).length();
    if (total <= 0) return;
    double left = std::fmod(seconds * 150.0, total);
    QPointF at = toScreen(route.nodes[0]);
    for (int i = 0; i + 1 < route.len; ++i) {
        QLineF seg(toScreen(route.nodes[i]), toScreen(route.nodes[i + 1]));
        if (left <= seg.length()) { at = seg.pointAt(left / seg.length()); break; }
        left -= seg.length();
    }
    const bool siren = int(seconds * 4) % 2 == 0;
    QColor halo(route.emergency ? (siren ? "#ef4444" : "#3b82f6") : "#22d3ee");
    halo.setAlpha(90);
    p.setPen(Qt::NoPen);
    p.setBrush(halo);
    p.drawEllipse(at, 19, 19);
    p.setPen(QPen(QColor(route.emergency ? "#dc2626" : "#2557d6"), 2));
    p.setBrush(Qt::white);
    p.drawEllipse(at, 11, 11);
    p.setPen(QPen(QColor(route.emergency ? "#dc2626" : "#2557d6"), 3, Qt::SolidLine, Qt::RoundCap));
    if (route.emergency) {                       // medical cross
        p.drawLine(at + QPointF(-5, 0), at + QPointF(5, 0));
        p.drawLine(at + QPointF(0, -5), at + QPointF(0, 5));
    } else {
        p.drawPoint(at);
    }
}

void MapWidget::setData(const Graph* g, const DoublyLinkedList<Road>* r) {
    graph = g;
    roads = r;
    update();
}

QPointF MapWidget::toScreen(int v) const {
    double mx = 40, my = 44;
    double sx = (width()  - 2 * mx) / LOGICAL_W;
    double sy = (height() - 2 * my) / LOGICAL_H;
    return QPointF(mx + graph->x(v) * sx, my + graph->y(v) * sy);
}

bool MapWidget::onRoute(int a, int b) const {
    if (!route.found) return false;
    for (int i = 0; i + 1 < route.len; ++i) {
        int p = route.nodes[i], q = route.nodes[i + 1];
        if ((p == a && q == b) || (p == b && q == a)) return true;
    }
    return false;
}

void MapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Colors& c_ = theme();
    const double now = clock.elapsed() / 1000.0;
    p.setPen(QPen(QColor(c_.border), 1));
    p.setBrush(QColor(c_.panel));
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);
    if (!graph || !roads) return;

    // faint street grid
    p.setPen(QPen(QColor(c_.grid), 1));
    for (int x = 40; x < width() - 1; x += 40)  p.drawLine(x, 1, x, height() - 2);
    for (int y = 40; y < height() - 1; y += 40) p.drawLine(1, y, width() - 2, y);

    const QColor routeColor(route.emergency ? "#a855f7" : "#3b82f6");

    // ---- 1: roads ----
    for (auto* n = roads->headNode(); n; n = n->next) {
        const Road& r = n->data;
        const QPointF A = toScreen(r.a), B = toScreen(r.b);
        QPen pen(QColor(c_.road), 5, Qt::SolidLine, Qt::RoundCap);
        if (r.status == ROAD_CONGESTED) pen.setColor(QColor("#f59e0b"));
        if (r.status == ROAD_BLOCKED) { pen.setColor(QColor("#ef4444")); pen.setStyle(Qt::DashLine); }
        p.setPen(pen);
        p.drawLine(A, B);
        if (r.status == ROAD_CONGESTED) {          // slow-moving traffic
            QPen flow(QColor(255, 255, 255, 170), 2, Qt::CustomDashLine, Qt::RoundCap);
            flow.setDashPattern({2, 6});
            flow.setDashOffset(-now * 4);
            p.setPen(flow);
            p.drawLine(A, B);
        }
    }

    // ---- route: draws itself from start to destination, then flows ----
    if (route.found && route.len > 1) {
        QPainterPath path(toScreen(route.nodes[0]));
        const double grow = qMin(1.0, routeClock.elapsed() / 900.0) * (route.len - 1);
        for (int i = 0; i + 1 < route.len && i < grow; ++i) {
            const QLineF seg(toScreen(route.nodes[i]), toScreen(route.nodes[i + 1]));
            path.lineTo(seg.pointAt(qMin(1.0, grow - i)));
        }
        QColor glow = routeColor; glow.setAlpha(int(70 + 30 * std::sin(now * 3)));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(glow, 18, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
        p.setPen(QPen(routeColor, 8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(path);
        QPen flow(QColor(255, 255, 255, 210), 2.5, Qt::CustomDashLine, Qt::RoundCap);
        flow.setDashPattern({3, 5});
        flow.setDashOffset(-now * 14);
        p.setPen(flow);
        p.drawPath(path);
    }

    // ---- 2: distance badges ----
    QFont bf = font(); bf.setPointSize(8); bf.setBold(true);
    p.setFont(bf);
    for (auto* n = roads->headNode(); n; n = n->next) {
        const Road& r = n->data;
        QPointF mid = (toScreen(r.a) + toScreen(r.b)) / 2.0;
        QRectF box(mid.x() - 14, mid.y() - 10, 28, 20);
        const bool blocked = r.status == ROAD_BLOCKED;
        p.setPen(QPen(QColor(blocked ? "#ef4444" : c_.border), 1));
        p.setBrush(QColor(blocked ? c_.rowBlocked : c_.panel2));
        p.drawRoundedRect(box, 10, 10);
        p.setPen(QColor(blocked ? c_.danger : c_.text));
        p.drawText(box, Qt::AlignCenter, blocked ? QString("X") : QString::number(r.dist));
    }

    // ---- 3: intersections and their names ----
    QFont nf = font(); nf.setPointSize(9); nf.setBold(true);
    p.setFont(nf);
    for (int v = 0; v < graph->vertexCount(); ++v) {
        QPointF c = toScreen(v);
        const bool end = (v == startV || v == endV);
        const double rad = end ? 15 : 10;
        if (end) {                                // expanding ring around start / destination
            const double wave = std::fmod(now * 0.9, 1.0);
            QColor ring(v == startV ? "#22c55e" : "#ef4444");
            ring.setAlpha(int(200 * (1 - wave)));
            p.setPen(QPen(ring, 2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(c, rad + 18 * wave, rad + 18 * wave);
        }
        p.setPen(QPen(QColor(end ? "#ffffff" : c_.muted), 3));
        p.setBrush(QColor(v == startV ? "#16a34a" : v == endV ? "#dc2626" : c_.panel2));
        p.drawEllipse(c, rad, rad);
        if (end) {
            p.setPen(Qt::white);
            p.drawText(QRectF(c.x() - 12, c.y() - 10, 24, 20), Qt::AlignCenter, v == startV ? "S" : "D");
        }
        const double tw = p.fontMetrics().horizontalAdvance(graph->name(v)) + 12;
        QRectF tag(c.x() - tw / 2, c.y() + rad + 3, tw, 18);
        p.setPen(Qt::NoPen);
        QColor back(c_.panel); back.setAlpha(225);
        p.setBrush(back);
        p.drawRoundedRect(tag, 5, 5);
        p.setPen(QColor(c_.text));
        p.drawText(tag, Qt::AlignCenter, graph->name(v));
    }

    drawTraveller(p, now);

    // ---- hint and legend ----
    QFont sf = font(); sf.setPointSize(8); p.setFont(sf);
    p.setPen(QColor(c_.muted));
    p.drawText(QRect(14, 8, width() - 28, 18), Qt::AlignLeft | Qt::AlignVCenter,
               "Left-click a place: start.  Right-click: destination.  Click a road: change its traffic.");
    const char* labels[5] = {"Open", "Congested", "Blocked", "Route", "Emergency route"};
    const char* colors[5] = {c_.road, "#f59e0b", "#ef4444", "#3b82f6", "#a855f7"};
    int x = 14;
    const int y = height() - 16;
    for (int i = 0; i < 5; ++i) {
        p.setPen(QPen(QColor(colors[i]), 5, i == 2 ? Qt::DotLine : Qt::SolidLine, Qt::RoundCap));
        p.drawLine(x, y, x + 18, y);
        p.setPen(QColor(c_.text));
        p.drawText(x + 26, y + 4, labels[i]);
        x += 44 + p.fontMetrics().horizontalAdvance(labels[i]);
    }
}

void MapWidget::mousePressEvent(QMouseEvent* e) {
    if (!graph || !roads) return;
    #if QT_VERSION >= QT_VERSION_CHECK(6,0,0)
    QPointF pos = e->position();
#else
    QPointF pos = e->localPos();
#endif

    // nodes first
    for (int v = 0; v < graph->vertexCount(); ++v) {
        QPointF c = toScreen(v);
        if (QLineF(c, pos).length() <= 18) {
            emit nodeClicked(v, e->button() == Qt::LeftButton);
            return;
        }
    }
    if (e->button() != Qt::LeftButton) return;

    // then roads (distance from point to segment)
    for (auto* n = roads->headNode(); n; n = n->next) {
        QPointF A = toScreen(n->data.a), B = toScreen(n->data.b);
        QPointF AB = B - A, AP = pos - A;
        double len2 = AB.x() * AB.x() + AB.y() * AB.y();
        double t = len2 > 0 ? (AP.x() * AB.x() + AP.y() * AB.y()) / len2 : 0;
        t = qBound(0.0, t, 1.0);
        QPointF proj = A + AB * t;
        if (QLineF(proj, pos).length() <= 8) {
            emit roadClicked(n->data.a, n->data.b);
            return;
        }
    }
}
