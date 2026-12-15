
QT += core widgets printsupport

TARGET = temu-gui
TEMPLATE = app
CONFIG += c++11 release

DESTDIR      = $$PWD/../../build
OBJECTS_DIR  = $$PWD/../../build/gui/qt
MOC_DIR      = $$PWD/../../build/gui/qt
RCC_DIR      = $$PWD/../../build/gui/qt
UI_DIR       = $$PWD/../../build/gui/qt

INCLUDEPATH += $$PWD $$PWD/../CPU $$PWD/../bridge $$PWD/../../build/gui/qt

SOURCES += main.cpp \
           spimview.cpp \
           menu.cpp \
           regwin.cpp \
           textwin.cpp \
           datawin.cpp \
           state.cpp \
           console.cpp \
           spim_support.cpp \
           ../bridge/temu_spim_api.cpp

HEADERS += spimview.h \
           regtextedit.h \
           texttextedit.h \
           datatextedit.h \
           spim_settings.h \
           settablecheckbox.h \
           console.h

FORMS += spimview.ui \
         savelogfile.ui \
         printwindows.ui \
         runparams.ui \
         settings.ui \
         changevalue.ui \
         breakpoint.ui

RESOURCES += windows_images.qrc \
             exception.qrc

# TEMU 内核（由顶层 Makefile 的 gui target 先编译成静态库）
LIBS += -L$$PWD/../../build/gui -ltemu
