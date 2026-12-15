QT       += core gui widgets
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG   += c++17
TARGET    = RouteX
TEMPLATE  = app

SOURCES += main.cpp MainWindow.cpp MapWidget.cpp Graph.cpp
HEADERS += Theme.h Effects.h MainWindow.h MapWidget.h Graph.h DataStructures.h Models.h
