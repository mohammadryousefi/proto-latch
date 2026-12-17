include_guard(GLOBAL)

# Generate bindings from one schema tree. CXX is the default and requires an
# existing compiled target. For PYTHON-only generation, a missing target is
# created as a custom target. PROTOS, PROTO_ROOT and IMPORT_DIRS are relative
# to the calling source directory; DEPENDS tracks extra imported schemas.
# Python outputs are importable from <binary>/protolatch/<target>/python.
# PYTHON_WHEEL adds a wheel in dist/; it requires Python, pip and a wheel-capable
# setuptools (>=40.8) in the selected Python environment. No project metadata
# file is required from the caller.
function(protolatch_add_protobuf target)
    cmake_parse_arguments(PARSE_ARGV 1 inputs "PYTHON_WHEEL"
            "PROTO_ROOT;VERSION;PYTHON_PROTOC;PYTHON_PROTOBUF_REQUIREMENT"
            "PROTOS;IMPORT_DIRS;DEPENDS;LANGUAGES"
    )
    if(inputs_UNPARSED_ARGUMENTS OR inputs_KEYWORDS_MISSING_VALUES OR NOT inputs_PROTOS)
        message(FATAL_ERROR
                "Expected protolatch_add_protobuf(target PROTOS files... "
                "[PROTO_ROOT directory] [IMPORT_DIRS directories...] [DEPENDS files...] "
                "[LANGUAGES CXX PYTHON] [VERSION x.y.z] [PYTHON_WHEEL] "
                "[PYTHON_PROTOC executable] [PYTHON_PROTOBUF_REQUIREMENT requirement])")
    endif()
    if(NOT inputs_LANGUAGES)
        set(inputs_LANGUAGES CXX)
    endif()
    list(REMOVE_DUPLICATES inputs_LANGUAGES)
    foreach(language IN LISTS inputs_LANGUAGES)
        if(NOT language STREQUAL "CXX" AND NOT language STREQUAL "PYTHON")
            message(FATAL_ERROR "Unsupported ProtoLatch language '${language}'; use CXX or PYTHON")
        endif()
    endforeach()
    if(NOT "PYTHON" IN_LIST inputs_LANGUAGES AND
    (inputs_PYTHON_WHEEL OR DEFINED inputs_PYTHON_PROTOC OR DEFINED inputs_PYTHON_PROTOBUF_REQUIREMENT))
        message(FATAL_ERROR "Python options require LANGUAGES PYTHON (or CXX PYTHON)")
    endif()
    if(DEFINED inputs_PYTHON_PROTOBUF_REQUIREMENT AND NOT inputs_PYTHON_WHEEL)
        message(FATAL_ERROR "PYTHON_PROTOBUF_REQUIREMENT requires PYTHON_WHEEL")
    endif()
    if(NOT DEFINED inputs_VERSION)
        set(inputs_VERSION "0.0.0")
    endif()
    if(NOT inputs_VERSION MATCHES "^(0|[1-9][0-9]*)[.](0|[1-9][0-9]*)[.](0|[1-9][0-9]*)$")
        message(FATAL_ERROR "ProtoLatch VERSION must be a numeric x.y.z version")
    endif()

    if("CXX" IN_LIST inputs_LANGUAGES)
        if(NOT TARGET "${target}")
            message(FATAL_ERROR "Create the target '${target}' before adding C++ protobuf sources")
        endif()
        get_target_property(target_type "${target}" TYPE)
        get_target_property(target_imported "${target}" IMPORTED)
        get_target_property(target_alias "${target}" ALIASED_TARGET)
        if(target_imported OR target_alias OR NOT target_type MATCHES "^(STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY|OBJECT_LIBRARY|EXECUTABLE)$")
            message(FATAL_ERROR "C++ protobuf generation requires an existing non-imported compiled target")
        endif()
        if(NOT TARGET protobuf::libprotobuf AND NOT TARGET protobuf::protoc)
            find_package(Protobuf CONFIG QUIET)
        endif()
        if(NOT TARGET protobuf::libprotobuf OR NOT TARGET protobuf::protoc)
            find_package(Protobuf REQUIRED MODULE)
        endif()
        if(NOT TARGET protobuf::libprotobuf OR NOT TARGET protobuf::protoc)
            message(FATAL_ERROR "C++ protobuf generation requires protobuf::libprotobuf and protobuf::protoc")
        endif()
    elseif(NOT TARGET "${target}")
        add_custom_target("${target}" ALL)
    endif()

    get_target_property(already_registered "${target}" PROTOLATCH_PROTOBUF_REGISTERED)
    if(already_registered)
        message(FATAL_ERROR "Call protolatch_add_protobuf only once for '${target}'; combine its PROTOS and LANGUAGES")
    endif()
    set_property(TARGET "${target}" PROPERTY PROTOLATCH_PROTOBUF_REGISTERED TRUE)

    if(NOT DEFINED inputs_PROTO_ROOT)
        set(inputs_PROTO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")
    endif()
    get_filename_component(proto_root "${inputs_PROTO_ROOT}" ABSOLUTE
            BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    set(import_options "--proto_path=${proto_root}")
    foreach(import_dir IN LISTS inputs_IMPORT_DIRS)
        get_filename_component(import_dir "${import_dir}" ABSOLUTE
                BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        list(APPEND import_options "--proto_path=${import_dir}")
    endforeach()

    set(generated_dir "${CMAKE_CURRENT_BINARY_DIR}/protolatch/${target}")
    set(python_dir "${generated_dir}/python")
    set(proto_files)
    set(generated_sources)
    set(python_sources)
    foreach(proto IN LISTS inputs_PROTOS)
        if(proto MATCHES ";")
            message(FATAL_ERROR "Pass PROTOS as individual paths (PROTOS \${PROTO_FILES}, not a quoted list)")
        endif()
        get_filename_component(proto "${proto}" ABSOLUTE
                BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
        file(RELATIVE_PATH relative_proto "${proto_root}" "${proto}")
        if(relative_proto MATCHES "^([.][.](/|$))" OR IS_ABSOLUTE "${relative_proto}" OR NOT proto MATCHES "[.]proto$")
            message(FATAL_ERROR "Schema '${proto}' must be a .proto file inside '${proto_root}'")
        endif()
        string(REGEX REPLACE "[.]proto$" "" stem "${relative_proto}")
        # Python generation and wheel staging recreate their own directories.
        # Do not allow those directories to overlap existing C++ outputs.
        if("CXX" IN_LIST inputs_LANGUAGES AND "PYTHON" IN_LIST inputs_LANGUAGES)
            if(stem MATCHES "^python/" OR
            (inputs_PYTHON_WHEEL AND stem MATCHES "^wheel-stage/"))
                message(FATAL_ERROR "Schema '${relative_proto}' overlaps a reserved Python output directory")
            endif()
        endif()
        list(APPEND proto_files "${proto}")
        list(APPEND generated_sources
                "${generated_dir}/${stem}.pb.cc"
                "${generated_dir}/${stem}.pb.h")
        if("PYTHON" IN_LIST inputs_LANGUAGES)
            # protoc maps hyphens to underscores in generated Python filenames.
            string(REPLACE "-" "_" python_stem "${stem}")
            list(APPEND python_sources "${python_dir}/${python_stem}_pb2.py")
        endif()
    endforeach()
    list(REMOVE_DUPLICATES proto_files)
    list(REMOVE_DUPLICATES generated_sources)
    if("PYTHON" IN_LIST inputs_LANGUAGES)
        list(REMOVE_DUPLICATES python_sources)
        list(LENGTH proto_files proto_count)
        list(LENGTH python_sources python_count)
        if(NOT proto_count EQUAL python_count)
            message(FATAL_ERROR "Multiple schemas map to the same Python output path")
        endif()
    endif()

    # Re-run generation when the schema set or import search paths change,
    # including removals. file(GENERATE) only changes the timestamp on changes.
    set(manifest "${generated_dir}/schema-manifest.txt")
    file(GENERATE OUTPUT "${manifest}" CONTENT "${proto_files}\n${import_options}\n${inputs_DEPENDS}\n")

    if("CXX" IN_LIST inputs_LANGUAGES)
        add_custom_command(
                OUTPUT ${generated_sources}
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${generated_dir}"
                COMMAND "$<TARGET_FILE:protobuf::protoc>"
                ${import_options} "--cpp_out=${generated_dir}" ${proto_files}
                DEPENDS ${proto_files} ${inputs_DEPENDS} "${manifest}" protobuf::protoc
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                COMMENT "Generating C++ protobuf bindings for ${target}"
                VERBATIM
        )
        target_sources("${target}" PRIVATE ${generated_sources})
        target_include_directories("${target}" PRIVATE "${generated_dir}")
        # Preserve the existing C++ helper's private usage requirements.
        target_link_libraries("${target}" PRIVATE ProtoLatch::ProtoLatch protobuf::libprotobuf)

        # 0.0.0 is the unspecified-version sentinel. Keep the original C++
        # artifact name unless an explicit nonzero version was requested.
        if(NOT inputs_VERSION STREQUAL "0.0.0")
            if(target_type STREQUAL "STATIC_LIBRARY")
                get_target_property(archive_name "${target}" OUTPUT_NAME)
                if(NOT archive_name)
                    set(archive_name "${target}")
                endif()
                set_target_properties("${target}" PROPERTIES
                        VERSION "${inputs_VERSION}"
                        OUTPUT_NAME "${archive_name}-${inputs_VERSION}")
            elseif(target_type STREQUAL "SHARED_LIBRARY" OR target_type STREQUAL "MODULE_LIBRARY" OR target_type STREQUAL "EXECUTABLE")
                set_target_properties("${target}" PROPERTIES VERSION "${inputs_VERSION}")
            endif()
        endif()
    endif()

    if("PYTHON" IN_LIST inputs_LANGUAGES)
        if(DEFINED inputs_PYTHON_PROTOC)
            # An explicit executable path (relative paths use the caller's source dir).
            get_filename_component(python_protoc "${inputs_PYTHON_PROTOC}" ABSOLUTE
                    BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
            if(NOT EXISTS "${python_protoc}" OR IS_DIRECTORY "${python_protoc}")
                message(FATAL_ERROR "PYTHON_PROTOC is not an executable file: '${python_protoc}'")
            endif()
            set(python_protoc_dep "${python_protoc}")
        elseif(TARGET protobuf::protoc)
            set(python_protoc "$<TARGET_FILE:protobuf::protoc>")
            set(python_protoc_dep protobuf::protoc)
        else()
            find_program(protolatch_python_protoc NAMES protoc)
            if(NOT protolatch_python_protoc)
                message(FATAL_ERROR "Python protobuf generation requires protoc; set PYTHON_PROTOC")
            endif()
            set(python_protoc "${protolatch_python_protoc}")
            set(python_protoc_dep "${protolatch_python_protoc}")
        endif()
        # A change of compiler must also trigger regeneration on Make generators.
        set(python_manifest "${generated_dir}/python-compiler-$<CONFIG>.txt")
        file(GENERATE OUTPUT "${python_manifest}" CONTENT "${python_protoc}\n")

        set(python_target "${target}_python")
        if(TARGET "${python_target}")
            message(FATAL_ERROR "Target '${python_target}' already exists")
        endif()
        add_custom_command(
                OUTPUT ${python_sources}
                COMMAND "${CMAKE_COMMAND}" -E remove_directory "${python_dir}"
                COMMAND "${CMAKE_COMMAND}" -E make_directory "${python_dir}"
                COMMAND "${python_protoc}"
                ${import_options} "--python_out=${python_dir}" ${proto_files}
                DEPENDS ${proto_files} ${inputs_DEPENDS} "${manifest}" "${python_manifest}" ${python_protoc_dep}
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
                COMMENT "Generating Python protobuf bindings for ${target}"
                VERBATIM
        )
        add_custom_target("${python_target}" DEPENDS ${python_sources})
        add_dependencies("${target}" "${python_target}")
        set_property(TARGET "${target}" PROPERTY PROTOLATCH_PYTHON_DIR "${python_dir}")

        if(inputs_PYTHON_WHEEL)
            find_package(Python3 REQUIRED COMPONENTS Interpreter)
            if(NOT target MATCHES "^[A-Za-z0-9]([A-Za-z0-9_.-]*[A-Za-z0-9])?$")
                message(FATAL_ERROR "Target '${target}' is not a valid Python distribution name")
            endif()
            string(TOLOWER "${target}" distribution_name)
            string(REGEX REPLACE "[-_.]+" "-" distribution_name "${distribution_name}")
            set(wheel_dir "${generated_dir}/dist")
            set(wheel_target "${target}_python_wheel")
            if(TARGET "${wheel_target}")
                message(FATAL_ERROR "Target '${wheel_target}' already exists")
            endif()

            # Embed the packaging script so the installed helper is self-contained.
            # Stage a copy rather than writing packaging files into the import tree.
            set(wheel_script "${generated_dir}/build-wheel.cmake")
            file(GENERATE OUTPUT "${wheel_script}" CONTENT [=[
cmake_minimum_required(VERSION 3.16)
if(NOT REQUIREMENT)
    execute_process(COMMAND "${PROTOC}" --version
        RESULT_VARIABLE result OUTPUT_VARIABLE compiler_version
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT result EQUAL 0 OR NOT compiler_version MATCHES "([0-9]+)[.]([0-9]+)([.][0-9]+)?")
        message(FATAL_ERROR "Cannot determine protoc version; set PYTHON_PROTOBUF_REQUIREMENT")
    endif()
    set(compiler_major "${CMAKE_MATCH_1}")
    set(compiler_minor "${CMAKE_MATCH_2}")
    if(compiler_major LESS 3 OR (compiler_major EQUAL 3 AND compiler_minor LESS 19))
        # Old descriptor-based Python bindings need the legacy runtime.
        set(REQUIREMENT "protobuf==3.20.3")
    else()
        set(REQUIREMENT "protobuf")
    endif()
endif()
# Use a build-system-only pyproject and explicit setup.py metadata. Older
# setuptools (including Ubuntu Focal's) ignores PEP 621 [project] metadata.
file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${STAGE}" "${DIST}" "${STAGE}/.wheel-output")
file(COPY "${SOURCE}/" DESTINATION "${STAGE}"
    FILES_MATCHING PATTERN "*_pb2.py")
file(WRITE "${STAGE}/pyproject.toml"
    "[build-system]\nrequires = [\"setuptools>=40.8\", \"wheel\"]\nbuild-backend = \"setuptools.build_meta\"\n")
file(WRITE "${STAGE}/setup.py" [==[
import os
from pathlib import Path
from setuptools import setup

root = Path(__file__).resolve().parent
modules = sorted(p.relative_to(root) for p in root.rglob("*_pb2.py"))
# Include every namespace package containing generated modules, including
# intermediate parents, without requiring __init__.py files.
packages = sorted({".".join(parent.parts)
                   for module in modules for parent in module.parents
                   if parent.parts})
py_modules = [module.stem for module in modules if len(module.parts) == 1]

setup(name=os.environ["PROTOLATCH_WHEEL_NAME"],
      version=os.environ["PROTOLATCH_WHEEL_VERSION"],
      install_requires=[os.environ["PROTOLATCH_WHEEL_REQUIREMENT"]],
      packages=packages, py_modules=py_modules)
]==])
execute_process(COMMAND "${CMAKE_COMMAND}" -E env
    "PROTOLATCH_WHEEL_NAME=${NAME}"
    "PROTOLATCH_WHEEL_VERSION=${VERSION}"
    "PROTOLATCH_WHEEL_REQUIREMENT=${REQUIREMENT}"
    "${PYTHON}" -m pip wheel --no-deps --no-build-isolation
    --wheel-dir "${STAGE}/.wheel-output" "${STAGE}"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Wheel build failed; install pip, setuptools>=40.8 and wheel in the selected Python environment")
endif()
# Do not report success for a misnamed or empty wheel, or accept a stale
# artifact from an earlier build. Only publish the newly validated wheel.
string(REPLACE "-" "_" wheel_name "${NAME}")
set(wheel_filename "${wheel_name}-${VERSION}-py3-none-any.whl")
set(wheel_path "${STAGE}/.wheel-output/${wheel_filename}")
if(NOT EXISTS "${wheel_path}")
    message(FATAL_ERROR "Wheel builder did not produce the expected ${wheel_filename}")
endif()
execute_process(COMMAND "${PYTHON}" -c [==[
import sys
from pathlib import Path
from zipfile import ZipFile
from email.parser import BytesParser
import re

wheel, source, name, version = sys.argv[1:]
root = Path(source)
expected = {p.relative_to(root).as_posix() for p in root.rglob("*_pb2.py")}
with ZipFile(wheel) as archive:
    entries = set(archive.namelist())
    if not expected or not expected.issubset(entries):
        raise SystemExit("Wheel is missing generated Python modules: " +
                         str(sorted(expected - entries)))
    metadata = [entry for entry in entries if entry.endswith(".dist-info/METADATA")]
    if len(metadata) != 1:
        raise SystemExit("Wheel does not contain exactly one METADATA file")
    info = BytesParser().parsebytes(archive.read(metadata[0]))
    normalize = lambda value: re.sub(r"[-_.]+", "-", value).lower()
    if normalize(info.get("Name", "")) != normalize(name) or info.get("Version") != version:
        raise SystemExit("Wheel name or version metadata does not match requested artifact")
]==] "${wheel_path}" "${SOURCE}" "${NAME}" "${VERSION}"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Generated wheel failed validation")
endif()
file(RENAME "${wheel_path}" "${DIST}/${wheel_filename}")
message(STATUS "Created ${DIST}/${wheel_filename}")
]=])
            # Wheel packaging is explicit and repeatable; always regenerate it
            # when requested so deleting a wheel cannot leave a stale stamp.
            add_custom_target("${wheel_target}"
                    COMMAND "${CMAKE_COMMAND}"
                    "-DPYTHON=${Python3_EXECUTABLE}"
                    "-DPROTOC=${python_protoc}"
                    "-DSOURCE=${python_dir}"
                    "-DSTAGE=${generated_dir}/wheel-stage"
                    "-DDIST=${wheel_dir}"
                    "-DNAME=${distribution_name}"
                    "-DVERSION=${inputs_VERSION}"
                    "-DREQUIREMENT=${inputs_PYTHON_PROTOBUF_REQUIREMENT}"
                    -P "${wheel_script}"
                    COMMENT "Building Python wheel for ${target}"
                    VERBATIM
            )
            add_dependencies("${wheel_target}" "${python_target}")
            add_dependencies("${target}" "${wheel_target}")
            set_property(TARGET "${target}" PROPERTY PROTOLATCH_WHEEL_DIR "${wheel_dir}")
        endif()
    endif()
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
