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
