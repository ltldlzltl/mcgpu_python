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

add_executable(mcgpuE
    test_main.cpp
)

set_target_properties(mcgpuE PROPERTIES
    DEBUG_POSTFIX "D"
)

target_link_libraries(mcgpuE PUBLIC
    mcgpu
)

add_executable(load_test
    file_io.cpp
    test_load_voxels.cpp
)

set_target_properties(load_test PROPERTIES
    DEBUG_POSTFIX "D"
)

target_link_libraries(load_test PUBLIC
    zlibwapi
)