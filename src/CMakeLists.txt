add_library(mcgpu SHARED 
    MCGPU2.cpp
    MCGPU2.h
    file_io.cpp
    file_io.h
    gpu_functions.cu
    gpu_functions.h
)

set_target_properties(mcgpu PROPERTIES
    DEBUG_POSTFIX "D"
)

target_compile_definitions(mcgpu PRIVATE
    DLL_EXPORTS
)

# Include directories
target_include_directories(mcgpu
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)

target_link_libraries(mcgpu PUBLIC
    zlibwapi
)

add_library(PythonInterface 
    SHARED 
        python_parameter.cpp
        python_interface.cpp
)

# Set output name to match expected import name
if (WIN32)
    set_target_properties(PythonInterface PROPERTIES
        OUTPUT_NAME "mcgpu_python"
        PREFIX ""
        SUFFIX ".pyd"
    )
else()
    set_target_properties(PythonInterface PROPERTIES
        OUTPUT_NAME "mcgpu_python"
        PREFIX ""
    )
endif()

target_compile_definitions(PythonInterface PRIVATE
    DLL_EXPORTS
)

target_link_libraries(PythonInterface
    PUBLIC
        mcgpu
)

target_include_directories(PythonInterface
    PRIVATE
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