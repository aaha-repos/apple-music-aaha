cmake_minimum_required(VERSION 3.21)

project(AppleMusicAahaQt LANGUAGES CXX)

include(CTest)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Core Test WebEngineCore Widgets)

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
endif()
