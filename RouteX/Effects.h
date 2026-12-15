// Effects.h - animated widgets. Purely visual: nothing here touches the data structures.
#ifndef EFFECTS_H
#define EFFECTS_H
#include <QWidget>
#include <QPushButton>
#include <QPainter>
#include <cmath>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QGraphicsDropShadowEffect>
#include <QTimer>
#include <QEvent>
#include "Theme.h"

// Creates an animation that calls `step` with each value.
template <typename F>
inline QVariantAnimation* makeAnim(QObject* owner, int ms, F step) {
    QVariantAnimation* a = new QVariantAnimation(owner);
    a->setDuration(ms);
    a->setEasingCurve(QEasingCurve::OutCubic);
    QObject::connect(a, &QVariantAnimation::valueChanged, owner,
                     [step](const QVariant& v) { step(v.toDouble()); });
    return a;
}
inline void runAnim(QVariantAnimation* a, double from, double to) {
    a->stop(); a->setStartValue(from); a->setEndValue(to); a->start();
}

// Sidebar entry with a hand-drawn icon and animated hover / selection.
class NavButton : public QPushButton {
public:
    NavButton(int icon, const QString& title, const QString& sub) : icon(icon), title(title), sub(sub) {
        setCheckable(true);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(58);
        setStyleSheet("min-height:58px; max-height:58px; padding:0; border:none;");
        setAccessibleName(title);
        hoverA = makeAnim(this, 180, [this](double v) { hover = v; update(); });
        selA   = makeAnim(this, 260, [this](double v) { sel = v; update(); });
        connect(this, &QPushButton::toggled, this, [this](bool on) { runAnim(selA, sel, on ? 1 : 0); });
    }
protected:
    bool event(QEvent* e) override {
        if (e->type() == QEvent::Enter) runAnim(hoverA, hover, 1);
        if (e->type() == QEvent::Leave) runAnim(hoverA, hover, 0);
        return QPushButton::event(e);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, int(18 * hover)));
        p.drawRoundedRect(r, 10, 10);
        if (sel > 0) {
            QLinearGradient g(r.topLeft(), r.topRight());
            g.setColorAt(0, QColor(47, 111, 237, int(255 * sel)));
            g.setColorAt(1, QColor(34, 150, 220, int(190 * sel)));
            p.setBrush(g);
            p.drawRoundedRect(r, 10, 10);
            p.setBrush(QColor("#67e8f9"));
            p.drawRoundedRect(QRectF(1, 29 - 16 * sel, 4, 32 * sel), 2, 2);
        }
        if (hasFocus()) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor("#67e8f9"), 1.5));
            p.drawRoundedRect(r, 10, 10);
        }
        drawIcon(p, QPointF(26 + 2 * hover, 29));
        p.setPen(QColor("#ffffff"));
        QFont f = font(); f.setPointSize(10); f.setBold(true); p.setFont(f);
        p.drawText(QRectF(48, 10, width() - 50, 20), Qt::AlignVCenter, title);
        f.setPointSize(8); f.setBold(false); p.setFont(f);
        p.setPen(isChecked() ? QColor("#e0edff") : QColor("#8fa0c4"));
        p.drawText(QRectF(48, 30, width() - 50, 18), Qt::AlignVCenter, sub);
    }
private:
    void drawIcon(QPainter& p, QPointF c) {
        p.save();
        p.translate(c);
        p.setPen(QPen(Qt::white, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        if (icon == 0) {            // map: connected places
            p.drawLine(-7, 6, 0, -6); p.drawLine(0, -6, 8, 3); p.drawLine(-7, 6, 8, 3);
            p.setBrush(Qt::white);
            for (const QPointF& q : {QPointF(-7, 6), QPointF(0, -6), QPointF(8, 3)}) p.drawEllipse(q, 2.5, 2.5);
        } else if (icon == 1) {     // vehicle
            p.drawRoundedRect(QRectF(-9, -3, 18, 8), 2, 2);
            p.drawLine(-5, -3, -2, -8); p.drawLine(-2, -8, 4, -8); p.drawLine(4, -8, 7, -3);
            p.drawEllipse(QPointF(-5, 7), 2, 2); p.drawEllipse(QPointF(5, 7), 2, 2);
        } else if (icon == 2) {     // road
            p.drawLine(-8, 9, -3, -9); p.drawLine(8, 9, 3, -9);
            p.drawLine(0, -7, 0, -4); p.drawLine(0, -1, 0, 2); p.drawLine(0, 5, 0, 8);
        } else if (icon == 3) {     // signal head
            p.drawRoundedRect(QRectF(-5, -10, 10, 20), 3, 3);
            p.setBrush(Qt::white);
            for (int y : {-5, 0, 5}) p.drawEllipse(QPointF(0, y), 1.6, 1.6);
        } else {                    // hierarchy
            p.drawRect(QRectF(-3, -9, 6, 5)); p.drawRect(QRectF(-9, 4, 6, 5)); p.drawRect(QRectF(3, 4, 6, 5));
            p.drawLine(0, -4, 0, 0); p.drawLine(-6, 0, 6, 0); p.drawLine(-6, 0, -6, 4); p.drawLine(6, 0, 6, 4);
        }
        p.restore();
    }
    int icon; QString title, sub;
    double hover = 0, sel = 0;
    QVariantAnimation *hoverA, *selA;
};

// Header card: number counts towards its new value and the accent bar flashes.
class StatCard : public QWidget {
public:
    StatCard(const QString& label, const QString& accent) : label(label), accent(accent) {
        setFixedSize(150, 58);
        countA = makeAnim(this, 500, [this](double v) { shown = v; update(); });
        flashA = makeAnim(this, 900, [this](double v) { flash = v; update(); });
    }
    void setValue(int v) {
        if (v == target) return;
        target = v;
        runAnim(countA, shown, v);
        runAnim(flashA, 1, 0);
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(theme().border), 1));
        p.setBrush(QColor(theme().panel));
        p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 12, 12);
        QColor glow(accent); glow.setAlpha(int(60 * flash));
        p.setPen(Qt::NoPen); p.setBrush(glow);
        p.drawRoundedRect(rect(), 12, 12);
        p.setBrush(QColor(accent));
        p.drawRoundedRect(QRectF(10, 12, 4, height() - 24), 2, 2);
        QFont f = font(); f.setPointSize(16); f.setBold(true); p.setFont(f);
        p.setPen(QColor(theme().text));
        p.drawText(QRectF(24, 5, width() - 28, 28), Qt::AlignVCenter, QString::number(qRound(shown)));
        f.setPointSize(8); f.setBold(false); p.setFont(f);
        p.setPen(QColor(theme().muted));
        p.drawText(QRectF(24, 33, width() - 28, 18), Qt::AlignVCenter, label);
    }
private:
    QString label, accent;
    int target = -1;
    double shown = 0, flash = 0;
    QVariantAnimation *countA, *flashA;
};

// Slide-in notification in the bottom-right corner.
class Toast : public QWidget {
public:
    explicit Toast(QWidget* parent) : QWidget(parent) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        hide();
        slide = makeAnim(this, 320, [this](double v) { shown = v; place(); if (v <= 0.001) hide(); });
        life.setSingleShot(true);
        connect(&life, &QTimer::timeout, this, [this] { runAnim(slide, shown, 0); });
    }
    void popup(const QString& message) {
        text = message;
        resize(360, 62);
        show(); raise();
        runAnim(slide, shown, 1);
        life.start(2800);
        update();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor(theme().border), 1));
        p.setBrush(QColor(theme().panel2));
        p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 12, 12);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#22c55e"));
        p.drawEllipse(QPointF(26, height() / 2.0), 10, 10);
        p.setPen(QPen(Qt::white, 2.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const double y = height() / 2.0;
        p.drawLine(QPointF(21.5, y), QPointF(25, y + 3.5));
        p.drawLine(QPointF(25, y + 3.5), QPointF(31, y - 3.5));
        p.setPen(QColor(theme().text));
        p.drawText(rect().adjusted(48, 6, -12, -6), Qt::AlignVCenter | Qt::TextWordWrap, text);
    }
private:
    void place() {
        if (!parentWidget()) return;
        const int right = parentWidget()->width() - 20;
        move(int(right - width() * shown + (1 - shown) * 30), parentWidget()->height() - height() - 44);
    }
    QString text;
    double shown = 0;
    QVariantAnimation* slide;
    QTimer life;
};

// Cross-fade: a snapshot of the old page dissolves over the new one.
class PageFade : public QWidget {
public:
    PageFade(QWidget* parent, const QPixmap& old) : QWidget(parent), shot(old) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setGeometry(parent->rect());
        QVariantAnimation* a = makeAnim(this, 280, [this](double v) { opacity = v; update(); });
        connect(a, &QVariantAnimation::finished, this, &QObject::deleteLater);
        runAnim(a, 1, 0);
        show(); raise();
    }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setOpacity(opacity);
        p.drawPixmap(int(-24 * (1 - opacity)), 0, shot);
    }
private:
    QPixmap shot;
    double opacity = 1;
};

// Soft glow that grows when the pointer is over a main button.
class HoverGlow : public QObject {
public:
    explicit HoverGlow(QPushButton* b) : QObject(b) {
        fx = new QGraphicsDropShadowEffect(b);
        fx->setOffset(0, 2);
        fx->setColor(QColor(60, 130, 255, 190));
        fx->setBlurRadius(0);
        b->setGraphicsEffect(fx);
        a = makeAnim(this, 220, [this](double v) { fx->setBlurRadius(v); });
        b->installEventFilter(this);
        b->setCursor(Qt::PointingHandCursor);
    }
    bool eventFilter(QObject*, QEvent* e) override {
        if (e->type() == QEvent::Enter) runAnim(a, fx->blurRadius(), 22);
        if (e->type() == QEvent::Leave) runAnim(a, fx->blurRadius(), 0);
        return false;
    }
private:
    QGraphicsDropShadowEffect* fx;
    QVariantAnimation* a;
};

// Three-lamp signal head with a breathing glow on the active lamp.
class TrafficLight : public QWidget {
public:
    explicit TrafficLight(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(60, 136);
        QTimer* t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] { if (isVisible()) { beat += 0.12; update(); } });
        t->start(40);
    }
    void setPhase(const QString& name) { phase = name.toLower(); update(); }
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QPen(QColor("#34425f"), 1));
        p.setBrush(QColor("#060b16"));
        p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 16, 16);
        const char* names[3] = {"red", "yellow", "green"};
        const char* on[3]    = {"#ef4444", "#facc15", "#22c55e"};
        for (int i = 0; i < 3; ++i) {
            const QPointF c(30, 29 + i * 39);
            const bool lit = phase == names[i];
            p.setPen(Qt::NoPen);
            if (lit) {
                QRadialGradient g(c, 27);
                QColor halo(on[i]); halo.setAlpha(int(150 + 60 * std::sin(beat)));
                g.setColorAt(0.4, halo); halo.setAlpha(0); g.setColorAt(1, halo);
                p.setBrush(g);
                p.drawEllipse(c, 27, 27);
            }
            p.setBrush(QColor(lit ? on[i] : "#26324b"));
            p.drawEllipse(c, 14, 14);
        }
    }
private:
    QString phase;
    double beat = 0;
};
#endif // EFFECTS_H
