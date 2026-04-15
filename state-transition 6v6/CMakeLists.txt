cmake_minimum_required(VERSION 3.18)
project(st2v1_pybind LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(PROJ_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(SRC_ROOT "${PROJ_ROOT}/Source")

find_package(Python3 COMPONENTS Interpreter Development REQUIRED)

execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import pybind11; print(pybind11.get_cmake_dir())"
    OUTPUT_VARIABLE pybind11_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE pybind11_import_status
    ERROR_QUIET
)

set(_prefer_vendored_pybind11 FALSE)
if(pybind11_import_status EQUAL 0 AND pybind11_DIR)
    set(pybind11_DIR "${pybind11_DIR}" CACHE PATH "pybind11 CMake dir from active Python" FORCE)
    find_package(pybind11 CONFIG QUIET)
else()
    set(_prefer_vendored_pybind11 TRUE)
endif()

if(NOT pybind11_FOUND)
    set(PYBIND11_VENDORED_DIR "${PROJ_ROOT}/../env_2v1/include/pybind11")
    if(_prefer_vendored_pybind11 AND EXISTS "${PYBIND11_VENDORED_DIR}/CMakeLists.txt")
        message(STATUS "Using vendored pybind11 from ${PYBIND11_VENDORED_DIR}")
        add_subdirectory("${PYBIND11_VENDORED_DIR}" "${CMAKE_BINARY_DIR}/_deps/pybind11")
    else()
        find_package(pybind11 REQUIRED)
    endif()
endif()

# Match the legacy VS project source set for a stable runtime behavior.
set(ST_COMMON_SOURCES
    "${SRC_ROOT}/chuan_pid/chuan_gen_zhong.cpp"
    "${SRC_ROOT}/chuan_pid/chuan_pid.cpp"
    "${SRC_ROOT}/CombatSimulation/ExtendConstants.cpp"
    "${SRC_ROOT}/CombatSimulation/UnitDefine.cpp"
    "${SRC_ROOT}/Control/flyPID.cpp"
    "${SRC_ROOT}/FlyTac/aircraft.cpp"
    "${SRC_ROOT}/FlyTac/missile.cpp"
    "${SRC_ROOT}/Sensor/missile_radar.cpp"
    "${SRC_ROOT}/Sensor/radar.cpp"
    "${SRC_ROOT}/TacView/TacViewDefine.cpp"
    "${SRC_ROOT}/TacView/TacViewFile_T.cpp"
    "${SRC_ROOT}/TacView/TacViewOutput.cpp"
    "${SRC_ROOT}/TacView/TacViewServer_T.cpp"
    "${SRC_ROOT}/Tools/BlueCommander.cpp"
    "${SRC_ROOT}/Tools/coordinate.cpp"
    "${SRC_ROOT}/Tools/RedCommander.cpp"
    "${SRC_ROOT}/Tools/extern.cpp"
    "${SRC_ROOT}/Tools/interface.cpp"
    "${SRC_ROOT}/Tools/joystick_gamepad.cpp"
    "${SRC_ROOT}/Tools/sea_skimming.cpp"
    "${SRC_ROOT}/Tools/tool_function.cpp"
    "${SRC_ROOT}/Tools/WaypointControl.cpp"
    "${SRC_ROOT}/Tools/ZHANSHU.cpp"
)

if(WIN32)
    list(APPEND ST_COMMON_SOURCES "${SRC_ROOT}/Tools/JoySticks.cpp")
endif()

function(add_aircombat_backend target_name demo_source output_dir)
    set(BACKEND_SOURCES
        "${demo_source}"
        ${ST_COMMON_SOURCES}
    )

    pybind11_add_module(${target_name} ${BACKEND_SOURCES})

    # Avoid LTO-related ODR/runtime instability observed on some Python ABIs.
    set_target_properties(${target_name} PROPERTIES INTERPROCEDURAL_OPTIMIZATION FALSE)

    target_compile_definitions(${target_name} PRIVATE _CRT_SECURE_NO_WARNINGS)

    target_include_directories(${target_name} PRIVATE
        "${SRC_ROOT}"
        "${SRC_ROOT}/Tools"
        "${SRC_ROOT}/Control"
        "${SRC_ROOT}/chuan_pid"
        "${SRC_ROOT}/CombatSimulation"
        "${SRC_ROOT}/FlyTac"
        "${SRC_ROOT}/Sensor"
        "${SRC_ROOT}/TacView"
    )

    if(WIN32)
        target_link_directories(${target_name} PRIVATE "${SRC_ROOT}/libs")
        target_link_libraries(${target_name} PRIVATE wguazj)
    endif()

    set_target_properties(${target_name} PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY "${output_dir}"
        RUNTIME_OUTPUT_DIRECTORY "${output_dir}"
    )

    foreach(cfg Debug Release RelWithDebInfo MinSizeRel)
        string(TOUPPER "${cfg}" cfg_upper)
        set_target_properties(${target_name} PROPERTIES
            "LIBRARY_OUTPUT_DIRECTORY_${cfg_upper}" "${output_dir}"
            "RUNTIME_OUTPUT_DIRECTORY_${cfg_upper}" "${output_dir}"
        )
    endforeach()
endfunction()

# Drop binaries directly into HARL env packages.
add_aircombat_backend(
    AirCombat_demo_st2v1_fp
    "${SRC_ROOT}/demo/AirCombat_demo_st2v1_fp.cpp"
    "${PROJ_ROOT}/../harl/envs/st2v1_env"
)

add_aircombat_backend(
    AirCombat_demo_st1v1_fp
    "${SRC_ROOT}/demo/AirCombat_demo_st1v1_fp.cpp"
    "${PROJ_ROOT}/../harl/envs/st1v1_env"
)

