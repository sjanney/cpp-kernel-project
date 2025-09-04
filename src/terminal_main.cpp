#include "terminal.hpp"
#include "kernel.hpp"
#include <iostream>
#include <memory>
#include <thread>
#include <chrono>

int main() {
    std::cout << "=== C++ Kernel with Terminal Frontend ===" << std::endl;
    std::cout << "Initializing kernel and virtual filesystem..." << std::endl;
    
    try {
        // Initialize the kernel
        Kernel* kernel = Kernel::getInstance();
        if (!kernel->initialize()) {
            std::cerr << "Failed to initialize kernel!" << std::endl;
            return 1;
        }
        
        std::cout << "Kernel initialized successfully!" << std::endl;
        
        // Create virtual filesystem
        auto vfs = std::make_unique<VirtualFileSystem>();
        std::cout << "Virtual filesystem initialized!" << std::endl;
        
        // Show filesystem status
        std::cout << "Filesystem size: " << vfs->getTotalSize() / (1024 * 1024) << " MB" << std::endl;
        std::cout << "Used space: " << vfs->getUsedSize() << " bytes" << std::endl;
        std::cout << "Current directory: " << vfs->getCurrentDirectory() << std::endl;
        
        // Show some example files
        std::cout << "\nExample files in /home/user:" << std::endl;
        std::vector<std::string> homeFiles = vfs->listDirectory("/home/user");
        for (const auto& file : homeFiles) {
            std::cout << "  - " << file << std::endl;
        }
        
        std::cout << "\nStarting terminal..." << std::endl;
        std::cout << "========================================" << std::endl;
        
        // Create and run terminal
        Terminal terminal(*vfs, kernel);
        
        // Run terminal in a separate thread so we can also run kernel operations
        std::thread terminalThread([&terminal]() {
            terminal.run();
        });
        
        // Run kernel operations in main thread
        std::thread kernelThread([kernel]() {
            // Simulate some kernel background operations
            for (int i = 0; i < 10; ++i) {
                std::this_thread::sleep_for(std::chrono::seconds(5));
                
                // Create a background process
                int pid = kernel->createProcess("BackgroundProcess" + std::to_string(i), [i]() {
                    std::cout << "Background process " << i << " running..." << std::endl;
                    std::this_thread::sleep_for(std::chrono::seconds(2));
                });
                
                if (pid >= 0) {
                    std::cout << "Created background process with PID: " << pid << std::endl;
                    
                    // Terminate after a short time
                    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
                    kernel->terminateProcess(pid);
                }
            }
        });
        
        // Wait for terminal to finish
        terminalThread.join();
        
        // Cleanup
        kernel->shutdown();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Kernel terminal session ended." << std::endl;
    return 0;
}
