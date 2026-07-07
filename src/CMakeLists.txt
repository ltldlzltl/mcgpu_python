file(GLOB mcgpu_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cu"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_library(mcgpu SHARED ${mcgpu_SOURCES})

set_target_properties(mcgpu PROPERTIES
    DEBUG_POSTFIX "D"
)

# Include directories
target_include_directories(mcgpu
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)


add_library(PythonInterface
    SHARED
        python/python_parameter.cpp
        python/python_interface.cpp
)

# Set output name
set_target_properties(PythonInterface PROPERTIES
    OUTPUT_NAME "mcgpu_python"
    PREFIX ""
)

target_link_libraries(PythonInterface
    PUBLIC
        mcgpu
)

target_include_directories(PythonInterface
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CUDAToolkit_INCLUDE_DIRS}
        ${Python3_INCLUDE_DIRS}
        ${Python3_NumPy_INCLUDE_DIRS}
)

target_link_libraries(PythonInterface
    PRIVATE
        ${Python3_LIBRARIES}
)

if (ENABLE_TESTING)
    add_subdirectory(tests)
endif()