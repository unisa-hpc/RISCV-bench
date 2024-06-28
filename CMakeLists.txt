cmake_minimum_required(VERSION 3.5)
project(riscv-bench)

# set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${PROJECT_SOURCE_DIR}/cmake)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "CMake Build Type" FORCE)
endif()

if(CMAKE_GENERATOR STREQUAL "Ninja")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fdiagnostics-color=always")
endif()

option(SYCL_IMPL "AdaptiveCpp | DPCPP" DPCPP)

if(SYCL_IMPL STREQUAL "AdaptiveCpp")
    find_package(AdaptiveCpp CONFIG REQUIRED)
elseif(SYCL_IMPL STREQUAL "DPCPP")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsycl")
endif()

include_directories(${CMAKE_SOURCE_DIR}/global)

# option(ENABLED_TIME_EVENT_PROFILING "Enable time profiling with sycl event" OFF)
option(ENABLE_RISCV_BENCH "Enable riscv" OFF)

option(SINGLE_CORE "Enable single core" OFF)
option(MULTI_CORE "Enable multi core" OFF)


# TODO: add two flow for the different compilers (clang/gcc) to specify the correct flags for vectorization
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

set(benchmarks
    src/axpy/cpp/axpy.cpp
    src/blackscholes/cpp/blackscholes.cpp

    src/jacobi-2d/cpp/jacobi-2d.cpp
    src/particlefilter/cpp/particlefilter.cpp

    src/pathfinder/cpp/pathfinder.cpp
    # src/canneal/cpp/canneal.cpp
    src/streamcluster/cpp/streamcluster.cpp
    # src/swaptions/cpp/swaptions.cpp
    src/TSVC/cpp/tsvc-old.cpp
    src/Needleman-Wunsch/cpp/nw.cpp
)

if(ENABLE_SYCL)
    set(sycl_benchmarks
        src/axpy/sycl/axpy.cpp
        src/blackscholes/sycl/blackscholes.cpp
        src/jacobi-2d/sycl/jacobi-2d.cpp
        src/particlefilter/sycl/particlefilter.cpp
        src/pathfinder/sycl/pathfinder.cpp
        src/streamcluster/sycl/streamcluster.cpp
        #Todo: add sycl code for nw.cpp
    )
endif()

if(ENABLE_SYCL)
    # Setting variables
    foreach(benchmark IN LISTS sycl_benchmarks)
        get_filename_component(target ${benchmark} NAME_WE)
        get_filename_component(FILE_DIR ${benchmark} DIRECTORY)

        # Add all .cpp files in the cpp directory to a variable
        file(GLOB SOURCES ${FILE_DIR}/*.cpp)

        # Add all .hpp files in the cpp directory to a variable
        file(GLOB HEADERS ${FILE_DIR}/*.h)
        add_executable(${target} ${SOURCES} ${HEADERS})

        if(ENABLE_RISCV_BENCH)
            target_compile_definitions(${target} PRIVATE RISCV_BENCH)
        endif()

        if(SINGLE_CORE)
            target_compile_definitions(${target} PRIVATE SINGLE_CORE)
        endif(SINGLE_CORE)
        
        if(MULTI_CORE)
            target_compile_definitions(${target} PRIVATE MULTI_CORE)
        endif(MULTI_CORE)


        if(ENABLE_FAST_EXP)
            target_compile_definitions(${target} PRIVATE AX_EXP)
        endif()

        install(TARGETS ${target} RUNTIME DESTINATION bin/benchmarks/)
        get_filename_component(dir ${benchmark} DIRECTORY)
        set_property(TARGET ${target} PROPERTY FOLDER ${dir})
    endforeach(benchmark)
else()
    # Setting variables
    foreach(benchmark IN LISTS benchmarks)
        get_filename_component(target ${benchmark} NAME_WE)
        get_filename_component(FILE_DIR ${benchmark} DIRECTORY)

        # Add all .cpp files in the cpp directory to a variable
        file(GLOB SOURCES ${FILE_DIR}/*.cpp)

        # Add all .hpp files in the cpp directory to a variable
        file(GLOB HEADERS ${FILE_DIR}/*.h)
        add_executable(${target} ${SOURCES} ${HEADERS})

        if(RISCV_BENCH)
            target_compile_definitions(${target} PRIVATE RISCV_BENCH)
        endif()

        if(SINGLE_CORE)
            target_compile_definitions(${target} PRIVATE SINGLE_CORE)
        endif(SINGLE_CORE)

        if(MULTI_CORE)
            target_compile_definitions(${target} PRIVATE MULTI_CORE)
        endif(MULTI_CORE)

        if(ENABLE_FAST_EXP)
            target_compile_definitions(${target} PRIVATE AX_EXP)
        endif()

        install(TARGETS ${target} RUNTIME DESTINATION bin/benchmarks/)
        get_filename_component(dir ${benchmark} DIRECTORY)
        set_property(TARGET ${target} PROPERTY FOLDER ${dir})
    endforeach(benchmark)
endif()

# The "compiletime" target should only be used in the context of the compile time evaluation script
# set_target_properties(compiletime PROPERTIES EXCLUDE_FROM_ALL 1)

# install(PROGRAMS bin/run-suite DESTINATION bin/)