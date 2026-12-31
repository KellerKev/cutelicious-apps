find_package(Qt6 REQUIRED COMPONENTS Test QuickTest)

qt_add_executable(tst_updatemodel tst_updatemodel.cpp)
target_link_libraries(tst_updatemodel PRIVATE updatercore Qt6::Test)
add_test(NAME updatemodel COMMAND tst_updatemodel)

qt_add_executable(tst_ui tst_ui.cpp)
target_link_libraries(tst_ui PRIVATE cuteliciousui cuteliciousuiplugin Qt6::QuickTest)
add_test(NAME ui COMMAND tst_ui -input ${CMAKE_CURRENT_SOURCE_DIR})

# Talks to fakepackagekit.py on a private bus, never to the real PackageKit.
find_program(DBUS_RUN_SESSION dbus-run-session)
find_package(Python3 COMPONENTS Interpreter)
if(DBUS_RUN_SESSION AND Python3_FOUND)
    qt_add_executable(tst_packagekit tst_packagekit.cpp)
    target_link_libraries(tst_packagekit PRIVATE updatercore Qt6::Test)
    target_compile_definitions(tst_packagekit PRIVATE
        PYTHON="${Python3_EXECUTABLE}" FAKE="${CMAKE_CURRENT_SOURCE_DIR}/fakepackagekit.py")
    add_test(NAME packagekit COMMAND ${DBUS_RUN_SESSION} -- $<TARGET_FILE:tst_packagekit>)
endif()

foreach(scenario updates none error busy confirm installing installed installerror)
    add_test(NAME window-${scenario}
        COMMAND cutelicious-updater --demo ${scenario} --grab ${CMAKE_CURRENT_BINARY_DIR}/${scenario}.png)
    set_tests_properties(window-${scenario} PROPERTIES FAIL_REGULAR_EXPRESSION "\\.qml:[0-9]+|TypeError|ReferenceError")
endforeach()

qt_add_executable(tst_appmodel tst_appmodel.cpp)
target_link_libraries(tst_appmodel PRIVATE softwarecore Qt6::Test)
add_test(NAME appmodel COMMAND tst_appmodel)

# Talks to a pretend snapd, never to the real one.
qt_add_executable(tst_snaps tst_snaps.cpp)
target_link_libraries(tst_snaps PRIVATE softwarecore Qt6::Test)
add_test(NAME snaps COMMAND tst_snaps)

foreach(scenario list app confirm snap classic installing)
    add_test(NAME software-${scenario}
        COMMAND cutelicious-software --demo ${scenario} --grab ${CMAKE_CURRENT_BINARY_DIR}/software-${scenario}.png)
    set_tests_properties(software-${scenario} PROPERTIES FAIL_REGULAR_EXPRESSION "\\.qml:[0-9]+|TypeError|ReferenceError")
endforeach()

get_property(all_tests DIRECTORY PROPERTY TESTS)
set_tests_properties(${all_tests} PROPERTIES TIMEOUT 30
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
