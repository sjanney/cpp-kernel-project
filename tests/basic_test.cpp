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
