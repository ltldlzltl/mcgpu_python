cmake_minimum_required (VERSION 3.25)
project (MCGPU_PYTHON LANGUAGES CXX CUDA)

# 设置项目根目录（当前 CmakeLists.txt 所在目录）
set(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}")

#----------------------------------------------------------------------------------
# 全局配置
#----------------------------------------------------------------------------------

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON) # 强制要求执行 xx 标准

# 优化编译器选项
if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W3 /openmp")    # MSVC 内置支持 OpenMP
else()
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O3")
endif()

# 备用，Mac不需要此项，已自动连接。Linux上启用stdc++fs。
if(UNIX AND NOT APPLE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -lstdc++fs")
endif()

# 设置输出路径
if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_ROOT}/pymcgpu/native)
endif()
if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_ROOT}/pymcgpu/native)
endif()

#----------------------------------------------------------------------------------
# 链接环境
#----------------------------------------------------------------------------------

# find_package(OpenCV REQUIRED)
# find_package(OpenMP REQUIRED)
find_package(CUDAToolkit REQUIRED)
find_package(ZLIB REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter Development NumPy)

# CUDA samples 辅助头文件
include_directories(${PROJECT_ROOT}/3rdparty/cuda_samples)

add_subdirectory(src)

# 项目范围内的包含目录
target_include_directories(mcgpu PRIVATE
    "${PROJECT_ROOT}"
)

# # 链接 OpenCV 环境
# target_include_directories(mcgpu PRIVATE ${OpenCV_INCLUDE_DIRS})
# target_link_libraries(mcgpu PRIVATE ${OpenCV_LIBS})
# 
# # 链接 OpenMP 环境
# target_include_directories(mcgpu PRIVATE ${OpenMP_CXX_INCLUDE_DIRS})
# target_link_libraries(mcgpu PRIVATE
#     OpenMP::OpenMP_CXX
# )

# 链接 CUDA 环境
set(CMAKE_CUDA_ARCHITECTURES 75 80 86 89 90 120) # RTX 5090
target_compile_definitions(mcgpu PRIVATE USE_CUDA)
target_include_directories(mcgpu PRIVATE ${CUDAToolkit_INCLUDE_DIRS})
target_link_libraries(mcgpu PRIVATE
    CUDA::cudart
    CUDA::cufft
)

# 链接 zlib 环境
target_link_libraries(mcgpu PRIVATE 
    ZLIB::ZLIB
)

# 链接 Python 环境
# 无额外操作

#----------------------------------------------------------------------------------
# 开发中选项
#----------------------------------------------------------------------------------

option(ENABLE_TESTING "Enable testing" OFF)

#----------------------------------------------------------------------------------
# 输出配置信息
#----------------------------------------------------------------------------------

message(STATUS "\n--\n-- Final Message: ")
message(STATUS "CUDA Version: ${CUDAToolkit_VERSION} ; CUDA Architectures: ${CMAKE_CUDA_ARCHITECTURES}")
message(STATUS "OpenMP Version: ${OpenMP_CXX_VERSION}")
message(STATUS "OpenCV Version: ${OpenCV_VERSION}")
message(STATUS "\n--")