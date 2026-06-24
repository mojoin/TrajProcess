win32:TEMPLATE = vcapp
unix:TEMPLATE = app
TARGET = TrajProcess

QT += core gui widgets

CONFIG( debug, debug|release ){
DESTDIR=../../Bin/x64/Debug
BUILD_NAME = Debug
}else{
DESTDIR=../../Bin/x64/Release
BUILD_NAME = Release
}

QMAKE_LFLAGS += -Wl,-rpath-link=$$DESTDIR
QMAKE_CXXFLAGS += -std=c++17 -fopenmp \
                  -Wno-unused-parameter \
                  -Wno-unused-variable \
                  -Wno-unused-function \
                  -Wno-unused-result \
                  -Wno-unknown-pragmas \
                  -Wno-unused-local-typedefs \
                  -Wno-unused-but-set-variable \
                  -Wno-sign-compare

DEFINES += HAVE_BREAKPAD

# The following define makes your compiler emit warnings if you use
# any feature of Qt which has been marked as deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

FORMS += TrajProcessDlg.ui \
	ProgressDlg.ui

HEADERS += TrajProcessDlg.h \
           IProgress.h \
           TrajCommon.h \
           TrajHeader.h \
           TrajProcessThd.h \
           ProgressDlg.h

SOURCES +=  DataCleaning.cpp    \
            DataSelectRaster.cpp \
            DataSelectVector.cpp \
            IProgress.cpp \
            TrajCommon.cpp \
            TrajProcessDlg.cpp  \
            TrajProcessThd.cpp \
            ProgressDlg.cpp \
            main.cpp          

TRANSLATIONS += \
            TrajProcess_zh_CN.ts

win32{

INCLUDEPATH  += ../../3rdParty/boost/include

LIBS         += -L../../3rdParty/boost/lib/

}

unix{

INCLUDEPATH += /usr/local/include \
               /usr/local/include/breakpad

DEPENDPATH +=  /usr/local/include \
               /usr/local/include/breakpad

LIBS += -L$$DESTDIR \
        -L/usr/local/lib/ \
        -L/usr/local/lib64/ \
        -lgdal -lgomp -lstdc++fs

if(contains(DEFINES, HAVE_BREAKPAD)){
LIBS += -lbreakpad_client
}

}
