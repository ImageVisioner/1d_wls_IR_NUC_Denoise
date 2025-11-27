# CMakeLists.txt
# 1D-WLS 去条纹算法 CMake 配置文件

cmake_minimum_required(VERSION 3.10)

# 项目名称和版本
project(d1_wls_destriping VERSION 1.0 LANGUAGES CXX)

# 设置C++标准
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找OpenCV库
find_package(OpenCV REQUIRED)

# 包含OpenCV头文件目录
include_directories(${OpenCV_INCLUDE_DIRS})

# 添加主程序可执行文件
add_executable(d1_wls_destriping
    main.cpp
    d1_wls_destriping.cpp
)

# 添加基准测试可执行文件
add_executable(benchmark
    benchmark.cpp
    d1_wls_destriping.cpp
)

# 链接OpenCV库
target_link_libraries(d1_wls_destriping ${OpenCV_LIBS})
target_link_libraries(benchmark ${OpenCV_LIBS})

# 输出编译信息
message(STATUS "OpenCV版本: ${OpenCV_VERSION}")
message(STATUS "OpenCV库: ${OpenCV_LIBS}")

# 编译选项
option(ENABLE_OPTIMIZATION "启用编译优化" ON)
if(ENABLE_OPTIMIZATION)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -flto")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -flto")
    message(STATUS "启用优化编译: -O3 -march=native -flto")
endif()

# 调试选项
option(ENABLE_DEBUG "启用调试信息" OFF)
if(ENABLE_DEBUG)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wall -Wextra")
    message(STATUS "启用调试编译")
endif()

