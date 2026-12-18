cmake_minimum_required(VERSION 3.16)
project(StudentPortalQt LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
add_executable(StudentPortalQt
    qt_main.cpp PortalData.cpp
    User.cpp Admin.cpp Teacher.cpp Student.cpp Course.cpp ResultCard.cpp)
target_link_libraries(StudentPortalQt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)
