# Cutelicious Software: finds, installs and removes apps.
find_package(AppStreamQt 1.0 REQUIRED)

# Everything except main(), so the tests can link it.
qt_add_library(softwarecore STATIC
    catalog.h
    appstreamcatalog.h appstreamcatalog.cpp
    snapd.h snapd.cpp
    snapsource.h
    snapstore.h snapstore.cpp
    snapjobs.h snapjobs.cpp
    demo.h demo.cpp
    appmodel.h appmodel.cpp)
target_include_directories(softwarecore PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(softwarecore PUBLIC packagejobs Qt6::Network PRIVATE AppStreamQt)

qt_add_executable(cutelicious-software main.cpp)
set_target_properties(cutelicious-software PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
qt_add_qml_module(cutelicious-software
    URI Cutelicious.Software
    QML_FILES Main.qml AppIcon.qml AppRow.qml AppPage.qml ConfirmPage.qml JobBar.qml)
target_compile_definitions(cutelicious-software PRIVATE APP_VERSION="${PROJECT_VERSION}")
target_link_libraries(cutelicious-software PRIVATE softwarecore Qt6::Quick cuteliciousui cuteliciousuiplugin)
qt_add_translations(TARGETS cutelicious-software
    SOURCE_TARGETS cutelicious-software softwarecore
    TS_FILE_BASE cutelicious-software
    TS_FILE_DIR ${CMAKE_SOURCE_DIR}/i18n
    LUPDATE_TARGET update_software_translations)

install(TARGETS cutelicious-software RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_SOURCE_DIR}/data/cutelicious-software.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
