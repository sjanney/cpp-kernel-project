#!/bin/bash

# Setup script for C++ Kernel Project
# Initializes the project structure and creates necessary directories

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Project configuration
PROJECT_NAME="cpp-kernel-project"
PROJECT_VERSION="1.0.0"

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

# Show banner
show_banner() {
    echo "=========================================="
    echo "  C++ Kernel Project Setup"
    echo "  Version: $PROJECT_VERSION"
    echo "=========================================="
    echo ""
}

# Check system requirements
check_requirements() {
    print_info "Checking system requirements..."
    
    # Check for C++ compiler
    if command -v g++ &> /dev/null; then
        CXX="g++"
        print_success "Found GCC compiler: $(g++ --version | head -n1)"
    elif command -v clang++ &> /dev/null; then
        CXX="clang++"
        print_success "Found Clang compiler: $(clang++ --version | head -n1)"
    else
        print_error "No C++ compiler found. Please install GCC or Clang."
        exit 1
    fi
    
    # Check C++17 support with better detection
    print_info "Checking C++17 support..."
    
    # Create a temporary test file
    cat > /tmp/cpp17_test.cpp << 'EOF'
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>
#include <functional>

int main() {
    // Test C++17 features
    auto lambda = [](int x) { return x * 2; };
    std::unique_ptr<int> ptr = std::make_unique<int>(42);
    
    std::cout << "C++17 test successful!" << std::endl;
    return 0;
}
EOF
    
    # Try to compile with C++17
    if $CXX -std=c++17 -o /tmp/cpp17_test /tmp/cpp17_test.cpp 2>/dev/null; then
        print_success "C++17 support confirmed"
        rm -f /tmp/cpp17_test /tmp/cpp17_test.cpp
    else
        # Try with C++14 as fallback
        print_warning "C++17 not supported, trying C++14..."
        if $CXX -std=c++14 -o /tmp/cpp17_test /tmp/cpp17_test.cpp 2>/dev/null; then
            print_success "C++14 support confirmed (will use C++14)"
            rm -f /tmp/cpp17_test /tmp/cpp17_test.cpp
            # Update project files to use C++14
            update_to_cpp14
        else
            print_error "Compiler doesn't support C++14 or C++17"
            rm -f /tmp/cpp17_test /tmp/cpp17_test.cpp
            exit 1
        fi
    fi
    
    # Check for CMake
    if command -v cmake &> /dev/null; then
        print_success "Found CMake: $(cmake --version | head -n1)"
    else
        print_warning "CMake not found. You can still use Makefile or build script."
    fi
    
    # Check for Make
    if command -v make &> /dev/null; then
        print_success "Found Make: $(make --version | head -n1)"
    else
        print_warning "Make not found. You can still use CMake or build script."
    fi
}

# Update project files to use C++14 instead of C++17
update_to_cpp14() {
    print_info "Updating project files to use C++14..."
    
    # Update CMakeLists.txt
    if [ -f "CMakeLists.txt" ]; then
        sed -i.bak 's/set(CMAKE_CXX_STANDARD 17)/set(CMAKE_CXX_STANDARD 14)/' CMakeLists.txt
        print_success "Updated CMakeLists.txt to use C++14"
    fi
    
    # Update Makefile
    if [ -f "Makefile" ]; then
        sed -i.bak 's/-std=c++17/-std=c++14/' Makefile
        print_success "Updated Makefile to use C++14"
    fi
    
    # Update build.sh
    if [ -f "build.sh" ]; then
        sed -i.bak 's/-std=c++17/-std=c++14/' build.sh
        print_success "Updated build.sh to use C++14"
    fi
    
    # Update project.json
    if [ -f "project.json" ]; then
        sed -i.bak 's/"standard": "C++17"/"standard": "C++14"/' project.json
        print_success "Updated project.json to use C++14"
    fi
    
    print_warning "Note: Some C++17 features may not be available with C++14"
}

# Create project structure
create_structure() {
    print_info "Creating project structure..."
    
    # Create directories
    mkdir -p src
    mkdir -p include
    mkdir -p build
    mkdir -p docs
    mkdir -p examples
    mkdir -p tests
    
    print_success "Project directories created"
}

# Verify file structure
verify_structure() {
    print_info "Verifying project structure..."
    
    local required_files=(
        "src/kernel.cpp"
        "src/device_drivers.cpp"
        "src/main.cpp"
        "include/kernel.hpp"
        "include/device_drivers.hpp"
        "CMakeLists.txt"
        "Makefile"
        "build.sh"
        "README.md"
    )
    
    local missing_files=()
    
    for file in "${required_files[@]}"; do
        if [ ! -f "$file" ]; then
            missing_files+=("$file")
        fi
    done
    
    if [ ${#missing_files[@]} -eq 0 ]; then
        print_success "All required files present"
    else
        print_warning "Missing files:"
        for file in "${missing_files[@]}"; do
            echo "  - $file"
        done
    fi
}

# Create example files
create_examples() {
    print_info "Creating example files..."
    
    # Create a simple example
    cat > examples/simple_kernel_usage.cpp << 'EOF'
#include "../include/kernel.hpp"
#include <iostream>

int main() {
    // Get kernel instance
    Kernel* kernel = Kernel::getInstance();
    
    // Initialize kernel
    if (!kernel->initialize()) {
        std::cerr << "Failed to initialize kernel" << std::endl;
        return 1;
    }
    
    // Create a simple process
    int pid = kernel->createProcess("ExampleProcess", []() {
        std::cout << "Hello from example process!" << std::endl;
    });
    
    if (pid >= 0) {
        std::cout << "Created process with PID: " << pid << std::endl;
        
        // Wait a bit and then terminate
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        kernel->terminateProcess(pid);
    }
    
    // Shutdown kernel
    kernel->shutdown();
    
    return 0;
}
EOF

    print_success "Example files created"
}

# Create test files
create_tests() {
    print_info "Creating test files..."
    
    # Create a basic test
    cat > tests/basic_test.cpp << 'EOF'
#include "../include/kernel.hpp"
#include <cassert>
#include <iostream>

void test_kernel_initialization() {
    Kernel* kernel = Kernel::getInstance();
    assert(kernel != nullptr);
    std::cout << "✓ Kernel instance created" << std::endl;
}

void test_process_creation() {
    Kernel* kernel = Kernel::getInstance();
    int pid = kernel->createProcess("TestProcess", []() {
        // Empty process
    });
    assert(pid >= 0);
    std::cout << "✓ Process creation test passed" << std::endl;
    
    // Cleanup
    kernel->terminateProcess(pid);
}

int main() {
    std::cout << "Running basic kernel tests..." << std::endl;
    
    test_kernel_initialization();
    test_process_creation();
    
    std::cout << "All basic tests passed!" << std::endl;
    return 0;
}
EOF

    print_success "Test files created"
}

# Show next steps
show_next_steps() {
    echo ""
    echo "=========================================="
    echo "  Setup Complete!"
    echo "=========================================="
    echo ""
    echo "Your C++ Kernel Project is ready!"
    echo ""
    echo "Next steps:"
    echo "  1. Build the project:"
    echo "     ./build.sh"
    echo "     or"
    echo "     make"
    echo "     or"
    echo "     cmake build && cd build && make"
    echo ""
    echo "  2. Run the demo:"
    echo "     ./build.sh run"
    echo ""
    echo "  3. Explore the code:"
    echo "     - Source files: src/"
    echo "     - Headers: include/"
    echo "     - Documentation: README.md"
    echo ""
    echo "  4. Run tests:"
    echo "     make test"
    echo ""
    echo "Happy kernel hacking! 🐧"
    echo ""
}

# Main setup function
main() {
    show_banner
    check_requirements
    create_structure
    verify_structure
    create_examples
    create_tests
    show_next_steps
}

# Run setup
main "$@"
