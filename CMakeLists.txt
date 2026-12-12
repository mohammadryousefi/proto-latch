cmake_minimum_required(VERSION 3.21)
project(ProtobufTemplates VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(ProtobufTemplates INTERFACE)
add_library(ProtobufTemplates::ProtobufTemplates ALIAS ProtobufTemplates)
target_compile_features(ProtobufTemplates INTERFACE cxx_std_17)
target_include_directories(ProtobufTemplates INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProtobufTemplatesSources.cmake")

if(PROJECT_IS_TOP_LEVEL)
    add_executable(protobuf_templates_check checks/standalone.cpp)
    target_link_libraries(protobuf_templates_check PRIVATE ProtobufTemplates::ProtobufTemplates)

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
        add_executable(protobuf_templates_tests tests/base_library.cpp)
        target_link_libraries(protobuf_templates_tests PRIVATE
            ProtobufTemplates::ProtobufTemplates
            GTest::gtest_main
        )
        gtest_discover_tests(protobuf_templates_tests DISCOVERY_MODE PRE_TEST)
    endif()

    option(PROTOBUF_TEMPLATES_BUILD_EXAMPLE "Build the example library with Protobuf" OFF)
    if(PROTOBUF_TEMPLATES_BUILD_EXAMPLE)
        add_subdirectory(examples/protobuf_example)
    endif()
endif()

set(package_install_dir "${CMAKE_INSTALL_LIBDIR}/cmake/ProtobufTemplates")
configure_package_config_file(
    cmake/ProtobufTemplatesConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/ProtobufTemplatesConfig.cmake"
    INSTALL_DESTINATION "${package_install_dir}"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/ProtobufTemplatesConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
    ARCH_INDEPENDENT
)

install(TARGETS ProtobufTemplates EXPORT ProtobufTemplatesTargets)
install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(EXPORT ProtobufTemplatesTargets
    NAMESPACE ProtobufTemplates::
    DESTINATION "${package_install_dir}"
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/ProtobufTemplatesConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/ProtobufTemplatesConfigVersion.cmake"
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ProtobufTemplatesSources.cmake"
    DESTINATION "${package_install_dir}"
)
