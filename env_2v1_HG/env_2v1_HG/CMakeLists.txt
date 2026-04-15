cmake_minimum_required(VERSION 3.10)
project(AirCombatDemo VERSION 1.0)

# 基础配置
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -fPIC")  # 添加-fPIC用于生成位置无关代码

# set(Python_EXECUTABLE "/home/linux/anaconda3/envs/env1/bin/python")
# set(Python_LIBRARY "/home/linux/anaconda3/envs/env1/lib/libpython3.12.so")
# set(Python_EXECUTABLE "/home/user1/anaconda3/envs/pytorch/bin/python")
# set(PYTHON_INCLUDE_DIRECTORY "/home/user1/anaconda3/envs/pytorch/include/python3.9")

# 优先查找 Conda 环境
# set(Python3_ROOT_DIR "/home/admin123/miniconda3/envs/epymarl")
set(Python3_ROOT_DIR "/home/admin123/miniconda3/envs/harl")
# 或者直接指定解释器
# set(Python3_EXECUTABLE "/home/admin123/miniconda3/envs/epymarl/bin/python")
set(Python3_EXECUTABLE "/home/admin123/miniconda3/envs/harl/bin/python")

# 启用 Python 模块查找,让 CMake 自动找到你当前激活的 Conda 环境
find_package(Python3 COMPONENTS Interpreter Development REQUIRED)


# 查找pybind11
# set(pybind11_DIR "include/pybind11")
# 1. 尝试让 Python 告诉我们 pybind11 在哪
execute_process(
    COMMAND "${Python3_EXECUTABLE}" -c "import pybind11; print(pybind11.get_cmake_dir())"
    OUTPUT_VARIABLE pybind11_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
find_package(pybind11 REQUIRED)

# 查找Eigen库
set(EIGEN3_INCLUDE_DIR ${PROJECT_SOURCE_DIR}/src/Tools/eigen337)

# 设置主包含目录
include_directories(
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/src
    ${Eigen3_INCLUDE_DIR}
    ${pybind11_INCLUDE_DIRS}  # 添加pybind11头文件路径
)

# 定义各模块库
function(add_module_library name)
    file(GLOB sources ${PROJECT_SOURCE_DIR}/src/${name}/*.cpp)
    add_library(${name} STATIC ${sources})
    target_include_directories(${name} PUBLIC 
        ${PROJECT_SOURCE_DIR}/src/${name}
    )
    # 为所有模块添加-fPIC编译选项
    set_target_properties(${name} PROPERTIES POSITION_INDEPENDENT_CODE ON)
endfunction()

# 添加各模块（按依赖顺序）
add_module_library(BlueDecision)
add_module_library(CombatSimulation)
add_module_library(FlyTac)
add_module_library(NEU)
add_module_library(Sensor)
add_module_library(TacView)

# Tools需要特殊处理
set(TOOLS_SOURCES
    ${PROJECT_SOURCE_DIR}/src/Tools/coordinate.cpp
    ${PROJECT_SOURCE_DIR}/src/Tools/extern.cpp
    ${PROJECT_SOURCE_DIR}/src/Tools/interface.cpp
    ${PROJECT_SOURCE_DIR}/src/Tools/tool_function.cpp
)
add_library(Tools STATIC ${TOOLS_SOURCES})
target_include_directories(Tools PUBLIC ${PROJECT_SOURCE_DIR}/src/Tools)
set_target_properties(Tools PROPERTIES POSITION_INDEPENDENT_CODE ON)

# 设置依赖关系
target_link_libraries(CombatSimulation PRIVATE FlyTac)
target_link_libraries(NEU PRIVATE CombatSimulation)
target_link_libraries(BlueDecision PRIVATE CombatSimulation)
target_link_libraries(Tools PRIVATE TacView)

# 设置构建类型
# if(NOT CMAKE_BUILD_TYPE)
#     set(CMAKE_BUILD_TYPE Release)
# endif()
# 强制 Debug 模式
set(CMAKE_BUILD_TYPE Debug)

# 创建输出目录
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/build/python_build/debug)
file(MAKE_DIRECTORY ${PROJECT_SOURCE_DIR}/build/python_build/release)

# 设置Python模块属性
pybind11_add_module(AirCombat_demo ${PROJECT_SOURCE_DIR}/src/AirCombat_demo.cpp)

# 指定自定义输出路径
set(CUSTOM_SO_PATH "/home/admin123/users/lc/HARL/harl/envs/custom_env")

# 配置输出目录
foreach(CONFIG DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
    string(TOLOWER ${CONFIG} CONFIG_LOWER)
    set_target_properties(AirCombat_demo PROPERTIES
        LIBRARY_OUTPUT_DIRECTORY_${CONFIG} ${CUSTOM_SO_PATH}
        OUTPUT_NAME_${CONFIG} "AirCombat_demo_hg"
        # 添加以下属性来移除版本号和平台标签
        SUFFIX ".so"
        PREFIX ""
    )
endforeach()

# 配置编译选项
target_compile_options(AirCombat_demo PRIVATE
    $<$<CONFIG:Debug>:-O0 -g -fno-inline>
    $<$<CONFIG:Release>:-O3 -DNDEBUG -flto>
)


# 链接所有需要的库到Python模块
target_link_libraries(AirCombat_demo PRIVATE
    BlueDecision
    NEU
    Sensor
    TacView
    Tools
    FlyTac
    CombatSimulation
    pybind11::module
    ${CMAKE_DL_LIBS}
)

