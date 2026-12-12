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
