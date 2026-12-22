# Tests for script/build-lpc.cmake, on Windows and Linux, without network, toolchain or real build.
#
# Usage, from the root of the checkout:
#   cmake [-DNINJA=<file>] [-DT_WORK_DIR=<dir>] [-DT_KEEP=ON] -P script/test/test-build-lpc.cmake
# Options:
#   -DNINJA=<file>       Ninja for the preset cases, default ninja in PATH; without one these cases are skipped
#   -DT_WORK_DIR=<dir>   parent of the temporary test folder, default TMPDIR, TEMP or /tmp
#   -DT_KEEP=ON          keep the temporary test folder
#
# Each case copies build-lpc.cmake into a test tree in a temporary folder with its own tool-pins.txt and small
# projects with their own CMakePresets.json, runs it as a process of its own and checks the exit code, the
# message and the files below .toolchain/ and the build directory. Downloads use file:// URLs to archives made
# by the test (-DSB_ARM_TOOLCHAIN_URL, -DSB_NINJA_URL), with their SHA-256 in the test tool-pins.txt. The
# compiler and Ninja of the download and search cases are hard links to one copy of the running cmake executable
# in the test folder: the script only runs them with --version. Archives that are never extracted to a working
# tool hold text files. The preset cases build projects without a language with the Ninja given above; a custom
# target writes a small .bin instead of compiling. PATH of the script holds no compiler and no Ninja, the
# environment variable ARM_TOOLCHAIN_PATH is cleared. Each case prints PASS, FAIL or SKIP, the last line the sum;
# the exit code is not 0 if a case fails. The first line names the test folder; it stays when the test itself
# stops with an error.
#
# Not checked: downloads over the network and the pinned hashes of tool-pins.txt, macOS and other hosts without a
# pin, the text/data/bss columns of the summary (they need arm-none-eabi-size and an ELF), -DSB_JOBS, the real
# presets of the repository.

cmake_minimum_required(VERSION 3.28)

get_filename_component(T_REPO "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(T_SCRIPT "${T_REPO}/script/build-lpc.cmake")
if(CMAKE_HOST_WIN32)
    set(T_EXE ".exe")
else()
    set(T_EXE "")
endif()

if(T_WORK_DIR)
    set(_parent "${T_WORK_DIR}")
elseif(DEFINED ENV{TMPDIR} AND NOT "$ENV{TMPDIR}" STREQUAL "")
    set(_parent "$ENV{TMPDIR}")
elseif(DEFINED ENV{TEMP} AND NOT "$ENV{TEMP}" STREQUAL "")
    set(_parent "$ENV{TEMP}")
else()
    set(_parent "/tmp")
endif()
file(TO_CMAKE_PATH "${_parent}" _parent)
string(RANDOM LENGTH 8 ALPHABET "0123456789abcdef" _id)
file(MAKE_DIRECTORY "${_parent}")
get_filename_component(_parent "${_parent}" REALPATH)
set(T_WORK "${_parent}/test-build-lpc-${_id}")
file(MAKE_DIRECTORY "${T_WORK}")
message("Test folder: ${T_WORK}")

# Stops the test itself; the test folder stays and is named
function(t_fatal text)
    message(FATAL_ERROR "${text}\nThe test folder ${T_WORK} is left behind, remove it by hand.")
endfunction()

if(NOT NINJA)
    find_program(NINJA ninja NO_CACHE)
endif()

# Results
foreach(_kind PASS FAIL SKIP)
    set_property(GLOBAL PROPERTY T_${_kind} 0)
endforeach()
set_property(GLOBAL PROPERTY T_FAILED "")

# Counts a result PASS, FAIL or SKIP and prints it with the case name
function(t_result kind name)
    get_property(_n GLOBAL PROPERTY T_${kind})
    math(EXPR _n "${_n} + 1")
    set_property(GLOBAL PROPERTY T_${kind} ${_n})
    message("${kind} ${name}")
endfunction()

# A case: t_begin, any number of t_expect_* and t_error, t_end
function(t_begin name)
    set_property(GLOBAL PROPERTY T_CASE "${name}")
    set_property(GLOBAL PROPERTY T_ERRORS "")
endfunction()

function(t_error text)
    set_property(GLOBAL APPEND PROPERTY T_ERRORS "${text}")
endfunction()

function(t_end)
    get_property(_case GLOBAL PROPERTY T_CASE)
    get_property(_errors GLOBAL PROPERTY T_ERRORS)
    if(NOT _errors)
        t_result(PASS "${_case}")
        return()
    endif()
    t_result(FAIL "${_case}")
    set_property(GLOBAL APPEND PROPERTY T_FAILED "${_case}")
    get_property(_out GLOBAL PROPERTY T_OUT)
    foreach(_e IN LISTS _errors ITEMS "output: ${_out}")
        message("       ${_e}")
    endforeach()
endfunction()

# Runs a copy of build-lpc.cmake in <root> with the -D options in ARGN. The output, with all white space folded to
# one space (CMake wraps long messages), goes to the global property T_OUT, the exit code to T_RC.
function(t_run root)
    set(_path "${T_WORK}/empty-path")
    if(CMAKE_HOST_WIN32)
        file(TO_CMAKE_PATH "$ENV{SystemRoot}/System32" _sys)
        set(_path "${_path};${_sys}")
    endif()
    if(T_RUN_PATH)
        set(_path "${T_RUN_PATH};${_path}")
    endif()
    if(NOT CMAKE_HOST_WIN32)
        string(REPLACE ";" ":" _path "${_path}")
    endif()
    set(_old_path "$ENV{PATH}")
    set(_old_arm "$ENV{ARM_TOOLCHAIN_PATH}")
    set(ENV{PATH} "${_path}")
    set(ENV{ARM_TOOLCHAIN_PATH} "${T_RUN_ARM_ENV}")
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGN} -P "${root}/script/build-lpc.cmake"
                    WORKING_DIRECTORY "${root}" RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _out)
    set(ENV{PATH} "${_old_path}")
    set(ENV{ARM_TOOLCHAIN_PATH} "${_old_arm}")
    string(REGEX REPLACE "[ \t\r\n]+" " " _out "${_out}")
    set_property(GLOBAL PROPERTY T_OUT "${_out}")
    set_property(GLOBAL PROPERTY T_RC "${_rc}")
endfunction()

function(t_expect_rc what)
    get_property(_rc GLOBAL PROPERTY T_RC)
    if(what STREQUAL "0" AND NOT _rc STREQUAL "0" OR NOT what STREQUAL "0" AND _rc STREQUAL "0")
        t_error("exit code ${_rc}, expected ${what}")
    endif()
endfunction()

# The output contains <text>; with a second argument ABSENT it does not
function(t_expect_text text)
    set(_absent 0)
    if(ARGC GREATER 1 AND ARGV1 STREQUAL "ABSENT")
        set(_absent 1)
    endif()
    get_property(_out GLOBAL PROPERTY T_OUT)
    string(FIND "${_out}" "${text}" _pos)
    if(_absent AND NOT _pos EQUAL -1)
        t_error("unexpected in the output: ${text}")
    elseif(NOT _absent AND _pos EQUAL -1)
        t_error("missing in the output: ${text}")
    endif()
endfunction()

# Fake tools: hard links to one copy of cmake (it runs with --version), and text files that do not run
set(T_FAKE "${T_WORK}/fake")
file(MAKE_DIRECTORY "${T_WORK}/empty-path" "${T_FAKE}/no-gcc")
file(COPY_FILE "${CMAKE_COMMAND}" "${T_FAKE}/cmake${T_EXE}" RESULT _rc)
if(_rc)
    t_fatal("Could not copy ${CMAKE_COMMAND}: ${_rc}")
endif()
function(t_link_cmake dest)
    get_filename_component(_dir "${dest}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")
    file(CREATE_LINK "${T_FAKE}/cmake${T_EXE}" "${dest}" RESULT _rc COPY_ON_ERROR)
    if(_rc)
        t_fatal("Could not link ${dest}: ${_rc}")
    endif()
    file(CHMOD "${dest}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE)
endfunction()
function(t_write_text dest)
    file(WRITE "${dest}" "not a program\n")
    file(CHMOD "${dest}" PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE)
endfunction()
set(_gcc "bin/arm-none-eabi-gcc${T_EXE}")
t_link_cmake("${T_FAKE}/arm/${_gcc}")
t_link_cmake("${T_FAKE}/ninja/ninja${T_EXE}")
t_write_text("${T_FAKE}/broken/${_gcc}")
t_write_text("${T_FAKE}/broken/ninja${T_EXE}")
set(T_FAKE_ARM -DARM_TOOLCHAIN_PATH=${T_FAKE}/arm)
set(T_FAKE_NINJA -DNINJA=${T_FAKE}/ninja/ninja${T_EXE})

# file:// URL of a local file: /tmp/x gives file:///tmp/x, E:/temp/x gives file:///E:/temp/x
function(t_url path out)
    if(path MATCHES "^/")
        set(${out} "file://${path}" PARENT_SCOPE)
    else()
        set(${out} "file:///${path}" PARENT_SCOPE)
    endif()
endfunction()

# Archives: <name>.zip of the folder stage/<name>; an entry <path>=cmake is a working tool, any other a text file
set(T_ARCHIVES "${T_WORK}/archives")
function(t_archive name)
    set(_stage "${T_WORK}/stage/${name}")
    foreach(_entry IN LISTS ARGN)
        if(_entry MATCHES "^(.*)=cmake$")
            t_link_cmake("${_stage}/${CMAKE_MATCH_1}")
        else()
            t_write_text("${_stage}/${_entry}")
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${T_ARCHIVES}")
    file(GLOB _top RELATIVE "${_stage}" "${_stage}/*")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${T_ARCHIVES}/${name}.zip" --format=zip ${_top}
                    WORKING_DIRECTORY "${_stage}" RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        t_fatal("Could not create the test archive ${name}.zip")
    endif()
    file(SHA256 "${T_ARCHIVES}/${name}.zip" _sha)
    set(T_SHA_${name} "${_sha}" PARENT_SCOPE)
    t_url("${T_ARCHIVES}/${name}.zip" _url)
    set(T_URL_${name} "${_url}" PARENT_SCOPE)
endfunction()
t_archive(arm-top "arm-gnu-toolchain-test/${_gcc}=cmake" "arm-gnu-toolchain-test/share/readme.txt")
t_archive(arm-flat "${_gcc}=cmake" "share/readme.txt")
t_archive(arm-text "${_gcc}")
t_archive(arm-none "bin/readme.txt")
t_archive(arm-two "a/${_gcc}" "b/${_gcc}")
t_archive(ninja-flat "ninja${T_EXE}=cmake")
t_archive(ninja-top "ninja-test/ninja${T_EXE}=cmake")
t_archive(ninja-text "ninja${T_EXE}")
t_archive(ninja-none "readme.txt")
t_url("${T_WORK}/does-not-exist.zip" T_URL_missing)

# Pins: the required keys with test values; ARGN replaces lines (KEY=VALUE) or removes them (KEY=<remove>)
set(T_ARM_VERSION "9.9.rel9")
set(T_NINJA_VERSION "9.9.9")
set(T_ARM_DIR ".toolchain/arm-gnu-toolchain-${T_ARM_VERSION}")
set(T_NINJA_DIR ".toolchain/ninja-${T_NINJA_VERSION}")
set(T_REQUIRED ARM_GNU_VERSION ARM_GNU_BASE_URL ARM_GNU_LINUX_X86_64_FILE ARM_GNU_LINUX_X86_64_SHA256
               ARM_GNU_WINDOWS_X86_64_FILE ARM_GNU_WINDOWS_X86_64_SHA256 NINJA_VERSION NINJA_BASE_URL
               NINJA_LINUX_X86_64_FILE NINJA_LINUX_X86_64_SHA256 NINJA_WINDOWS_X86_64_FILE NINJA_WINDOWS_X86_64_SHA256)
function(t_pins out arm_sha ninja_sha)
    set(_lines "# test pins" ""
        "ARM_GNU_VERSION=${T_ARM_VERSION}" "ARM_GNU_BASE_URL=file:///unused/${T_ARM_VERSION}/binrel"
        "ARM_GNU_LINUX_X86_64_FILE=arm-gnu-toolchain-${T_ARM_VERSION}-x86_64.tar.xz"
        "ARM_GNU_LINUX_X86_64_SHA256=${arm_sha}"
        "ARM_GNU_WINDOWS_X86_64_FILE=arm-gnu-toolchain-${T_ARM_VERSION}-mingw.zip"
        "ARM_GNU_WINDOWS_X86_64_SHA256=${arm_sha}"
        "NINJA_VERSION=${T_NINJA_VERSION}" "NINJA_BASE_URL=file:///unused/v${T_NINJA_VERSION}"
        "NINJA_LINUX_X86_64_FILE=ninja-linux.zip" "NINJA_LINUX_X86_64_SHA256=${ninja_sha}"
        "NINJA_WINDOWS_X86_64_FILE=ninja-win.zip" "NINJA_WINDOWS_X86_64_SHA256=${ninja_sha}")
    foreach(_change IN LISTS ARGN)
        string(REGEX MATCH "^[A-Z0-9_]+" _key "${_change}")
        string(REGEX REPLACE "^[A-Z0-9_]+=" "" _value "${_change}")
        set(_new "")
        foreach(_line IN LISTS _lines)
            if(NOT _line MATCHES "^${_key}=")
                list(APPEND _new "${_line}")
            elseif(NOT _value STREQUAL "<remove>")
                list(APPEND _new "${_key}=${_value}")
            endif()
        endforeach()
        set(_lines "${_new}")
    endforeach()
    list(JOIN _lines "\n" _text)
    set(${out} "${_text}\n" PARENT_SCOPE)
endfunction()
t_pins(T_PINS_DEFAULT "${T_SHA_arm-top}" "${T_SHA_ninja-flat}")

# Test trees: <root>/script/build-lpc.cmake and tool-pins.txt, the four fixed projects and examples/.
# Kind "stop": sblib has no workflow build-arm-all, so the script stops right after the tools ("no workflowPresets
# entry"). Kind "step": the workflow of sblib starts with a step of type package. Kind "build": all projects build.
# Presets of a buildable project: configure preset cfg (Ninja Multi-Config, Debug and Release), the hidden build
# presets base (Release, target two) and mid (inherits base as a list), the build step given as JSON and the
# workflow <workflow> (build-arm-all by default) with the steps cfg and that build step
function(t_build_project dir step_json)
    set(_workflow "build-arm-all")
    if(ARGC GREATER 2)
        set(_workflow "${ARGV2}")
    endif()
    file(WRITE "${dir}/one.txt" "one\n")
    file(WRITE "${dir}/two.txt" "two two\n")
    file(WRITE "${dir}/CMakeLists.txt" [=[
cmake_minimum_required(VERSION 3.28)
project(test_project NONE)
foreach(_name one two)
    add_custom_target(${_name}
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/$<CONFIG>"
        COMMAND "${CMAKE_COMMAND}" -E copy "${CMAKE_SOURCE_DIR}/${_name}.txt"
                "${CMAKE_BINARY_DIR}/$<CONFIG>/${_name}.bin")
endforeach()
]=])
    string(JSON _name GET "${step_json}" name)
    string(CONFIGURE [=[{"version": 6,
  "configurePresets": [{"name": "cfg", "generator": "Ninja Multi-Config",
                        "cacheVariables": {"CMAKE_CONFIGURATION_TYPES": "Debug;Release"}}],
  "buildPresets": [
    {"name": "base", "hidden": true, "configurePreset": "cfg", "configuration": "Release", "targets": ["two"]},
    {"name": "mid", "hidden": true, "inherits": ["base"]}, @step_json@],
  "workflowPresets": [{"name": "other", "steps": [{"type": "configure", "name": "cfg"}]},
    {"name": "@_workflow@", "steps": [{"type": "configure", "name": "cfg"}, {"type": "build", "name": "@_name@"}]}]}
]=] _json @ONLY)
    file(WRITE "${dir}/CMakePresets.json" "${_json}")
endfunction()

function(t_tree kind pins out)
    get_property(_index GLOBAL PROPERTY T_TREE_INDEX)
    math(EXPR _index "0${_index} + 1")
    set_property(GLOBAL PROPERTY T_TREE_INDEX ${_index})
    set(_root "${T_WORK}/tree-${_index}")
    file(MAKE_DIRECTORY "${_root}/script" "${_root}/sblib")
    file(COPY_FILE "${T_SCRIPT}" "${_root}/script/build-lpc.cmake")
    file(WRITE "${_root}/script/tool-pins.txt" "${pins}")
    if(kind STREQUAL "stop")
        file(WRITE "${_root}/sblib/CMakePresets.json" [=[{"version": 6, "workflowPresets": []}]=])
    elseif(kind STREQUAL "step")
        file(WRITE "${_root}/sblib/CMakePresets.json" [=[{"version": 6, "workflowPresets": [{"name": "build-arm-all",
  "steps": [{"type": "package", "name": "pkg"}, {"type": "configure", "name": "cfg"}]}]}]=])
    elseif(kind STREQUAL "build")
        # sblib: configuration and targets (as a string) directly; vendor: inherits a string; bootloader: inherits
        # a list; bootloaderupdater: two targets; examples/a: inherits over two levels; examples/b: no build-arm-all
        t_build_project("${_root}/sblib"
                        [=[{"name": "direct", "configurePreset": "cfg", "configuration": "Debug", "targets": "one"}]=])
        t_build_project("${_root}/vendor/CMSIS_CORE_LPC11xx" [=[{"name": "by-string", "inherits": "base"}]=])
        t_build_project("${_root}/firmware_updater/bootloader" [=[{"name": "by-list", "inherits": ["base"]}]=])
        t_build_project("${_root}/firmware_updater/bootloaderupdater"
        [=[{"name": "both", "configurePreset": "cfg", "configuration": "Debug", "targets": ["one", "two"]}]=])
        t_build_project("${_root}/examples/a" [=[{"name": "leaf", "inherits": "mid"}]=])
        t_build_project("${_root}/examples/b" [=[{"name": "leaf", "inherits": "mid"}]=] build-other)
        file(MAKE_DIRECTORY "${_root}/examples/no-presets")
    elseif(kind STREQUAL "build-step")
        # The workflow of sblib is only the build step <step> (JSON, 4th argument), so the script stops in it or
        # in the build (nothing configured). Hidden build presets: plain (no configuration), base (Release) and
        # mid (inherits base)
        set(_step "${ARGV3}")
        string(JSON _name GET "${_step}" name)
        string(CONFIGURE [=[{"version": 6,
  "buildPresets": [{"name": "plain", "hidden": true, "targets": "one"},
    {"name": "base", "hidden": true, "configuration": "Release"},
    {"name": "mid", "hidden": true, "inherits": ["base"]}, @_step@],
  "workflowPresets": [{"name": "build-arm-all", "steps": [{"type": "build", "name": "@_name@"}]}]}
]=] _json @ONLY)
        file(WRITE "${_root}/sblib/CMakePresets.json" "${_json}")
    endif()
    set(${out} "${_root}" PARENT_SCOPE)
endfunction()

set(T_STOP_TEXT "sblib/CMakePresets.json: no workflowPresets entry 'build-arm-all'")

# t_case(<title> [TREE stop|step|build-step] [STEP <json>] [PINS <variable>] [PREPARE <step>] [ENV_ARM <dir>]
#        [PATH <dir>] [RC 0|error]
#        RUN <option>... TEXT <text>... NO_TEXT <text>... EXISTS <path>... MISSING <path>... SHA256 <path> <sha>...)
# One case in a new test tree. Defaults: TREE stop, PINS T_PINS_DEFAULT, RC error. STEP: the build step of the tree
# build-step. Paths are relative to the tree,
# <stop> in a TEXT is T_STOP_TEXT, <root> the tree. PREPARE: wrong-archive or right-archive puts arm-top.zip with
# wrong or right content into .toolchain/downloads/, earlier-download puts compiler and Ninja into .toolchain/.
function(t_case title)
    cmake_parse_arguments(PARSE_ARGV 1 _c "" "TREE;STEP;PINS;PREPARE;ENV_ARM;PATH;RC"
                          "RUN;TEXT;NO_TEXT;EXISTS;MISSING;SHA256")
    foreach(_pair "TREE;stop" "PINS;T_PINS_DEFAULT" "RC;error")
        list(GET _pair 0 _key)
        if(NOT DEFINED _c_${_key})
            list(GET _pair 1 _c_${_key})
        endif()
    endforeach()
    t_begin("${title}")
    t_tree(${_c_TREE} "${${_c_PINS}}" _root "${_c_STEP}")
    set(_downloads "${_root}/.toolchain/downloads")
    if(_c_PREPARE STREQUAL "wrong-archive")
        file(WRITE "${_downloads}/arm-top.zip" "old and broken\n")
    elseif(_c_PREPARE STREQUAL "right-archive")
        file(MAKE_DIRECTORY "${_downloads}")
        file(COPY_FILE "${T_ARCHIVES}/arm-top.zip" "${_downloads}/arm-top.zip")
    elseif(_c_PREPARE STREQUAL "earlier-download")
        t_link_cmake("${_root}/${T_ARM_DIR}/${_gcc}")
        t_link_cmake("${_root}/${T_NINJA_DIR}/ninja${T_EXE}")
    endif()
    set(T_RUN_ARM_ENV "${_c_ENV_ARM}")
    set(T_RUN_PATH "${_c_PATH}")
    t_run("${_root}" ${_c_RUN})
    t_expect_rc(${_c_RC})
    foreach(_text IN LISTS _c_TEXT)
        string(REPLACE "<stop>" "${T_STOP_TEXT}" _text "${_text}")
        string(REPLACE "<root>" "${_root}" _text "${_text}")
        t_expect_text("${_text}")
    endforeach()
    foreach(_text IN LISTS _c_NO_TEXT)
        t_expect_text("${_text}" ABSENT)
    endforeach()
    foreach(_path IN LISTS _c_EXISTS)
        if(NOT EXISTS "${_root}/${_path}")
            t_error("missing: ${_path}")
        endif()
    endforeach()
    foreach(_path IN LISTS _c_MISSING)
        if(EXISTS "${_root}/${_path}")
            t_error("should not exist: ${_path}")
        endif()
    endforeach()
    while(_c_SHA256)
        list(POP_FRONT _c_SHA256 _path _sha)
        set(_actual "")
        if(EXISTS "${_root}/${_path}")
            file(SHA256 "${_root}/${_path}" _actual)
        endif()
        if(NOT _actual STREQUAL _sha)
            t_error("SHA-256 of ${_path} is '${_actual}', expected ${_sha}")
        endif()
    endwhile()
    t_end()
endfunction()

# ---------------------------------------------------------------------------------------------------------------
# Pins parser, one row per case: title|change|expected text[&text]. The change appends a line (+<text>), replaces
# or removes a key (=KEY=VALUE, =KEY=<remove>) or turns all line ends into CRLF (crlf). In a row <lb>, <rb>, <sc>
# and <nl> stand for [, ], ; and a line end, which CMake lists do not keep; <15> for "tool-pins.txt:15: ", the
# number of the first appended line.
set(_version "does not contain the version")
set(_rows
    "comments, indented comments and empty lines are ignored|+   # indented comment<nl><nl>  <nl>#KEY=no|\
Compiler from -DARM_TOOLCHAIN_PATH&<stop>"
    "CRLF line endings are accepted, the CR is not part of the value|crlf|Ninja from -DNINJA&<stop>"
    "an opening square bracket in a value is rejected|+EXTRA_URL=file:///unused/x<lb>1|<15>unsupported character"
    "a closing square bracket in a value is rejected|+EXTRA_URL=file:///unused/x<rb>1|<15>unsupported character"
    "a semicolon in a value is rejected|+EXTRA_FILE=a<sc>b|<15>unsupported character"
    "a line without = is rejected|+NINJA_VERSION|<15>expected KEY=VALUE, found 'NINJA_VERSION'"
    "a key with lower-case letters is rejected|+Ninja_Extra=1|<15>expected KEY=VALUE"
    "a duplicate key is rejected|+NINJA_VERSION=${T_NINJA_VERSION}|<15>duplicate key NINJA_VERSION"
    "an empty value of a required key is rejected|=NINJA_WINDOWS_X86_64_SHA256=|\
missing value for NINJA_WINDOWS_X86_64_SHA256"
    "ARM_GNU_BASE_URL without the version is rejected|=ARM_GNU_BASE_URL=file:///unused/9.9.rel8/binrel|\
ARM_GNU_BASE_URL ${_version} ${T_ARM_VERSION}"
    "ARM_GNU_LINUX_X86_64_FILE without the version is rejected|=ARM_GNU_LINUX_X86_64_FILE=arm-x86_64.tar.xz|\
ARM_GNU_LINUX_X86_64_FILE ${_version}"
    "ARM_GNU_WINDOWS_X86_64_FILE without the version is rejected|=ARM_GNU_WINDOWS_X86_64_FILE=arm-mingw.zip|\
ARM_GNU_WINDOWS_X86_64_FILE ${_version}"
    "NINJA_BASE_URL without the version is rejected|=NINJA_BASE_URL=file:///unused/v9.9.8|\
NINJA_BASE_URL does not contain NINJA_VERSION ${T_NINJA_VERSION}")
foreach(_key IN LISTS T_REQUIRED)
    list(APPEND _rows "missing ${_key} is rejected|=${_key}=<remove>|tool-pins.txt: missing value for ${_key}")
endforeach()
foreach(_row IN LISTS _rows)
    string(REPLACE "<15>" "tool-pins.txt:15: " _row "${_row}")
    string(REPLACE "|" ";" _row "${_row}")
    list(POP_FRONT _row _title _change _texts)
    string(REPLACE "&" ";" _texts "${_texts}")
    set(_pins "${T_PINS_DEFAULT}")
    if(_change STREQUAL "crlf")
        string(REPLACE "\n" "\r\n" _pins "${_pins}")
    elseif(_change MATCHES "^=(.*)$")
        t_pins(_pins "${T_SHA_arm-top}" "${T_SHA_ninja-flat}" "${CMAKE_MATCH_1}")
    else()
        string(SUBSTRING "${_change}" 1 -1 _line)
        foreach(_code "<lb>;[" "<rb>;]" "<sc>;\\;" "<nl>;\n")
            list(POP_FRONT _code _from _to)
            string(REPLACE "${_from}" "${_to}" _line "${_line}")
        endforeach()
        string(APPEND _pins "${_line}\n")
    endif()
    t_case("pins: ${_title}" PINS _pins RUN ${T_FAKE_ARM} ${T_FAKE_NINJA} TEXT ${_texts})
endforeach()

# ---------------------------------------------------------------------------------------------------------------
# Download
foreach(_archive arm-top arm-flat)
    t_pins(_pins "${T_SHA_${_archive}}" "${T_SHA_ninja-flat}")
    t_case("download: Arm GNU with the right hash (${_archive}) is extracted to .toolchain/" PINS _pins
           RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_${_archive}}"
           TEXT "Downloading Arm GNU Toolchain ${T_ARM_VERSION}" "Compiler from .toolchain:" "<stop>"
           EXISTS "${T_ARM_DIR}/${_gcc}" "${T_ARM_DIR}/share/readme.txt"
           MISSING ".toolchain/downloads/${_archive}.zip.part" "${T_ARM_DIR}.extract"
           SHA256 ".toolchain/downloads/${_archive}.zip" "${T_SHA_${_archive}}")
endforeach()

foreach(_archive ninja-flat ninja-top)
    t_pins(_pins "${T_SHA_arm-top}" "${T_SHA_${_archive}}")
    t_case("download: Ninja with the right hash (${_archive}) is extracted to .toolchain/" PINS _pins
           RUN ${T_FAKE_ARM} "-DSB_NINJA_URL=${T_URL_${_archive}}"
           TEXT "Downloading Ninja ${T_NINJA_VERSION}" "Ninja from .toolchain:" "<stop>"
           EXISTS "${T_NINJA_DIR}/ninja${T_EXE}"
           MISSING ".toolchain/downloads/${_archive}.zip.part" "${T_NINJA_DIR}.extract")
endforeach()

t_case("download: Arm GNU with a wrong hash stops, nothing extracted, no .part"
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_arm-text}"
       TEXT "SHA-256 of ${T_URL_arm-text} is ${T_SHA_arm-text}, expected ${T_SHA_arm-top}. Nothing extracted."
       NO_TEXT "Compiler from"
       MISSING ".toolchain/downloads/arm-text.zip.part" ".toolchain/downloads/arm-text.zip" "${T_ARM_DIR}"
               "${T_ARM_DIR}.extract")

t_case("download: Ninja with a wrong hash stops, nothing extracted, no .part"
       RUN ${T_FAKE_ARM} "-DSB_NINJA_URL=${T_URL_ninja-text}"
       TEXT "SHA-256 of ${T_URL_ninja-text} is ${T_SHA_ninja-text}, expected ${T_SHA_ninja-flat}. Nothing extracted."
       NO_TEXT "Ninja from"
       MISSING ".toolchain/downloads/ninja-text.zip.part" ".toolchain/downloads/ninja-text.zip" "${T_NINJA_DIR}")

# file(DOWNLOAD) leaves a .part file for a missing file:// source, so this case also checks that it is removed
t_case("download: an unreachable URL stops, no .part"
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_missing}"
       TEXT "Download of Arm GNU Toolchain ${T_ARM_VERSION} from ${T_URL_missing} failed:"
       MISSING ".toolchain/downloads/does-not-exist.zip.part" ".toolchain/downloads/does-not-exist.zip"
               "${T_ARM_DIR}")

t_pins(_pins "${T_SHA_arm-none}" "${T_SHA_ninja-flat}")
t_case("download: Arm GNU archive without the compiler stops" PINS _pins
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_arm-none}"
       TEXT "arm-none.zip does not contain exactly one ${_gcc}")
t_pins(_pins "${T_SHA_arm-two}" "${T_SHA_ninja-flat}")
t_case("download: Arm GNU archive with two compilers stops" PINS _pins
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_arm-two}"
       TEXT "arm-two.zip does not contain exactly one ${_gcc}")
t_pins(_pins "${T_SHA_arm-top}" "${T_SHA_ninja-none}")
t_case("download: Ninja archive without ninja stops" PINS _pins
       RUN ${T_FAKE_ARM} "-DSB_NINJA_URL=${T_URL_ninja-none}"
       TEXT "ninja-none.zip does not contain exactly one ninja${T_EXE}")

t_case("download: an archive with a wrong hash in downloads/ is replaced" PREPARE wrong-archive
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${T_URL_arm-top}"
       TEXT "Downloading Arm GNU Toolchain ${T_ARM_VERSION}" "Compiler from .toolchain:"
       EXISTS "${T_ARM_DIR}/${_gcc}" SHA256 ".toolchain/downloads/arm-top.zip" "${T_SHA_arm-top}")

string(REPLACE "does-not-exist" "arm-top" _url "${T_URL_missing}")
t_case("download: an archive with the right hash in downloads/ is used without download" PREPARE right-archive
       RUN ${T_FAKE_NINJA} "-DSB_ARM_TOOLCHAIN_URL=${_url}"
       TEXT "Compiler from .toolchain:" NO_TEXT "Downloading" EXISTS "${T_ARM_DIR}/${_gcc}")

t_case("download: -DSB_NO_DOWNLOAD=ON stops without download"
       RUN ${T_FAKE_NINJA} -DSB_NO_DOWNLOAD=ON "-DSB_ARM_TOOLCHAIN_URL=${T_URL_arm-top}"
       TEXT "Arm GNU Toolchain ${T_ARM_VERSION} not found and downloads are switched off (-DSB_NO_DOWNLOAD=ON)"
       NO_TEXT "Downloading" MISSING ".toolchain")

t_case("download: Ninja with -DSB_NO_DOWNLOAD=ON stops without download"
       RUN ${T_FAKE_ARM} -DSB_NO_DOWNLOAD=ON "-DSB_NINJA_URL=${T_URL_ninja-flat}"
       TEXT "Ninja ${T_NINJA_VERSION} not found and downloads are switched off" NO_TEXT "Downloading"
       MISSING ".toolchain")

t_case("download: an earlier download in .toolchain/ is used without download" PREPARE earlier-download
       RUN -DSB_NO_DOWNLOAD=ON TEXT "Compiler from .toolchain:" "Ninja from .toolchain:" "<stop>")

# ---------------------------------------------------------------------------------------------------------------
# Tool search
t_case("search: -DARM_TOOLCHAIN_PATH without compiler stops and names the source"
       RUN "-DARM_TOOLCHAIN_PATH=${T_FAKE}/no-gcc" ${T_FAKE_NINJA}
       TEXT "No ${_gcc} in ${T_FAKE}/no-gcc (from -DARM_TOOLCHAIN_PATH)")
t_case("search: ARM_TOOLCHAIN_PATH from the environment without compiler names the source"
       ENV_ARM "${T_FAKE}/no-gcc" RUN ${T_FAKE_NINJA}
       TEXT "No ${_gcc} in ${T_FAKE}/no-gcc (from environment ARM_TOOLCHAIN_PATH)")
t_case("search: a compiler in PATH is used" PATH "${T_FAKE}/arm/bin" RUN ${T_FAKE_NINJA} -DSB_NO_DOWNLOAD=ON
       TEXT "Compiler from PATH: ${T_FAKE}/arm" "<stop>")
t_case("search: a compiler that does not run stops" RUN "-DARM_TOOLCHAIN_PATH=${T_FAKE}/broken" ${T_FAKE_NINJA}
       TEXT "${T_FAKE}/broken/${_gcc} does not run")
t_case("search: a Ninja that does not run stops" RUN ${T_FAKE_ARM} "-DNINJA=${T_FAKE}/broken/ninja${T_EXE}"
       TEXT "Ninja ${T_FAKE}/broken/ninja${T_EXE} (from -DNINJA) does not run")
t_case("search: -DNINJA=<dir> takes ninja in that folder" RUN ${T_FAKE_ARM} "-DNINJA=${T_FAKE}/ninja"
       TEXT "Ninja from -DNINJA: ${T_FAKE}/ninja/ninja${T_EXE}" "<stop>")

# ---------------------------------------------------------------------------------------------------------------
# Presets
t_case("presets: a missing workflow build-arm-all stops and names the file" RUN ${T_FAKE_ARM} ${T_FAKE_NINJA}
       TEXT "<root>/<stop>")
t_case("presets: an unsupported workflow step type stops" TREE step RUN ${T_FAKE_ARM} ${T_FAKE_NINJA}
       TEXT "sblib: workflow step type 'package' is not supported")
set(_text "<root>/sblib/CMakePresets.json: build preset 'bare' has no configuration")
t_case("presets: a build preset without configuration stops" TREE build-step
       STEP [=[{"name": "bare", "configurePreset": "cfg", "targets": "one"}]=] RUN ${T_FAKE_ARM} ${T_FAKE_NINJA}
       TEXT "${_text}" NO_TEXT "sblib: build bare")
t_case("presets: a build preset whose parent has no configuration either stops" TREE build-step
       STEP [=[{"name": "bare", "inherits": ["plain"]}]=] RUN ${T_FAKE_ARM} ${T_FAKE_NINJA}
       TEXT "${_text}" NO_TEXT "sblib: build bare")
# The parents give the configuration: no stop, the build itself fails then (nothing configured)
t_case("presets: a build preset with the configuration from its parents does not stop" TREE build-step
       STEP [=[{"name": "leaf", "inherits": "mid"}]=] RUN ${T_FAKE_ARM} ${T_FAKE_NINJA}
       TEXT "sblib: build leaf (Release)" "Build of sblib failed" NO_TEXT "has no configuration")

# One run builds all projects. One row per case: title|expected text|summary rows that must be there (project,
# config and one or two, split by ",")|summary rows that must not be there (project and one or two)
set(_rows
    "build preset with configuration and targets (string)|sblib: build direct (Debug)|sblib Debug one|sblib two"
    "build preset inherits a string|vendor/CMSIS_CORE_LPC11xx: build by-string (Release)|\
vendor/CMSIS_CORE_LPC11xx Release two|vendor/CMSIS_CORE_LPC11xx one"
    "build preset inherits a list|firmware_updater/bootloader: build by-list (Release)|\
firmware_updater/bootloader Release two|firmware_updater/bootloader one"
    "build preset inherits over two levels|examples/a: build leaf (Release)|examples/a Release two|examples/a one"
    "build preset with two targets|firmware_updater/bootloaderupdater: build both (Debug)|\
firmware_updater/bootloaderupdater Debug one,firmware_updater/bootloaderupdater Debug two|")
set(_titles "build run ends with exit code 0" "projects: the fixed ones and only examples with build-arm-all")
foreach(_row IN LISTS _rows)
    string(REGEX REPLACE "\\|.*" "" _title "${_row}")
    list(APPEND _titles "${_title}")
endforeach()
list(APPEND _titles "summary with size and SHA-256 of each .bin")
if(NOT NINJA)
    foreach(_title IN LISTS _titles)
        t_result(SKIP "presets: ${_title} (no Ninja, pass -DNINJA=<file>)")
    endforeach()
else()
    file(TO_CMAKE_PATH "${NINJA}" NINJA)
    t_tree(build "${T_PINS_DEFAULT}" _root)
    t_run("${_root}" ${T_FAKE_ARM} "-DNINJA=${NINJA}" -DSB_JOBS=1)
    set(_summary "")
    if(EXISTS "${_root}/build-lpc/build-lpc-summary.txt")
        file(STRINGS "${_root}/build-lpc/build-lpc-summary.txt" _summary)
    endif()
    foreach(_name one two)
        file(SHA256 "${_root}/sblib/${_name}.txt" _sha_${_name})
        file(SIZE "${_root}/sblib/${_name}.txt" _size_${_name})
    endforeach()
    # Number of summary lines that match <regex>, in <out>
    function(t_summary_count regex out)
        set(_n 0)
        foreach(_line IN LISTS _summary)
            if(_line MATCHES "${regex}")
                math(EXPR _n "${_n} + 1")
            endif()
        endforeach()
        set(${out} ${_n} PARENT_SCOPE)
    endfunction()

    list(POP_FRONT _titles _title)
    t_begin("presets: ${_title}")
    t_expect_rc(0)
    t_expect_text("Ninja from -DNINJA: ${NINJA}")
    t_end()

    list(POP_FRONT _titles _title)
    t_begin("presets: ${_title}")
    t_expect_text("Projects (5): sblib, vendor/CMSIS_CORE_LPC11xx, firmware_updater/bootloader, \
firmware_updater/bootloaderupdater, examples/a --")
    t_end()

    foreach(_row IN LISTS _rows)
        string(REPLACE "|" ";" _row "${_row}")
        list(POP_FRONT _row _title _text _expected _absent)
        t_begin("presets: ${_title}")
        t_expect_text("${_text}")
        string(REPLACE "," ";" _expected "${_expected}")
        foreach(_cells IN LISTS _expected)
            string(REPLACE " " ";" _cells "${_cells}")
            list(POP_FRONT _cells _project _config _name)
            t_summary_count("^${_project} +${_config} +${_name}\\.bin +${_size_${_name}} +- +- +- +- +${_sha_${_name}}$"
                            _n)
            if(NOT _n EQUAL 1)
                t_error("no summary row ${_project} ${_config} ${_name}.bin ${_size_${_name}} ${_sha_${_name}}")
            endif()
        endforeach()
        if(_absent)
            string(REPLACE " " ";" _cells "${_absent}")
            list(POP_FRONT _cells _project _name)
            t_summary_count("^${_project} .* ${_name}\\.bin " _n)
            if(NOT _n EQUAL 0)
                t_error("unexpected summary row for ${_project} ${_name}.bin")
            endif()
        endif()
        t_end()
    endforeach()

    # one row per built .bin: sblib 1, vendor 1, bootloader 1, bootloaderupdater 2, examples/a 1
    t_begin("presets: summary with size and SHA-256 of each .bin")
    t_summary_count("^[^ ]+ +(Debug|Release) +[^ ]+\\.bin +[0-9]+ " _rows)
    t_summary_count("^Project +Config +File +Bytes +text +data +bss +Flash +SHA-256" _header)
    if(NOT _rows EQUAL 6 OR NOT _header EQUAL 1)
        t_error("summary has ${_rows} image rows (expected 6) and header ${_header} (expected 1)")
    endif()
    t_expect_text("examples/b" ABSENT)
    t_end()
endif()

# ---------------------------------------------------------------------------------------------------------------
foreach(_kind PASS FAIL SKIP)
    get_property(_${_kind} GLOBAL PROPERTY T_${_kind})
endforeach()
math(EXPR _total "${_PASS} + ${_FAIL} + ${_SKIP}")
if(T_KEEP)
    message("Test folder kept: ${T_WORK}")
else()
    file(REMOVE_RECURSE "${T_WORK}")
endif()
message("test-build-lpc: ${_total} cases, ${_PASS} passed, ${_FAIL} failed, ${_SKIP} skipped")
if(_FAIL GREATER 0)
    get_property(_failed GLOBAL PROPERTY T_FAILED)
    string(REPLACE ";" "\n  " _failed "${_failed}")
    message(FATAL_ERROR "Failed:\n  ${_failed}")
endif()
