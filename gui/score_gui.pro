QT += widgets svg
CONFIG += c++17
TEMPLATE = app
TARGET = score_gui
DESTDIR = ../bin/qt
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
UI_DIR = build/ui
INCLUDEPATH += ../src
SOURCES += main.cpp operations.cpp ../src/store.cpp ../src/auth.cpp ../src/student.cpp ../src/teacher.cpp ../src/advanced.cpp
HEADERS += operations.h distribution.h
FORMS += mainwindow.ui
win32:LIBS += -lbcrypt
# 业务数据延用 GBK，界面通过 Windows 本地编码转换。
DEFINES += NOMINMAX WIN32_LEAN_AND_MEAN
QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=GBK -include windows.h
