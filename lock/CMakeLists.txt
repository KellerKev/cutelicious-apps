# Cutelicious lock screen: a background for xsecurelock, and the script that starts it.
qt_add_executable(cutelicious-lock-background main.cpp)
set_target_properties(cutelicious-lock-background PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
target_link_libraries(cutelicious-lock-background PRIVATE Qt6::Gui)

qt_add_executable(cutelicious-lock-inhibitor inhibitor.cpp)
set_target_properties(cutelicious-lock-inhibitor PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
target_link_libraries(cutelicious-lock-inhibitor PRIVATE Qt6::DBus)

install(TARGETS cutelicious-lock-background cutelicious-lock-inhibitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(PROGRAMS cutelicious-lock DESTINATION ${CMAKE_INSTALL_BINDIR})
