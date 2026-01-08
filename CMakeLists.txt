cmake_minimum_required(VERSION 3.5)

set(PROJECT_NAME cutefish-dock)
project(${PROJECT_NAME})

set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_TRANSLATIONS "Build translations" ON)

find_package(Qt5 CONFIG REQUIRED Widgets DBus X11Extras Concurrent LinguistTools QuickControls2)
include(GNUInstallDirs)

find_package(KF5WindowSystem REQUIRED)
find_package(KWayland QUIET)
find_package(KF5Wayland QUIET)

set(KWAYLAND_TARGET "")
if (TARGET KWayland::Client)
    set(KWAYLAND_TARGET KWayland::Client)
elseif (TARGET KF5::WaylandClient)
    set(KWAYLAND_TARGET KF5::WaylandClient)
endif()

set(SRCS
    src/applicationitem.h
    src/applicationmodel.cpp
    src/docksettings.cpp
    src/iconthemeimageprovider.cpp
    src/main.cpp
    src/mainwindow.cpp
    src/systemappmonitor.cpp
    src/systemappitem.cpp
    src/processprovider.cpp
    src/trashmanager.cpp
    src/utils.cpp
    src/windowinterface.h
    src/xwindowinterface.cpp
    src/activity.cpp

    src/fakewindow.cpp
)

if (KWAYLAND_TARGET)
    list(APPEND SRCS src/waylandwindowinterface.cpp)
endif()

set(RESOURCES
    resources.qrc
)

qt5_add_dbus_adaptor(DBUS_SOURCES
                     src/com.wayfish.Dock.xml
                     src/mainwindow.h MainWindow)
set_source_files_properties(${DBUS_SOURCES} PROPERTIES SKIP_AUTOGEN ON)

add_executable(${PROJECT_NAME} ${SRCS} ${DBUS_SOURCES} ${RESOURCES})
target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt5::Core
        Qt5::Widgets
        Qt5::Quick
        Qt5::QuickControls2
        Qt5::X11Extras
        Qt5::Concurrent
        Qt5::DBus
        KF5::WindowSystem
)

if (KWAYLAND_TARGET)
    target_link_libraries(${PROJECT_NAME} PRIVATE ${KWAYLAND_TARGET})
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_KWAYLAND=1)
else()
    target_compile_definitions(${PROJECT_NAME} PRIVATE HAVE_KWAYLAND=0)
endif()

if (ENABLE_TRANSLATIONS AND Qt5_LUPDATE_EXECUTABLE)
    file(GLOB TS_FILES translations/*.ts)
    qt5_create_translation(QM_FILES ${TS_FILES})
    add_custom_target(translations DEPENDS ${QM_FILES} SOURCES ${TS_FILES})
    add_dependencies(${PROJECT_NAME} translations)
    install(FILES ${QM_FILES} DESTINATION /usr/share/${PROJECT_NAME}/translations)
endif()

install(TARGETS ${PROJECT_NAME} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES cutefish-dock-list.conf DESTINATION ${CMAKE_INSTALL_SYSCONFDIR})
install(FILES com.wayfish.Dock.service DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/dbus-1/services)
