cmake_minimum_required(VERSION 3.16...3.21)
project(ProtoLatch VERSION 0.1.1 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(ProtoLatch INTERFACE)
add_library(ProtoLatch::ProtoLatch ALIAS ProtoLatch)
target_compile_features(ProtoLatch INTERFACE cxx_std_17)
target_include_directories(ProtoLatch INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProtoLatchSources.cmake")

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    add_executable(protolatch_check checks/standalone.cpp)
    target_link_libraries(protolatch_check PRIVATE ProtoLatch::ProtoLatch)

    include(CTest)
    if(BUILD_TESTING)
        set(protolatch_gtest_discovery_options)
        if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.18)
            set(protolatch_gtest_discovery_options DISCOVERY_MODE PRE_TEST)
        endif()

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
        add_executable(protolatch_tests tests/base_library.cpp)
        target_link_libraries(protolatch_tests PRIVATE
            ProtoLatch::ProtoLatch
            GTest::gtest_main
        )
        gtest_discover_tests(protolatch_tests ${protolatch_gtest_discovery_options})
    endif()

    option(PROTOLATCH_BUILD_EXAMPLE "Build the example library with Protobuf" OFF)
    if(PROTOLATCH_BUILD_EXAMPLE)
        add_subdirectory(examples/protobuf_example)
    endif()
endif()

set(package_install_dir "${CMAKE_INSTALL_LIBDIR}/cmake/ProtoLatch")
configure_package_config_file(
    cmake/ProtoLatchConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/ProtoLatchConfig.cmake"
    INSTALL_DESTINATION "${package_install_dir}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/ProtoLatchConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
    ARCH_INDEPENDENT
)

install(TARGETS ProtoLatch EXPORT ProtoLatchTargets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT ProtoLatchTargets
    NAMESPACE ProtoLatch::
    DESTINATION "${package_install_dir}"
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/ProtoLatchConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/ProtoLatchConfigVersion.cmake"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProtoLatchSources.cmake"
    DESTINATION "${package_install_dir}"
)
