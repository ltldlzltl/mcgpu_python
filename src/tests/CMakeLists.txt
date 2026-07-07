add_executable(mcgpuE
    test_main.cpp
)

target_include_directories(mcgpuE
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CUDAToolkit_INCLUDE_DIRS}
        ${ZLIB_INCLUDE_DIRS}
)

set_target_properties(mcgpuE PROPERTIES
    DEBUG_POSTFIX "D"
)

target_link_libraries(mcgpuE PUBLIC
    mcgpu
)

add_executable(load_test
    ../file_io.cpp
    test_load_voxels.cpp
)

target_include_directories(load_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CUDAToolkit_INCLUDE_DIRS}
        ${ZLIB_INCLUDE_DIRS}
)

set_target_properties(load_test PROPERTIES
    DEBUG_POSTFIX "D"
)

target_link_libraries(load_test PUBLIC
    ZLIB::ZLIB
)