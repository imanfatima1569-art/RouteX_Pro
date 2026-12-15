#ifndef MAPWIDGET_H
#define MAPWIDGET_H
#include <QWidget>
#include <QElapsedTimer>
#include "Graph.h"
#include "DataStructures.h"
#include "Models.h"

class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget* parent = nullptr);

    // The map reads the road list directly so it always shows the current data.
    void setData(const Graph* g, const DoublyLinkedList<Road>* roads);
    void setRoute(const RouteResult& r) { route = r; routeClock.restart(); update(); }
    void clearRoute() { route = RouteResult(); update(); }
    void setEndpoints(int from, int to) { startV = from; endV = to; update(); }

signals:
    void nodeClicked(int vertex, bool leftButton);
    void roadClicked(int a, int b);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    QSize minimumSizeHint() const override { return QSize(520, 340); }

private:
    const Graph* graph;
    const DoublyLinkedList<Road>* roads;
    RouteResult route;
    int startV, endV;
    QElapsedTimer clock, routeClock;       // drive the animations

    QPointF toScreen(int v) const;
    bool onRoute(int a, int b) const;
    void drawTraveller(class QPainter& p, double seconds);
};

#endif
