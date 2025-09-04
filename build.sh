#!/bin/bash

# Build script for C++ Kernel Project
# Simple alternative to CMake and Make

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
CXX=${CXX:-g++}
CXXFLAGS_BASE="-Wall -Wextra -O2 -pthread"
DEBUG_FLAGS="-g -O0 -DDEBUG"
RELEASE_FLAGS="-O3 -DNDEBUG"
BUILD_DIR="build"
BIN_DIR="$BUILD_DIR/bin"
SRC_DIR="src"
INCLUDE_DIR="include"

# C++ standard detection
CXX_STANDARD=""

# Print colored output
print_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

print_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# Detect C++ standard support
detect_cpp_standard() {
    print_info "Detecting C++ standard support..."
    
    # Create a temporary test file
    cat > /tmp/cpp_test.cpp << 'EOF'
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <functional>

int main() {
    // Test C++17 features
    auto lambda = [](int x) { return x * 2; };
    std::unique_ptr<int> ptr = std::make_unique<int>(42);
    
    std::cout << "C++ test successful!" << std::endl;
    return 0;
}
EOF
    
    # Try C++17 first
    if $CXX -std=c++17 -o /tmp/cpp_test /tmp/cpp_test.cpp 2>/dev/null; then
        CXX_STANDARD="17"
        print_success "C++17 support detected"
    # Try C++14 as fallback
    elif $CXX -std=c++14 -o /tmp/cpp_test /tmp/cpp_test.cpp 2>/dev/null; then
        CXX_STANDARD="14"
        print_warning "C++17 not supported, using C++14"
    # Try C++11 as last resort
    elif $CXX -std=c++11 -o /tmp/cpp_test /tmp/cpp_test.cpp 2>/dev/null; then
        CXX_STANDARD="11"
        print_warning "C++14 not supported, using C++11"
    else
        print_error "No supported C++ standard found (need C++11 or higher)"
        rm -f /tmp/cpp_test /tmp/cpp_test.cpp
        exit 1
    fi
    
    # Cleanup
    rm -f /tmp/cpp_test /tmp/cpp_test.cpp
    
    # Set CXXFLAGS with detected standard
    CXXFLAGS="$CXXFLAGS_BASE -std=c++$CXX_STANDARD"
    print_info "Using C++$CXX_STANDARD standard"
}

# Check prerequisites
check_prerequisites() {
    print_info "Checking prerequisites..."
    
    # Check compiler
    if ! command -v $CXX &> /dev/null; then
        print_error "Compiler '$CXX' not found. Please install a C++11+ compatible compiler."
        exit 1
    fi
    
    # Detect C++ standard support
    detect_cpp_standard
    
    print_success "Prerequisites check passed"
}

# Create build directories
create_directories() {
    print_info "Creating build directories..."
    mkdir -p "$BUILD_DIR"
    mkdir -p "$BIN_DIR"
    print_success "Build directories created"
}

# Compile source files
compile_sources() {
    local build_type=$1
    local extra_flags=""
    
    case $build_type in
        debug)
            extra_flags="$DEBUG_FLAGS"
            print_info "Building in DEBUG mode..."
            ;;
        release)
            extra_flags="$RELEASE_FLAGS"
            print_info "Building in RELEASE mode..."
            ;;
        *)
            print_info "Building in DEFAULT mode..."
            ;;
    esac
    
    local all_flags="$CXXFLAGS $extra_flags"
    
    # Source files
    local sources=(
        "$SRC_DIR/kernel.cpp"
        "$SRC_DIR/device_drivers.cpp"
        "$SRC_DIR/main.cpp"
        "$SRC_DIR/terminal.cpp"
    )
    
    # Object files
    local objects=()
    
    # Compile each source file
    for src in "${sources[@]}"; do
        local obj="$BUILD_DIR/$(basename "$src" .cpp).o"
        objects+=("$obj")
        
        print_info "Compiling $src..."
        $CXX $all_flags -I"$INCLUDE_DIR" -c "$src" -o "$obj"
        
        if [ $? -eq 0 ]; then
            print_success "Compiled $src"
        else
            print_error "Failed to compile $src"
            exit 1
        fi
    done
    
    # Link executable
    print_info "Linking executable..."
    $CXX "${objects[@]}" -o "$BIN_DIR/kernel_demo" $all_flags
    
    if [ $? -eq 0 ]; then
        print_success "Linking completed"
    else
        print_error "Linking failed"
        exit 1
    fi
}

# Clean build files
clean_build() {
    print_info "Cleaning build files..."
    rm -rf "$BUILD_DIR"
    print_success "Build files cleaned"
}

# Run the demo
run_demo() {
    if [ -f "$BIN_DIR/kernel_demo" ]; then
        print_info "Running kernel demo..."
        echo "========================================"
        "$BIN_DIR/kernel_demo"
        echo "========================================"
        print_success "Demo completed"
    else
        print_error "Executable not found. Please build first."
        exit 1
    fi
}

# Show help
show_help() {
    echo "C++ Kernel Build Script"
    echo ""
    echo "Usage: $0 [OPTION]"
    echo ""
    echo "Options:"
    echo "  build     Build the project (default)"
    echo "  debug     Build in debug mode"
    echo "  release   Build in release mode"
    echo "  clean     Clean build files"
    echo "  run       Build and run the demo"
    echo "  help      Show this help message"
    echo ""
    echo "Project Structure:"
    echo "  Source files: $SRC_DIR/"
    echo "  Header files: $INCLUDE_DIR/"
    echo "  Build output: $BUILD_DIR/"
    echo ""
    echo "C++ Standard: Auto-detected (C++11, C++14, or C++17)"
    echo ""
    echo "Environment variables:"
    echo "  CXX        C++ compiler (default: g++)"
    echo "  CXXFLAGS   Additional compiler flags"
    echo ""
    echo "Examples:"
    echo "  $0              # Build in default mode"
    echo "  $0 debug        # Build in debug mode"
    echo "  $0 release      # Build in release mode"
    echo "  $0 clean        # Clean build files"
    echo "  $0 run          # Build and run"
    echo "  CXX=clang++ $0  # Use Clang compiler"
}

# Main function
main() {
    local action=${1:-build}
    
    case $action in
        build)
            check_prerequisites
            create_directories
            compile_sources
            print_success "Build completed successfully!"
            print_info "Executable: $BIN_DIR/kernel_demo"
            print_info "C++ Standard used: C++$CXX_STANDARD"
            ;;
        debug)
            check_prerequisites
            create_directories
            compile_sources debug
            print_success "Debug build completed successfully!"
            ;;
        release)
            check_prerequisites
            create_directories
            compile_sources release
            print_success "Release build completed successfully!"
            ;;
        clean)
            clean_build
            ;;
        run)
            check_prerequisites
            create_directories
            compile_sources
            run_demo
            ;;
        help)
            show_help
            ;;
        *)
            print_error "Unknown action: $action"
            echo ""
            show_help
            exit 1
            ;;
    esac
}

# Run main function with all arguments
main "$@"
