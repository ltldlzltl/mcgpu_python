cmake_minimum_required (VERSION 3.25)
project (mcgpu_python LANGUAGES CXX CUDA)

set (CMAKE_CUDA_ARCHITECTURES 75 80 86)
set (CMAKE_CXX_EXTENSIONS OFF)

find_package(CUDAToolkit 11.1 REQUIRED)
if (CUDAToolkit_FOUND)
    message(STATUS "CUDA found: ${CUDAToolkit_VERSION}")
    message(STATUS "CUDA include dirs: ${CUDAToolkit_INCLUDE_DIRS}")
    message(STATUS "CUDA libraries: ${CUDAToolkit_LIBRARY_DIR}")
    add_definitions(-DUSE_CUDA)
else()
    message(STATUS "CUDA not found")
endif()

# Find Python
set(Python3_FIND_VIRTUALENV FIRST)
find_package(Python3 REQUIRED COMPONENTS Interpreter Development NumPy)
# set(Python3_LIBRARY_RELEASE "D:/Anaconda3/libs/python39.lib")
set(PYTHONHOME ${Python3_LIBRARY_DIRS}/..)

message(STATUS "======== Python Configurations ========")
message(STATUS "Python3_EXECUTABLE: ${Python3_EXECUTABLE}")
message(STATUS "Python3_INCLUDE_DIRS: ${Python3_INCLUDE_DIRS}")
message(STATUS "Python3_LIBRARY_DIRS: ${Python3_LIBRARY_DIRS}")
message(STATUS "Python3_LIBRARIES: ${Python3_LIBRARIES}")
message(STATUS "Python3_VERSION: ${Python3_VERSION}")
message(STATUS "Python3_NumPy_INCLUDE_DIRS: ${Python3_NumPy_INCLUDE_DIRS}")
message(STATUS "PYTHONHOME: ${PYTHONHOME}")
message(STATUS "======================================")

if(MSVC)
    set(CXX_FLAGS "/EHsc")
    set(CMAKE_CXX_FLAGS_DEBUG "/Od /Zi")
    set(CMAKE_CXX_FLAGS_RELEASE "/O2 /DNDEBUG")
else()
    # 对于非MSVC编译器，保持原有的警告选项
    set(CXX_FLAGS "-Wall -Wextra -Wno-unused-parameter -fexceptions")
    set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")
endif()
message(STATUS "CXX_FLAGS: ${CXX_FLAGS}")


string(REPLACE ";" " " CMAKE_CXX_FLAGS "${CXX_FLAGS}")
if (NOT DEFINED CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
endif()
if (NOT DEFINED CMAKE_LIBRARY_OUTPUT_DIRECTORY)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
endif()
if (NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
endif()

include_directories (${CUDAToolkit_INCLUDE_DIRS} ${PROJECT_SOURCE_DIR}/depends/zlib/inc ${PROJECT_SOURCE_DIR}/depends/cuda_samples)
link_directories (${CUDAToolkit_LIBRARY_DIR} ${PROJECT_SOURCE_DIR}/depends/zlib/lib)
link_directories (${PROJECT_SOURCE_DIR}/lib/${CMAKE_BUILD_TYPE})

option(ENABLE_TESTING "Enable testing" ON)

add_subdirectory(src)