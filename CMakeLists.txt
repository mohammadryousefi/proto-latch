cmake_minimum_required(VERSION 3.21)
project(WireFlow VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(WireFlow INTERFACE)
add_library(WireFlow::WireFlow ALIAS WireFlow)
target_compile_features(WireFlow INTERFACE cxx_std_17)
target_include_directories(WireFlow INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/WireFlowSources.cmake")

if(PROJECT_IS_TOP_LEVEL)
    add_executable(wireflow_check checks/standalone.cpp)
    target_link_libraries(wireflow_check PRIVATE WireFlow::WireFlow)

    include(CTest)
    if(BUILD_TESTING)
        find_package(GTest CONFIG QUIET)
        if(NOT TARGET GTest::gtest_main)
            include(FetchContent)
            if(POLICY CMP0135)
                cmake_policy(SET CMP0135 NEW)
            endif()
            set(BUILD_GMOCK OFF)
            set(INSTALL_GTEST OFF)
            set(gtest_force_shared_crt ON)
            FetchContent_Declare(googletest
                URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.17.0
                URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
                TLS_VERIFY TRUE
            )
            FetchContent_MakeAvailable(googletest)
        endif()

        include(GoogleTest)
        add_executable(wireflow_tests tests/base_library.cpp)
        target_link_libraries(wireflow_tests PRIVATE
            WireFlow::WireFlow
            GTest::gtest_main
        )
        gtest_discover_tests(wireflow_tests DISCOVERY_MODE PRE_TEST)
    endif()

    option(WIREFLOW_BUILD_EXAMPLE "Build the example library with Protobuf" OFF)
    if(WIREFLOW_BUILD_EXAMPLE)
        add_subdirectory(examples/protobuf_example)
    endif()
endif()

set(package_install_dir "${CMAKE_INSTALL_LIBDIR}/cmake/WireFlow")
configure_package_config_file(
    cmake/WireFlowConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/WireFlowConfig.cmake"
    INSTALL_DESTINATION "${package_install_dir}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/WireFlowConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
    ARCH_INDEPENDENT
)

install(TARGETS WireFlow EXPORT WireFlowTargets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT WireFlowTargets
    NAMESPACE WireFlow::
    DESTINATION "${package_install_dir}"
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/WireFlowConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/WireFlowConfigVersion.cmake"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/WireFlowSources.cmake"
    DESTINATION "${package_install_dir}"
)
