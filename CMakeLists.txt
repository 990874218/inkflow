cmake_minimum_required(VERSION 3.21)

project(InkFlow VERSION 0.9.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTORCC ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/extern.cmake")

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Charts Multimedia Network)
qt_standard_project_setup()

qt_add_executable(InkFlow
    WIN32
    src/main.cpp
    src/ui/mainwindow.h
    src/ui/mainwindow.cpp
    src/ui/dateheader.h
    src/ui/dateheader.cpp
    src/ui/inktaskdelegate.h
    src/ui/inktaskdelegate.cpp
    src/ui/inkaddbar.h
    src/ui/inkaddbar.cpp
    src/ui/bamboosidebar.h
    src/ui/bamboosidebar.cpp
    src/ui/foldeditpanel.h
    src/ui/foldeditpanel.cpp
    src/ui/commands.h
    src/ui/commands.cpp
    src/core/task.h
    src/core/taskdatabase.h
    src/core/taskdatabase.cpp
    src/core/tasklistmodel.h
    src/core/tasklistmodel.cpp
    src/core/taskfilterproxy.h
    src/core/taskfilterproxy.cpp
    src/managers/traymanager.h
    src/managers/traymanager.cpp
    src/managers/remindermanager.h
    src/managers/remindermanager.cpp
    src/managers/thememanager.h
    src/managers/thememanager.cpp
    src/managers/globalhotkeymanager.h
    src/managers/globalhotkeymanager.cpp
    src/managers/exportmanager.h
    src/managers/exportmanager.cpp
    src/managers/soundmanager.h
    src/managers/soundmanager.cpp
    src/managers/focusmanager.h
    src/managers/focusmanager.cpp
    src/managers/syncmanager.h
    src/managers/syncmanager.cpp
    src/managers/updatemanager.h
    src/managers/updatemanager.cpp
    src/managers/crashreporter.h
    src/managers/crashreporter.cpp
    src/ui/particleoverlay.h
    src/ui/particleoverlay.cpp
    src/ui/statspanel.h
    src/ui/statspanel.cpp
    src/utils/lunarcalendar.h
    src/utils/lunarcalendar.cpp
    fonts.qrc
    app.qrc
    i18n.qrc
    sounds.qrc
    images.qrc
    app_icon.rc


)

target_include_directories(InkFlow PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(InkFlow PRIVATE Qt6::Widgets Qt6::Sql Qt6::Charts Qt6::Multimedia Qt6::Network)

if (WIN32)
    target_link_libraries(InkFlow PRIVATE Dbghelp)
endif()

