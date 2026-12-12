add_library(protobuf_templates_example STATIC src/reading.cpp)
target_include_directories(protobuf_templates_example PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
protobuf_templates_add_protos(protobuf_templates_example
    PROTO_ROOT proto
    PROTOS proto/example/reading.proto
)

if(BUILD_TESTING)
    add_executable(protobuf_templates_example_tests tests/reading_test.cpp)
    target_link_libraries(protobuf_templates_example_tests PRIVATE
        protobuf_templates_example
        protobuf::libprotobuf
        GTest::gtest_main
    )
    target_include_directories(protobuf_templates_example_tests PRIVATE
        "$<TARGET_PROPERTY:protobuf_templates_example,INCLUDE_DIRECTORIES>"
    )
    gtest_discover_tests(protobuf_templates_example_tests DISCOVERY_MODE PRE_TEST)
endif()
