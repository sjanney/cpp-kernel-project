#include "kernel.hpp"
#include "device_drivers.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <functional>
#include <string>
#include <vector>

// Demo process functions
void demoProcess1() {
    std::cout << "Demo Process 1: Starting..." << std::endl;
    
    // Simulate some work
    for (int i = 0; i < 5; ++i) {
        std::cout << "Demo Process 1: Working... " << i << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    
    std::cout << "Demo Process 1: Completed!" << std::endl;
}

void demoProcess2() {
    std::cout << "Demo Process 2: Starting..." << std::endl;
    
    // Simulate some work
    for (int i = 0; i < 3; ++i) {
        std::cout << "Demo Process 2: Working... " << i << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
    }
    
    std::cout << "Demo Process 2: Completed!" << std::endl;
}

void demoProcess3() {
    std::cout << "Demo Process 3: Starting..." << std::endl;
    
    // Simulate some work
    for (int i = 0; i < 4; ++i) {
        std::cout << "Demo Process 3: Working... " << i << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }
    
    std::cout << "Demo Process 3: Completed!" << std::endl;
}

// Memory stress test process
void memoryStressTest() {
    std::cout << "Memory Stress Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    std::vector<void*> allocations;
    
    // Allocate memory in chunks
    for (int i = 0; i < 10; ++i) {
        void* ptr = kernel->allocateMemory(1024 * 1024); // 1MB chunks
        if (ptr) {
            allocations.push_back(ptr);
            std::cout << "Memory Stress Test: Allocated 1MB chunk " << i << std::endl;
        } else {
            std::cout << "Memory Stress Test: Failed to allocate chunk " << i << std::endl;
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Free memory
    for (void* ptr : allocations) {
        kernel->freeMemory(ptr);
        std::cout << "Memory Stress Test: Freed 1MB chunk" << std::endl;
    }
    
    std::cout << "Memory Stress Test: Completed!" << std::endl;
}

// File system test process
void fileSystemTest() {
    std::cout << "File System Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    
    // Create and write to a file
    int fd = kernel->openFile("/test_file.txt", O_CREAT | O_WRONLY);
    if (fd >= 0) {
        std::string content = "Hello from the kernel file system!\nThis is a test file created by a user process.";
        kernel->writeFile(fd, content.c_str(), content.length());
        kernel->closeFile(fd);
        std::cout << "File System Test: Created and wrote to /test_file.txt" << std::endl;
    }
    
    // Read from the file
    fd = kernel->openFile("/test_file.txt", O_RDONLY);
    if (fd >= 0) {
        char buffer[256];
        ssize_t bytesRead = kernel->readFile(fd, buffer, sizeof(buffer) - 1);
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            std::cout << "File System Test: Read from file: " << buffer;
        }
        kernel->closeFile(fd);
    }
    
    std::cout << "File System Test: Completed!" << std::endl;
}

// Device driver test process
void deviceDriverTest() {
    std::cout << "Device Driver Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    
    // Test console driver
    auto consoleDriver = std::make_unique<ConsoleDriver>();
    if (kernel->registerDeviceDriver("console", std::move(consoleDriver))) {
        ConsoleDriver* console = static_cast<ConsoleDriver*>(kernel->getDeviceDriver("console"));
        if (console) {
            console->simulateInput("Hello from console driver!");
            std::cout << "Device Driver Test: Console driver working" << std::endl;
        }
    }
    
    // Test timer driver
    auto timerDriver = std::make_unique<TimerDriver>(std::chrono::milliseconds(500));
    if (kernel->registerDeviceDriver("timer", std::move(timerDriver))) {
        TimerDriver* timer = static_cast<TimerDriver*>(kernel->getDeviceDriver("timer"));
        if (timer) {
            timer->setTickCallback([]() {
                std::cout << "Device Driver Test: Timer tick received!" << std::endl;
            });
            std::cout << "Device Driver Test: Timer driver working" << std::endl;
        }
    }
    
    // Test memory driver
    auto memoryDriver = std::make_unique<MemoryDriver>(4096);
    if (kernel->registerDeviceDriver("memory", std::move(memoryDriver))) {
        MemoryDriver* memory = static_cast<MemoryDriver*>(kernel->getDeviceDriver("memory"));
        if (memory) {
            memory->setMemoryValue(0, 0x42);
            uint8_t value = memory->getMemoryValue(0);
            std::cout << "Device Driver Test: Memory driver working, value at 0: 0x" 
                      << std::hex << (int)value << std::dec << std::endl;
        }
    }
    
    // Test network driver
    auto networkDriver = std::make_unique<NetworkDriver>();
    if (kernel->registerDeviceDriver("network", std::move(networkDriver))) {
        NetworkDriver* network = static_cast<NetworkDriver*>(kernel->getDeviceDriver("network"));
        if (network) {
            network->connect("192.168.1.50", "192.168.1.1");
            network->simulateNetworkTraffic();
            std::cout << "Device Driver Test: Network driver working" << std::endl;
        }
    }
    
    // Test disk driver
    auto diskDriver = std::make_unique<DiskDriver>(512, 1000);
    if (kernel->registerDeviceDriver("disk", std::move(diskDriver))) {
        DiskDriver* disk = static_cast<DiskDriver*>(kernel->getDeviceDriver("disk"));
        if (disk) {
            disk->mount("/mnt/disk");
            std::cout << "Device Driver Test: Disk driver working, usage: " 
                      << disk->getDiskUsage() << "%" << std::endl;
        }
    }
    
    // Test random driver
    auto randomDriver = std::make_unique<RandomDriver>();
    if (kernel->registerDeviceDriver("random", std::move(randomDriver))) {
        RandomDriver* random = static_cast<RandomDriver*>(kernel->getDeviceDriver("random"));
        if (random) {
            std::cout << "Device Driver Test: Random driver working, value: " 
                      << random->getRandomUint32() << std::endl;
        }
    }
    
    // Test sound driver
    auto soundDriver = std::make_unique<SoundDriver>(44100, 2);
    if (kernel->registerDeviceDriver("sound", std::move(soundDriver))) {
        SoundDriver* sound = static_cast<SoundDriver*>(kernel->getDeviceDriver("sound"));
        if (sound) {
            sound->play();
            std::cout << "Device Driver Test: Sound driver working" << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            sound->stop();
        }
    }
    
    std::cout << "Device Driver Test: Completed!" << std::endl;
}

// System call test process
void systemCallTest() {
    std::cout << "System Call Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    
    // Test various system calls
    int64_t result;
    
    // Test SYS_GETPID
    result = kernel->handleSystemCall(SYS_GETPID, 0, 0, 0);
    std::cout << "System Call Test: SYS_GETPID returned: " << result << std::endl;
    
    // Test SYS_SLEEP
    std::cout << "System Call Test: Sleeping for 500ms..." << std::endl;
    result = kernel->handleSystemCall(SYS_SLEEP, 500, 0, 0);
    std::cout << "System Call Test: SYS_SLEEP returned: " << result << std::endl;
    
    // Test SYS_EXIT
    std::cout << "System Call Test: Testing SYS_EXIT..." << std::endl;
    result = kernel->handleSystemCall(SYS_EXIT, 0, 0, 0);
    
    std::cout << "System Call Test: Completed!" << std::endl;
}

// Interrupt test process
void interruptTest() {
    std::cout << "Interrupt Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    
    // Simulate various interrupts
    for (int i = 0; i < 5; ++i) {
        kernel->handleInterrupt(INT_TIMER, i);
        kernel->handleInterrupt(INT_KEYBOARD, 'A' + i);
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
    
    std::cout << "Interrupt Test: Completed!" << std::endl;
}

// Scheduler test process
void schedulerTest() {
    std::cout << "Scheduler Test: Starting..." << std::endl;
    
    Kernel* kernel = Kernel::getInstance();
    
    // Create multiple processes with different priorities
    std::vector<int> pids;
    
    // High priority process
    int pid1 = kernel->createProcess("HighPriority", demoProcess1);
    if (pid1 >= 0) {
        Process* process = kernel->getProcess(pid1);
        if (process) {
            process->setPriority(PRIORITY_HIGH);
        }
        pids.push_back(pid1);
    }
    
    // Normal priority process
    int pid2 = kernel->createProcess("NormalPriority", demoProcess2);
    if (pid2 >= 0) {
        pids.push_back(pid2);
    }
    
    // Low priority process
    int pid3 = kernel->createProcess("LowPriority", demoProcess3);
    if (pid3 >= 0) {
        Process* process = kernel->getProcess(pid3);
        if (process) {
            process->setPriority(PRIORITY_LOW);
        }
        pids.push_back(pid3);
    }
    
    // Let the scheduler work
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    // Terminate all processes
    for (int pid : pids) {
        kernel->terminateProcess(pid);
    }
    
    std::cout << "Scheduler Test: Completed!" << std::endl;
}

// Main demonstration function
void runKernelDemo() {
    std::cout << "=== C++ Kernel Demonstration ===" << std::endl;
    std::cout << "This demonstrates a versatile kernel with multiple features:" << std::endl;
    std::cout << "- Process management and scheduling" << std::endl;
    std::cout << "- Memory management with paging" << std::endl;
    std::cout << "- File system operations" << std::endl;
    std::cout << "- Device driver framework" << std::endl;
    std::cout << "- Interrupt handling" << std::endl;
    std::cout << "- System call interface" << std::endl;
    std::cout << "- Multi-threading and synchronization" << std::endl;
    std::cout << "=================================" << std::endl << std::endl;
    
    // Initialize the kernel
    Kernel* kernel = Kernel::getInstance();
    if (!kernel->initialize()) {
        std::cerr << "Failed to initialize kernel!" << std::endl;
        return;
    }
    
    std::cout << "Kernel initialized successfully!" << std::endl;
    std::cout << "Kernel version: " << kernel->getKernelVersion() << std::endl;
    std::cout << "Memory usage: " << kernel->getMemoryUsage() << " bytes" << std::endl;
    std::cout << "Process count: " << kernel->getProcessCount() << std::endl << std::endl;
    
    // Run various tests
    std::cout << "Running kernel tests..." << std::endl << std::endl;
    
    // Test 1: Basic process management
    std::cout << "Test 1: Basic Process Management" << std::endl;
    int demoPid = kernel->createProcess("DemoProcess", demoProcess1);
    if (demoPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        kernel->terminateProcess(demoPid);
    }
    std::cout << std::endl;
    
    // Test 2: Memory management
    std::cout << "Test 2: Memory Management" << std::endl;
    int memoryPid = kernel->createProcess("MemoryTest", memoryStressTest);
    if (memoryPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(3));
        kernel->terminateProcess(memoryPid);
    }
    std::cout << std::endl;
    
    // Test 3: File system
    std::cout << "Test 3: File System" << std::endl;
    int fsPid = kernel->createProcess("FileSystemTest", fileSystemTest);
    if (fsPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        kernel->terminateProcess(fsPid);
    }
    std::cout << std::endl;
    
    // Test 4: Device drivers
    std::cout << "Test 4: Device Drivers" << std::endl;
    int driverPid = kernel->createProcess("DeviceDriverTest", deviceDriverTest);
    if (driverPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(3));
        kernel->terminateProcess(driverPid);
    }
    std::cout << std::endl;
    
    // Test 5: System calls
    std::cout << "Test 5: System Calls" << std::endl;
    int syscallPid = kernel->createProcess("SystemCallTest", systemCallTest);
    if (syscallPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        kernel->terminateProcess(syscallPid);
    }
    std::cout << std::endl;
    
    // Test 6: Interrupt handling
    std::cout << "Test 6: Interrupt Handling" << std::endl;
    int interruptPid = kernel->createProcess("InterruptTest", interruptTest);
    if (interruptPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(2));
        kernel->terminateProcess(interruptPid);
    }
    std::cout << std::endl;
    
    // Test 7: Scheduler
    std::cout << "Test 7: Scheduler" << std::endl;
    int schedulerPid = kernel->createProcess("SchedulerTest", schedulerTest);
    if (schedulerPid >= 0) {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        kernel->terminateProcess(schedulerPid);
    }
    std::cout << std::endl;
    
    // Final status
    std::cout << "=== Final Kernel Status ===" << std::endl;
    std::cout << "Process count: " << kernel->getProcessCount() << std::endl;
    std::cout << "Memory usage: " << kernel->getMemoryUsage() << " bytes" << std::endl;
    
    auto uptime = kernel->getUptime();
    auto uptimeMs = std::chrono::duration_cast<std::chrono::milliseconds>(uptime);
    std::cout << "Uptime: " << uptimeMs.count() << "ms" << std::endl;
    
    // Shutdown the kernel
    std::cout << std::endl << "Shutting down kernel..." << std::endl;
    kernel->shutdown();
    
    std::cout << "Kernel demonstration completed!" << std::endl;
}

int main() {
    try {
        runKernelDemo();
    } catch (const std::exception& e) {
        std::cerr << "Exception in main: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "Unknown exception in main" << std::endl;
        return 1;
    }
    
    return 0;
}
