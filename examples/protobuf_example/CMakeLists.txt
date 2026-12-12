add_library(protobuf_templates_example STATIC
    src/messaging/application_message.cpp
    src/messaging/message_channel.cpp
)
target_compile_features(protobuf_templates_example PUBLIC cxx_std_17)
target_include_directories(protobuf_templates_example PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
protobuf_templates_add_protos(protobuf_templates_example
    PROTO_ROOT proto
    PROTOS
        proto/application_messages/example_project/application_message.proto
        proto/example_project/telemetry/sensors/reading.proto
        proto/example_project/diagnostics/health/status.proto
)

add_executable(protobuf_templates_example_app app/main.cpp)
target_link_libraries(protobuf_templates_example_app PRIVATE protobuf_templates_example)

if(BUILD_TESTING)
    add_executable(protobuf_templates_example_tests
        tests/reading_test.cpp
        tests/application_message_test.cpp
        tests/message_channel_test.cpp
    )
    target_link_libraries(protobuf_templates_example_tests PRIVATE
        protobuf_templates_example
        protobuf::libprotobuf
        GTest::gtest_main
    )
    # The interoperability tests also parse envelopes using the generated classes.
    target_include_directories(protobuf_templates_example_tests PRIVATE
        "$<TARGET_PROPERTY:protobuf_templates_example,INCLUDE_DIRECTORIES>"
    )
    gtest_discover_tests(protobuf_templates_example_tests DISCOVERY_MODE PRE_TEST)
endif()
