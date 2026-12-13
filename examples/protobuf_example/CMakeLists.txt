add_library(protolatch_example STATIC
    src/messaging/application_message.cpp
    src/messaging/message_channel.cpp
)
target_compile_features(protolatch_example PUBLIC cxx_std_17)
target_include_directories(protolatch_example PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
set(example_proto_root "${CMAKE_CURRENT_SOURCE_DIR}/proto")
set(example_proto_files
    application_messages/example_project/application_message.proto
    example_project/telemetry/sensors/reading.proto
    example_project/diagnostics/health/status.proto
)
foreach(proto IN LISTS example_proto_files)
    list(APPEND example_proto_sources "${example_proto_root}/${proto}")
endforeach()
protolatch_add_protobuf(protolatch_example
    PROTO_ROOT "${example_proto_root}"
    PROTOS ${example_proto_sources}
)

add_executable(protolatch_example_app app/main.cpp)
target_link_libraries(protolatch_example_app PRIVATE protolatch_example)

if(BUILD_TESTING)
    add_executable(protolatch_example_tests
        tests/reading_test.cpp
        tests/application_message_test.cpp
        tests/envelope_codec_test.cpp
        tests/message_channel_test.cpp
    )
    target_link_libraries(protolatch_example_tests PRIVATE
        protolatch_example
        ProtoLatch::ProtoLatch
        protobuf::libprotobuf
        GTest::gtest_main
    )
    # The interoperability tests also parse envelopes using the generated classes.
    target_include_directories(protolatch_example_tests PRIVATE
        "$<TARGET_PROPERTY:protolatch_example,INCLUDE_DIRECTORIES>"
    )
    gtest_discover_tests(protolatch_example_tests ${protolatch_gtest_discovery_options})

    option(PROTOLATCH_BUILD_CROSS_LANGUAGE_TEST "Build the C++ and Python Protobuf round-trip test" OFF)
    if(PROTOLATCH_BUILD_CROSS_LANGUAGE_TEST)
        find_package(Python3 3.7 REQUIRED COMPONENTS Interpreter)
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" -c "import google.protobuf"
            RESULT_VARIABLE python_protobuf_status
            ERROR_VARIABLE python_protobuf_error
        )
        if(NOT python_protobuf_status STREQUAL "0")
            message(FATAL_ERROR
                "The cross-language test requires Protobuf in ${Python3_EXECUTABLE}.\n"
                "${python_protobuf_error}")
        endif()

        set(python_proto_dir "${CMAKE_CURRENT_BINARY_DIR}/python-protos")
        foreach(proto IN LISTS example_proto_files)
            string(REGEX REPLACE "[.]proto$" "_pb2.py" module "${proto}")
            list(APPEND python_proto_modules "${python_proto_dir}/${module}")
        endforeach()
        add_custom_command(
            OUTPUT ${python_proto_modules}
            COMMAND "${CMAKE_COMMAND}" -E make_directory "${python_proto_dir}"
            COMMAND "$<TARGET_FILE:protobuf::protoc>"
                "--proto_path=${example_proto_root}" "--python_out=${python_proto_dir}"
                ${example_proto_sources}
            DEPENDS protobuf::protoc ${example_proto_sources}
            COMMENT "Generating Python bindings for the Protobuf round-trip test"
            VERBATIM
        )
        add_custom_target(protolatch_example_python_protos DEPENDS ${python_proto_modules})

        add_executable(protolatch_example_wire_exchange tests/wire_exchange.cpp)
        target_link_libraries(protolatch_example_wire_exchange PRIVATE protolatch_example)
        add_dependencies(protolatch_example_wire_exchange protolatch_example_python_protos)

        set(python_path_separator ":")
        if(WIN32)
            set(python_path_separator ";")
        endif()
        set(python_path "${python_proto_dir}${python_path_separator}${PROJECT_SOURCE_DIR}/python/src")
        if(NOT "$ENV{PYTHONPATH}" STREQUAL "")
            string(APPEND python_path "${python_path_separator}$ENV{PYTHONPATH}")
        endif()
        add_test(NAME ProtobufInterop.CppPythonRoundTrip
            COMMAND "${CMAKE_COMMAND}" -E env
                "PYTHONPATH=${python_path}"
                "PROTOLATCH_CPP_EXCHANGE=$<TARGET_FILE:protolatch_example_wire_exchange>"
                "${Python3_EXECUTABLE}" -m unittest discover
                -s "${CMAKE_CURRENT_SOURCE_DIR}/python" -p test_wire_exchange.py
        )
    endif()
endif()
