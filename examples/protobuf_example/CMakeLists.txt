add_library(wireflow_example STATIC
    src/messaging/application_message.cpp
    src/messaging/message_channel.cpp
)
target_compile_features(wireflow_example PUBLIC cxx_std_17)
target_include_directories(wireflow_example PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
wireflow_add_protobuf(wireflow_example
    PROTO_ROOT proto
    PROTOS
        proto/application_messages/example_project/application_message.proto
        proto/example_project/telemetry/sensors/reading.proto
        proto/example_project/diagnostics/health/status.proto
)

add_executable(wireflow_example_app app/main.cpp)
target_link_libraries(wireflow_example_app PRIVATE wireflow_example)

if(BUILD_TESTING)
    add_executable(wireflow_example_tests
        tests/reading_test.cpp
        tests/application_message_test.cpp
        tests/envelope_codec_test.cpp
        tests/message_channel_test.cpp
    )
    target_link_libraries(wireflow_example_tests PRIVATE
        wireflow_example
        WireFlow::WireFlow
        protobuf::libprotobuf
        GTest::gtest_main
    )
    # The interoperability tests also parse envelopes using the generated classes.
    target_include_directories(wireflow_example_tests PRIVATE
        "$<TARGET_PROPERTY:wireflow_example,INCLUDE_DIRECTORIES>"
    )
    gtest_discover_tests(wireflow_example_tests ${wireflow_gtest_discovery_options})
endif()
