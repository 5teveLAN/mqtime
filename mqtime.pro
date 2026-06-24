QT += widgets
QT += mqtt

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    event.cpp \
    eventhandler.cpp \
    main.cpp \
    mainwindow.cpp \
    mqtthandler.cpp \
    multiselectcalendar.cpp \
    participant.cpp \
    session.cpp \
    timeslot.cpp

HEADERS += \
    event.h \
    eventhandler.h \
    mainwindow.h \
    mqtthandler.h \
    multiselectcalendar.h \
    participant.h \
    session.h \
    timeslot.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
