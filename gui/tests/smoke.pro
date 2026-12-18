QT += widgets testlib svg
CONFIG += c++17 console
CONFIG -= app_bundle
TEMPLATE = app
TARGET = gui_smoke
DESTDIR = ../../bin/qt
INCLUDEPATH += ../../src ..
SOURCES += smoke.cpp ../operations.cpp ../../src/store.cpp ../../src/auth.cpp ../../src/student.cpp ../../src/teacher.cpp ../../src/advanced.cpp
FORMS += ../mainwindow.ui
LIBS += -lbcrypt
DEFINES += NOMINMAX WIN32_LEAN_AND_MEAN
QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=GBK -include windows.h
