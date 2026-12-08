cmake_minimum_required(VERSION 3.21)

project(AppleMusicAahaQt LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Core WebEngineCore WebEngineWidgets Widgets)

add_executable(apple-music-aaha-qt-dev
    src/ApplePage.cpp
    src/HostDiagnostics.cpp
    src/MainWindow.cpp
    src/NavigationPolicy.cpp
    src/ProfileFactory.cpp
    src/WebEngineGuard.cpp
    src/main.cpp
)
target_include_directories(apple-music-aaha-qt-dev PRIVATE src)
target_compile_features(apple-music-aaha-qt-dev PRIVATE cxx_std_20)
target_link_libraries(apple-music-aaha-qt-dev PRIVATE Qt6::WebEngineWidgets)
set_target_properties(apple-music-aaha-qt-dev PROPERTIES AUTOMOC ON)

install(TARGETS apple-music-aaha-qt-dev RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/com.adamandhisagents.applemusic.qtdev.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Network Test)

    add_executable(NavigationPolicyTest
        src/NavigationPolicy.cpp
        tests/NavigationPolicyTest.cpp
    )
    target_include_directories(NavigationPolicyTest PRIVATE src)
    target_compile_features(NavigationPolicyTest PRIVATE cxx_std_17)
    target_link_libraries(NavigationPolicyTest PRIVATE Qt6::Core Qt6::Test)
    set_target_properties(NavigationPolicyTest PROPERTIES AUTOMOC ON)

    add_test(NAME NavigationPolicyTest COMMAND NavigationPolicyTest)

    add_executable(ProfileFactoryTest
        src/ProfileFactory.cpp
        tests/ProfileFactoryTest.cpp
    )
    target_include_directories(ProfileFactoryTest PRIVATE src)
    target_compile_features(ProfileFactoryTest PRIVATE cxx_std_17)
    target_link_libraries(ProfileFactoryTest PRIVATE Qt6::Core Qt6::Test Qt6::WebEngineCore Qt6::Widgets)
    set_target_properties(ProfileFactoryTest PROPERTIES AUTOMOC ON)

    add_test(NAME ProfileFactoryTest COMMAND ProfileFactoryTest)
    set_tests_properties(ProfileFactoryTest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(ApplePageTest
        src/ApplePage.cpp
        src/MainWindow.cpp
        src/NavigationPolicy.cpp
        tests/ApplePageTest.cpp
    )
    target_include_directories(ApplePageTest PRIVATE src)
    target_compile_features(ApplePageTest PRIVATE cxx_std_20)
    target_link_libraries(ApplePageTest PRIVATE Qt6::Test Qt6::WebEngineWidgets)
    set_target_properties(ApplePageTest PROPERTIES AUTOMOC ON)

    add_test(NAME ApplePageTest COMMAND ApplePageTest)
    set_tests_properties(ApplePageTest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(HostDiagnosticsTest
        src/HostDiagnostics.cpp
        tests/HostDiagnosticsTest.cpp
    )
    target_include_directories(HostDiagnosticsTest PRIVATE src)
    target_compile_features(HostDiagnosticsTest PRIVATE cxx_std_20)
    target_link_libraries(HostDiagnosticsTest PRIVATE Qt6::Core Qt6::Network Qt6::Test Qt6::WebEngineCore Qt6::Widgets)
    set_target_properties(HostDiagnosticsTest PROPERTIES AUTOMOC ON)

    add_test(NAME HostDiagnosticsTest COMMAND HostDiagnosticsTest)
    set_tests_properties(HostDiagnosticsTest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    add_executable(WebEngineGuardTest
        src/WebEngineGuard.cpp
        tests/WebEngineGuardTest.cpp
    )
    target_include_directories(WebEngineGuardTest PRIVATE src)
    target_compile_features(WebEngineGuardTest PRIVATE cxx_std_17)
    target_link_libraries(WebEngineGuardTest PRIVATE Qt6::Core Qt6::Test)
    set_target_properties(WebEngineGuardTest PROPERTIES AUTOMOC ON)

    add_test(NAME WebEngineGuardTest COMMAND WebEngineGuardTest)

    add_test(NAME DesktopIdentityTest
        COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/DesktopIdentityTest.sh
                $<TARGET_FILE:apple-music-aaha-qt-dev>)

    find_program(STRACE_EXECUTABLE strace)
    if(STRACE_EXECUTABLE)
        add_test(NAME WebEngineGuardSmokeTest
            COMMAND bash ${CMAKE_CURRENT_SOURCE_DIR}/tests/WebEngineGuardSmokeTest.sh
                    $<TARGET_FILE:apple-music-aaha-qt-dev> ${STRACE_EXECUTABLE})
    else()
        message(WARNING "Install strace to run the WebEngine CDM guard process test")
    endif()
endif()
