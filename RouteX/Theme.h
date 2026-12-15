// Theme.h - colour palettes and stylesheet (no data-structure logic).
#ifndef THEME_H
#define THEME_H
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QColor>

struct Colors {
    const char *bg, *panel, *panel2, *border, *text, *muted, *accent, *accentHi,
               *grid, *road, *rowEmergency, *rowCongested, *rowBlocked, *rowActive, *danger;
};

inline bool& darkMode() { static bool dark = true; return dark; }

inline const Colors& theme() {
    static const Colors dark  = {"#0b1424", "#121f38", "#1a2a49", "#27395e", "#e8eefc", "#93a4c8",
                                 "#2f6fed", "#4c86ff", "#16253f", "#3f8f6b",
                                 "#46202e", "#4a3717", "#4d1f24", "#1f3d75", "#ff8a80"};
    static const Colors light = {"#eef1f6", "#ffffff", "#f3f5fa", "#dbe2ee", "#17233c", "#5d6a82",
                                 "#2557d6", "#1d47b5", "#e8edf5", "#86c29a",
                                 "#ffe1e1", "#ffe8c2", "#fbd0d0", "#cadcff", "#b42318"};
    return darkMode() ? dark : light;
}

inline void applyTheme(QApplication& app) {
    const Colors& c = theme();
    app.setStyle(QStyleFactory::create("Fusion"));

    QFont font = app.font();
    font.setFamily("Segoe UI");          // falls back to the system font elsewhere
    font.setPointSize(10);
    app.setFont(font);

    QPalette pal;
    pal.setColor(QPalette::Window,          QColor(c.bg));
    pal.setColor(QPalette::WindowText,      QColor(c.text));
    pal.setColor(QPalette::Base,            QColor(c.panel));
    pal.setColor(QPalette::AlternateBase,   QColor(c.panel2));
    pal.setColor(QPalette::Text,            QColor(c.text));
    pal.setColor(QPalette::Button,          QColor(c.panel2));
    pal.setColor(QPalette::ButtonText,      QColor(c.text));
    pal.setColor(QPalette::Highlight,       QColor(c.accent));
    pal.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    pal.setColor(QPalette::ToolTipBase,     QColor(c.panel2));
    pal.setColor(QPalette::ToolTipText,     QColor(c.text));
    pal.setColor(QPalette::PlaceholderText, QColor(c.muted));
    app.setPalette(pal);

    QString css = R"(
        QMainWindow, QScrollArea, QScrollArea > QWidget > QWidget { background: @bg; }
        QLabel#pageTitle { font-size: 23px; font-weight: 700; }
        QLabel#pageSub, QLabel#muted { color: @muted; }
        QLabel#chip { background: @panel; border: 1px solid @border; border-radius: 8px; padding: 7px 12px; }

        QTabWidget::pane { border: none; }
        QGroupBox { background: @panel; border: 1px solid @border; border-radius: 12px;
                    margin-top: 0; padding: 36px 6px 6px 6px; font-weight: 600; }
        QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 14px; top: 11px; }
        QGroupBox QWidget { font-weight: normal; }

        QPushButton { background: @panel2; color: @text; border: 1px solid @border; border-radius: 8px;
                      padding: 8px 12px; min-height: 18px; }
        QPushButton:hover { border-color: @accentHi; }
        QPushButton:pressed { background: @border; padding-top: 9px; padding-bottom: 7px; }
        QPushButton:focus { border: 2px solid @accentHi; }
        QPushButton[role="primary"] { color: #ffffff; border: 1px solid @accentHi; font-weight: 600;
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 @accentHi, stop:1 @accent); }
        QPushButton[role="primary"]:pressed { background: @accent; }
        QPushButton[role="danger"] { color: @danger; }
        QPushButton[role="danger"]:hover { border-color: @danger; }

        QLineEdit, QComboBox { background: @panel2; color: @text; border: 1px solid @border; border-radius: 8px;
                               padding: 6px 9px; min-height: 20px; }
        QLineEdit:hover, QComboBox:hover { border-color: @muted; }
        QLineEdit:focus, QComboBox:focus { border: 2px solid @accentHi; padding: 5px 8px; }
        QComboBox::drop-down { border: none; width: 26px; }
        QComboBox QAbstractItemView { background: @panel2; color: @text; border: 1px solid @border;
                                      selection-background-color: @accent; }

        QTableWidget, QTreeWidget, QListWidget, QTextEdit, QPlainTextEdit {
            background: @panel; color: @text; border: 1px solid @border; border-radius: 10px; outline: 0; }
        QHeaderView { background: transparent; }
        QHeaderView::section { background: @panel2; color: @muted; border: none;
                               border-bottom: 1px solid @border; padding: 10px; font-weight: 600; }
        QTableWidget::item:selected, QListWidget::item:selected, QTreeWidget::item:selected {
            background: @accent; color: #ffffff; }
        QListWidget::item { padding: 7px 9px; border-bottom: 1px solid @border; }
        QTreeWidget::item { padding: 6px 2px; }

        QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
        QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
        QScrollBar::handle { background: @border; border-radius: 3px; min-height: 28px; min-width: 28px; }
        QScrollBar::handle:hover { background: @muted; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
        QStatusBar { background: @panel; color: @muted; border-top: 1px solid @border; }
    )";
    // longer names first, so "@panel" does not eat "@panel2"
    const struct { const char* key; const char* value; } map[] = {
        {"@accentHi", c.accentHi}, {"@accent", c.accent}, {"@panel2", c.panel2}, {"@panel", c.panel},
        {"@border", c.border}, {"@muted", c.muted}, {"@danger", c.danger}, {"@text", c.text}, {"@bg", c.bg}};
    for (const auto& m : map) css.replace(m.key, m.value);
    app.setStyleSheet(css);
}
#endif // THEME_H
