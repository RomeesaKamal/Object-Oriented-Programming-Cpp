QT += widgets
CONFIG += c++11
TEMPLATE = app
TARGET = StudentPortalQt

SOURCES += qt_main.cpp \
           PortalData.cpp \
           User.cpp Admin.cpp Teacher.cpp Student.cpp Course.cpp ResultCard.cpp

HEADERS += PortalData.h \
           User.h Admin.h Teacher.h Student.h Course.h ResultCard.h

FORMS += mainWindow.ui \
         AdminDashboard.ui \
         StudentPortal.ui \
         TeacherDashboard.ui

# Keep the console entry point out of this Qt target: main.cpp defines its own main().
