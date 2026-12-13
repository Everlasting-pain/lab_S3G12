QT += widgets sql
CONFIG += c++17
SOURCES += main.cpp mainwindow.cpp
HEADERS += mainwindow.h
msvc: QMAKE_CXXFLAGS += /utf-8
