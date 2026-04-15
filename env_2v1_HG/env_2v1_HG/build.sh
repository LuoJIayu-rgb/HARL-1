#!/bin/bash

# 清理旧的build目录
rm -rf build/

# 创建新的build目录
mkdir build

# 进入build目录
cd build/

# 运行cmake配置
cmake ..

# 编译项目，使用8个并行作业
make -j8