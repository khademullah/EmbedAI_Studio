QT += core gui widgets

TARGET = EmbedAI_Studio
TEMPLATE = app

CONFIG += c++17

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h


# 1. Force the toolchain to use native system threads instead of legacy stubs
CONFIG += thread

# 2. Instruct the GNU Linker (ld) to bypass duplicate private internal stubs safely
QMAKE_LFLAGS += -Wl,--allow-shlib-undefined