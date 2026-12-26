# Cutelicious.Ui: the shared components described in DESIGN.md.
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(cuteliciousui STATIC)
qt_add_qml_module(cuteliciousui
    URI Cutelicious.Ui
    VERSION 1.0
    SOURCES colorscheme.h colorscheme.cpp
    QML_FILES Theme.qml BusyDots.qml Button.qml NavItem.qml ProgressBar.qml ScrollBar.qml TextField.qml
    RESOURCES icons/ok.svg icons/update.svg icons/error.svg)
target_include_directories(cuteliciousui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(cuteliciousui PUBLIC Qt6::Quick Qt6::DBus)
