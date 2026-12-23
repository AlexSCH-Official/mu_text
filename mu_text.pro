QT += core gui widgets
CONFIG += c++17 windows
CONFIG -= app_bundle

# The .mtx format uses zlib compression; qCompress/qUncompress (zlib) come from QtCore.

RC_FILE = mu_text.rc
RESOURCES += resources.qrc

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    sectionblock.cpp

HEADERS += \
    mainwindow.h \
    sectionblock.h

# Install target: place the executable next to sources for convenience.
target.path = $$PWD
INSTALLS += target
