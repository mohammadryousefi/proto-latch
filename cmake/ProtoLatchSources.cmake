include_guard(GLOBAL)

# Generate C++ Protobuf sources for an existing target. PROTOS, PROTO_ROOT,
# and IMPORT_DIRS resolve relative to the calling source directory. Generated
# paths follow PROTO_ROOT, and DEPENDS tracks additional imported schemas.
function(protolatch_add_protobuf target)
    cmake_parse_arguments(PARSE_ARGV 1 inputs "" "PROTO_ROOT"
        "PROTOS;IMPORT_DIRS;DEPENDS"
    )
    if(inputs_UNPARSED_ARGUMENTS OR inputs_KEYWORDS_MISSING_VALUES OR NOT inputs_PROTOS)
        message(FATAL_ERROR
            "Expected protolatch_add_protobuf(target PROTOS files... "
            "[PROTO_ROOT directory] [IMPORT_DIRS directories...] [DEPENDS files...])"
        )
    endif()
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "Create the target '${target}' before adding protobuf sources")
    endif()

    if(NOT TARGET protobuf::libprotobuf AND NOT TARGET protobuf::protoc)
        find_package(Protobuf CONFIG QUIET)
    endif()
    if(NOT TARGET protobuf::libprotobuf OR NOT TARGET protobuf::protoc)
        find_package(Protobuf REQUIRED MODULE)
    endif()
    if(NOT TARGET protobuf::libprotobuf OR NOT TARGET protobuf::protoc)
        message(FATAL_ERROR "Protobuf generation requires protobuf::libprotobuf and protobuf::protoc")
    endif()

    if(NOT DEFINED inputs_PROTO_ROOT)
        set(inputs_PROTO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    get_filename_component(proto_root "${inputs_PROTO_ROOT}" ABSOLUTE
        BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REGEX REPLACE "/+$" "" proto_root_prefix "${proto_root}")
    string(APPEND proto_root_prefix "/")
    set(import_options "--proto_path=${proto_root}")
    foreach(import_dir IN LISTS inputs_IMPORT_DIRS)
        get_filename_component(import_dir "${import_dir}" ABSOLUTE
            BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        list(APPEND import_options "--proto_path=${import_dir}")
    endforeach()

    set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/protolatch/${target}")
    set(proto_files)
    set(generated_sources)
    foreach(proto IN LISTS inputs_PROTOS)
        get_filename_component(proto "${proto}" ABSOLUTE
            BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        string(FIND "${proto}" "${proto_root_prefix}" prefix_position)
        if(NOT prefix_position EQUAL 0 OR NOT proto MATCHES "[.]proto$")
            message(FATAL_ERROR "Schema '${proto}' must be a .proto file inside '${proto_root}'")
        endif()

        file(RELATIVE_PATH relative_proto "${proto_root}" "${proto}")
        string(REGEX REPLACE "[.]proto$" "" stem "${relative_proto}")
        list(APPEND proto_files "${proto}")
        list(APPEND generated_sources
            "${generated_dir}/${stem}.pb.cc"
            "${generated_dir}/${stem}.pb.h"
        )
    endforeach()
    list(REMOVE_DUPLICATES proto_files)
    list(REMOVE_DUPLICATES generated_sources)

    add_custom_command(
        OUTPUT ${generated_sources}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated_dir}"
        COMMAND "$<TARGET_FILE:protobuf::protoc>"
            ${import_options} "--cpp_out=${generated_dir}" ${proto_files}
        DEPENDS ${proto_files} ${inputs_DEPENDS} protobuf::protoc
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating C++ protobuf bindings for ${target}"
        VERBATIM
    )

    target_sources("${target}" PRIVATE ${generated_sources})
    target_include_directories("${target}" PRIVATE "${generated_dir}")
    target_link_libraries("${target}" PRIVATE ProtoLatch::ProtoLatch protobuf::libprotobuf)
endfunction()

# Add the application's codec specialization source files to an existing target.
function(protolatch_add_codecs target)
    cmake_parse_arguments(PARSE_ARGV 1 inputs "" "" "SOURCES")
    if(inputs_UNPARSED_ARGUMENTS OR inputs_KEYWORDS_MISSING_VALUES OR NOT inputs_SOURCES)
        message(FATAL_ERROR "Expected protolatch_add_codecs(target SOURCES files...)")
    endif()
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "Create the target '${target}' before adding codec sources")
    endif()

    target_sources("${target}" PRIVATE ${inputs_SOURCES})
    target_link_libraries("${target}" PRIVATE ProtoLatch::ProtoLatch)
endfunction()
