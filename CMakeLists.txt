cmake_minimum_required(VERSION 3.16)
project(CppKernel VERSION 1.0.0 LANGUAGES CXX)

# Auto-detect C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Try to set C++17, fall back to C++14 if not supported
include(CheckCXXCompilerFlag)
check_cxx_compiler_flag("-std=c++17" COMPILER_SUPPORTS_CXX17)
check_cxx_compiler_flag("-std=c++14" COMPILER_SUPPORTS_CXX14)

if(COMPILER_SUPPORTS_CXX17)
    set(CMAKE_CXX_STANDARD 17)
    message(STATUS "Using C++17 standard")
elseif(COMPILER_SUPPORTS_CXX14)
    set(CMAKE_CXX_STANDARD 14)
    message(STATUS "C++17 not supported, using C++14 standard")
else()
    message(FATAL_ERROR "Compiler must support C++14 or higher")
endif()

# Enable testing
enable_testing()

# Find required packages
find_package(Threads REQUIRED)

# Set compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -O2")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# Source files
set(SOURCES
    src/kernel.cpp
    src/device_drivers.cpp
    src/main.cpp
    src/terminal.cpp
)

# Header files
set(HEADERS
    include/kernel.hpp
    include/device_drivers.hpp
    include/terminal.hpp
)

# Create executable
add_executable(kernel_demo ${SOURCES} ${HEADERS})

# Link libraries
target_link_libraries(kernel_demo PRIVATE Threads::Threads)

# Set properties
set_target_properties(kernel_demo PROPERTIES
    OUTPUT_NAME "kernel_demo"
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Install target
install(TARGETS kernel_demo
    RUNTIME DESTINATION bin
)

# Create a library target for the kernel (optional)
add_library(kernel_lib STATIC ${SOURCES})
target_link_libraries(kernel_lib PRIVATE Threads::Threads)
target_include_directories(kernel_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Install library
install(TARGETS kernel_lib
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)

# Install headers
install(FILES ${HEADERS}
    DESTINATION include/kernel
)

# Create a simple test
add_executable(kernel_test src/minimal_test.cpp)
target_link_libraries(kernel_test PRIVATE Threads::Threads)

# Add test
add_test(NAME KernelTest COMMAND kernel_test)

# Print configuration info
message(STATUS "C++ Kernel Configuration:")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Compiler: ${CMAKE_CXX_COMPILER_ID}")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Threading: ${CMAKE_THREAD_LIBS_INIT}")
message(STATUS "  Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "  Source Directory: ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "  Include Directory: ${CMAKE_CURRENT_SOURCE_DIR}/include")

# Create a README for the build
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/README_BUILD.md.in
    ${CMAKE_BINARY_DIR}/README_BUILD.md
    @ONLY
)
