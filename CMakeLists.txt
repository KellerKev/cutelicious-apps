cmake_minimum_required(VERSION 3.25)
project(cutelicious-apps VERSION 0.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
add_compile_options(-Wall -Wextra -Wpedantic)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core DBus Gui Network Qml Quick LinguistTools)
find_package(packagekitqt6 REQUIRED)
qt_standard_project_setup(REQUIRES 6.8 I18N_TRANSLATED_LANGUAGES de nl)

add_subdirectory(ui)

# Changing packages, shared by the apps.
qt_add_library(packagejobs STATIC
    src/packagejobs.h
    src/packagekitjobs.h src/packagekitjobs.cpp)
target_include_directories(packagejobs PUBLIC src)
target_link_libraries(packagejobs PUBLIC Qt6::Core PK::packagekitqt6)

# Everything except main(), so the tests can link it.
qt_add_library(updatercore STATIC
    src/updatesource.h
    src/demosource.h src/demosource.cpp
    src/packagekitsource.h src/packagekitsource.cpp
    src/updatemodel.h src/updatemodel.cpp)
target_include_directories(updatercore PUBLIC src)
target_link_libraries(updatercore PUBLIC packagejobs)

qt_add_executable(cutelicious-updater src/main.cpp)
qt_add_qml_module(cutelicious-updater
    URI Cutelicious.Updater
    QML_FILES app/Main.qml app/UpdateRow.qml)
target_compile_definitions(cutelicious-updater PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(cutelicious-updater PRIVATE updatercore Qt6::Quick cuteliciousui cuteliciousuiplugin)
qt_add_translations(TARGETS cutelicious-updater
    SOURCE_TARGETS cutelicious-updater updatercore
    TS_FILE_BASE cutelicious-updater
    TS_FILE_DIR i18n)

include(GNUInstallDirs)
install(TARGETS cutelicious-updater RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/cutelicious-updater.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

add_subdirectory(software)
add_subdirectory(lock)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
