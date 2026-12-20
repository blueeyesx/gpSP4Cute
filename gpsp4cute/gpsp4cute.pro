TEMPLATE = app
TARGET = gpsp

QT += core \
    gui

HEADERS += autolog.h \\
    filewidget.h \
    dpadwidget.h \
    QRemoteControlKeys.h \
    aboutdialog.h \
    controlsettings.h \
    videosettings.h \
    audiosettings.h \
    keyconfigdialog.h \
    viewcontroller.h \
    emusettings.h \
    gpspadaptation.h \
    gpspSettings.h \
    gpsp4Qt.h \
    cuteErrorDialog.h \
    rightbuttonwidget.h \
    AntAudio.h \
    imagefilters.h \
    fsr1_cpu.h \
    filter.h \
    types.h \
    xbrz.h
    
SOURCES += autolog.cpp \\
    cuteErrorDialog.cpp \
    filewidget.cpp \
    dpadwidget.cpp \
    QRemoteControlKeys.cpp \
    aboutdialog.cpp \
    controlsettings.cpp \
    videosettings.cpp \
    audiosettings.cpp \
    keyconfigdialog.cpp \
    viewcontroller.cpp \
    emusettings.cpp \
    gpspadaptation.cpp \
    main.cpp \
    gpsp4Qt.cpp \
    rightbuttonwidget.cpp \
    AntAudio.cpp \
    imagefilters.cpp \
    fsr1_cpu.cpp \
    hq2x.cpp \
    2xsai.cpp \
    xbrz.cpp
    
FORMS += cuteErrorDialog.ui \
    filewidget.ui \
    aboutdialog.ui \
    controlsettings.ui \
    videosettings.ui \
    keyconfigdialog.ui \
    audiosettings.ui \
    emusettings.ui

RESOURCES += gpspresources.qrc

symbian:LIBS += -lgpsp4symbian.lib \
    -lws32 \
    -lcone \
    -lmediaclientaudiostream \
    -leikcore \
    -lavkon \
    -lremconcoreapi \
    -lremconinterfacebase \
    -lecom \
    -lhal \
    -lmmfcontrollerframework #TODO: remove when audio can be removed..

 symbian:TARGET.UID3 \
    = \
    0xE0D278F3
symbian:TARGET.EPOCHEAPSIZE = 0x800000 \
    0x1400000
    
symbian:TARGET.EPOCSTACKKSIZE = 0x20000
symbian: TARGET.CAPABILITY = UserEnvironment
symbian:ICON = gfx/gpsp.svg
symbian:INCLUDEPATH += ../gpsp/inc/
symbian:MACRO = SYMBIAN_ENABLE_SPLIT_HEADERS

OTHER_FILES += summelistyle.qss

#pkg files
gpspFiles.sources = sis\\game_config.txt
gpspFiles.path = !:\\private\\E0D278F3\\game_config.txt
DEPLOYMENT += gpspFiles;


packageheader = "$${LITERAL_HASH}{\"gpsp\"}, (0xE0D278F3), 0, 7, 3 "
default_deployment.pkg_prerules = packageheader

# xBRZ uses C++11 lambdas; GCC 4.6-era Symbian toolchains accept -std=c++0x.
QMAKE_CXXFLAGS += -std=c++0x
