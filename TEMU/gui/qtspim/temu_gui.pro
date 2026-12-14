# TEMU 图形界面（基于 QtSpim 界面，内核替换为 TEMU）
#
# 与上游 QtSpim 的区别：
#   * 不编译 spim 内核（CPU/*.c）和汇编器（parser/scanner），
#     内核调用全部由 ../bridge/ 里的桥接层实现；
#   * 产物输出到 TEMU/build/temu-gui，不影响控制台版本 build/temu。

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
