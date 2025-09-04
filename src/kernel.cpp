#include "kernel.hpp"
#include <algorithm>
#include <cstring>
#include <sstream>
#include <iomanip>

// Static instance
Kernel* Kernel::instance = nullptr;

// Kernel implementation
Kernel::Kernel() 
    : running(false), nextProcessId(1), bootTime(std::chrono::steady_clock::now()) {
    instance = this;
}

Kernel::~Kernel() {
    shutdown();
}

Kernel* Kernel::getInstance() {
    if (!instance) {
        instance = new Kernel();
    }
    return instance;
}

bool Kernel::initialize() {
    std::cout << "Initializing Kernel v" << KERNEL_VERSION << std::endl;
    
    try {
        initializeSubsystems();
        running = true;
        std::cout << "Kernel initialized successfully" << std::endl;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Failed to initialize kernel: " << e.what() << std::endl;
        return false;
    }
}

void Kernel::run() {
    std::cout << "Kernel starting..." << std::endl;
    
    while (running) {
        // Process system calls
        processSystemCalls();
        
        // Handle any pending interrupts
        // In a real kernel, this would be hardware-driven
        
        // Small delay to prevent busy waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    std::cout << "Kernel shutdown complete" << std::endl;
}

void Kernel::shutdown() {
    std::cout << "Shutting down kernel..." << std::endl;
    running = false;
    cleanupSubsystems();
}

void Kernel::initializeSubsystems() {
    // Initialize memory manager (1GB virtual memory)
    memoryManager = std::make_unique<MemoryManager>(1024 * 1024 * 1024);
    
    // Initialize file system
    fileSystem = std::make_unique<FileSystem>();
    
    // Initialize scheduler
    scheduler = std::make_unique<Scheduler>();
    
    // Initialize interrupt handler
    interruptHandler = std::make_unique<InterruptHandler>();
    
    // Initialize system call handler
    systemCall = std::make_unique<SystemCall>();
    
    std::cout << "All subsystems initialized" << std::endl;
}

void Kernel::cleanupSubsystems() {
    // Terminate all processes
    for (auto& [pid, process] : processes) {
        process->terminate();
    }
    processes.clear();
    
    // Shutdown subsystems
    if (scheduler) scheduler.reset();
    if (fileSystem) fileSystem.reset();
    if (memoryManager) memoryManager.reset();
    if (interruptHandler) interruptHandler.reset();
    if (systemCall) systemCall.reset();
    
    std::cout << "All subsystems cleaned up" << std::endl;
}

int Kernel::createProcess(const std::string& name, std::function<void()> entryPoint) {
    std::lock_guard<std::mutex> lock(kernelMutex);
    
    if (processes.size() >= MAX_PROCESSES) {
        std::cerr << "Maximum number of processes reached" << std::endl;
        return -1;
    }
    
    int pid = nextProcessId++;
    auto process = std::make_unique<Process>(pid, name, entryPoint);
    
    // Allocate initial memory for the process
    void* stack = memoryManager->allocatePage(PAGE_SIZE, pid, static_cast<MemoryProtection>(PROT_READ | PROT_WRITE));
    void* heap = memoryManager->allocatePage(PAGE_SIZE, pid, static_cast<MemoryProtection>(PROT_READ | PROT_WRITE));
    
    if (!stack || !heap) {
        std::cerr << "Failed to allocate memory for process " << name << std::endl;
        return -1;
    }
    
    process->setStackPointer(stack);
    process->setHeapPointer(heap);
    
    processes[pid] = std::move(process);
    scheduler->addProcess(processes[pid].get());
    
    std::cout << "Created process " << name << " with PID " << pid << std::endl;
    return pid;
}

bool Kernel::terminateProcess(int pid) {
    std::lock_guard<std::mutex> lock(kernelMutex);
    
    auto it = processes.find(pid);
    if (it == processes.end()) {
        return false;
    }
    
    it->second->terminate();
    scheduler->removeProcess(pid);
    
    // Free process memory
    Process* process = it->second.get();
    if (process->getStackPointer()) {
        memoryManager->freePage(process->getStackPointer());
    }
    if (process->getHeapPointer()) {
        memoryManager->freePage(process->getHeapPointer());
    }
    
    processes.erase(it);
    std::cout << "Terminated process with PID " << pid << std::endl;
    return true;
}

Process* Kernel::getProcess(int pid) {
    auto it = processes.find(pid);
    return (it != processes.end()) ? it->second.get() : nullptr;
}

void* Kernel::allocateMemory(size_t size) {
    return memoryManager->allocatePage(size, 0, static_cast<MemoryProtection>(PROT_READ | PROT_WRITE));
}

bool Kernel::freeMemory(void* ptr) {
    return memoryManager->freePage(ptr);
}

int Kernel::openFile(const std::string& path, int flags) {
    return fileSystem->openFile(path, flags);
}

bool Kernel::closeFile(int fd) {
    return fileSystem->closeFile(fd);
}

ssize_t Kernel::readFile(int fd, void* buffer, size_t count) {
    return fileSystem->readFile(fd, buffer, count);
}

ssize_t Kernel::writeFile(int fd, const void* buffer, size_t count) {
    return fileSystem->writeFile(fd, buffer, count);
}

bool Kernel::registerDeviceDriver(const std::string& name, std::unique_ptr<DeviceDriver> driver) {
    if (driver->initialize()) {
        deviceDrivers[name] = std::move(driver);
        std::cout << "Registered device driver: " << name << std::endl;
        return true;
    }
    return false;
}

DeviceDriver* Kernel::getDeviceDriver(const std::string& name) {
    auto it = deviceDrivers.find(name);
    return (it != deviceDrivers.end()) ? it->second.get() : nullptr;
}

std::string Kernel::getKernelVersion() const {
    return KERNEL_VERSION;
}

std::chrono::steady_clock::duration Kernel::getUptime() const {
    return std::chrono::steady_clock::now() - bootTime;
}

size_t Kernel::getProcessCount() const {
    return processes.size();
}

size_t Kernel::getMemoryUsage() const {
    return memoryManager ? memoryManager->getUsedMemory() : 0;
}

void Kernel::handleInterrupt(InterruptType type, int data) {
    if (interruptHandler) {
        interruptHandler->handleInterrupt(type, data);
    }
}

int64_t Kernel::handleSystemCall(SystemCallNumber syscall, int64_t arg1, int64_t arg2, int64_t arg3) {
    if (systemCall) {
        return systemCall->handleCall(syscall, arg1, arg2, arg3);
    }
    return -1;
}

void Kernel::processSystemCalls() {
    // In a real kernel, this would process system calls from user processes
    // For now, we'll just simulate some basic operations
}

void Kernel::handleTimerInterrupt() {
    // Handle timer interrupt for preemptive scheduling
    if (scheduler) {
        scheduler->yield();
    }
}

// Process implementation
Process::Process(int pid, const std::string& name, std::function<void()> entryPoint)
    : pid(pid), name(name), state(PROCESS_NEW), priority(PRIORITY_NORMAL),
      entryPoint(entryPoint), stackPointer(nullptr), heapPointer(nullptr),
      stackSize(PAGE_SIZE), heapSize(PAGE_SIZE),
      creationTime(std::chrono::steady_clock::now()),
      lastRunTime(std::chrono::steady_clock::now()) {
}

Process::~Process() {
    // Cleanup process resources
}

void Process::start() {
    if (state == PROCESS_NEW) {
        state = PROCESS_READY;
        std::cout << "Process " << name << " (PID: " << pid << ") started" << std::endl;
    }
}

void Process::pause() {
    if (state == PROCESS_RUNNING) {
        state = PROCESS_READY;
        std::cout << "Process " << name << " (PID: " << pid << ") paused" << std::endl;
    }
}

void Process::resume() {
    if (state == PROCESS_READY) {
        state = PROCESS_RUNNING;
        updateLastRunTime();
        std::cout << "Process " << name << " (PID: " << pid << ") resumed" << std::endl;
    }
}

void Process::terminate() {
    state = PROCESS_TERMINATED;
    std::cout << "Process " << name << " (PID: " << pid << ") terminated" << std::endl;
}

bool Process::openFile(int fd, int fileDescriptor) {
    openFiles[fd] = fileDescriptor;
    return true;
}

bool Process::closeFile(int fd) {
    auto it = openFiles.find(fd);
    if (it != openFiles.end()) {
        openFiles.erase(it);
        return true;
    }
    return false;
}

int Process::getFileDescriptor(int fd) {
    auto it = openFiles.find(fd);
    return (it != openFiles.end()) ? it->second : -1;
}

// Memory Manager implementation
MemoryManager::MemoryManager(size_t totalMemorySize)
    : totalMemory(totalMemorySize), usedMemory(0) {
    initializePages();
}

MemoryManager::~MemoryManager() {
    // Cleanup memory pages
}

void* MemoryManager::allocatePage(size_t size, int processId, MemoryProtection protection) {
    std::lock_guard<std::mutex> lock(memoryMutex);
    
    MemoryPage* page = findFreePage(size);
    if (!page) {
        std::cerr << "No free memory pages available" << std::endl;
        return nullptr;
    }
    
    page->allocated = true;
    page->processId = processId;
    page->protection = protection;
    usedMemory += size;
    
    processMemory[processId].push_back(page->address);
    
    std::cout << "Allocated " << size << " bytes for process " << processId << std::endl;
    return page->address;
}

bool MemoryManager::freePage(void* address) {
    std::lock_guard<std::mutex> lock(memoryMutex);
    
    for (auto& page : pages) {
        if (page.address == address && page.allocated) {
            page.allocated = false;
            page.processId = -1;
            usedMemory -= page.size;
            
            // Remove from process memory map
            for (auto& [pid, addresses] : processMemory) {
                auto it = std::find(addresses.begin(), addresses.end(), address);
                if (it != addresses.end()) {
                    addresses.erase(it);
                    break;
                }
            }
            
            std::cout << "Freed memory page at " << address << std::endl;
            return true;
        }
    }
    
    return false;
}

bool MemoryManager::protectPage(void* address, MemoryProtection protection) {
    std::lock_guard<std::mutex> lock(memoryMutex);
    
    for (auto& page : pages) {
        if (page.address == address && page.allocated) {
            page.protection = protection;
            return true;
        }
    }
    
    return false;
}

void MemoryManager::initializePages() {
    size_t numPages = totalMemory / PAGE_SIZE;
    pages.resize(numPages);
    
    for (size_t i = 0; i < numPages; ++i) {
        pages[i].address = reinterpret_cast<void*>(i * PAGE_SIZE);
        pages[i].size = PAGE_SIZE;
        pages[i].protection = PROT_NONE;
        pages[i].allocated = false;
        pages[i].processId = -1;
    }
    
    std::cout << "Initialized " << numPages << " memory pages" << std::endl;
}

MemoryManager::MemoryPage* MemoryManager::findFreePage(size_t size) {
    for (auto& page : pages) {
        if (!page.allocated && page.size >= size) {
            return &page;
        }
    }
    return nullptr;
}

// File System implementation
FileSystem::FileSystem() : nextFileDescriptor(0) {
    initializeRootDirectory();
}

FileSystem::~FileSystem() {
    // Cleanup file system
}

int FileSystem::openFile(const std::string& path, int flags) {
    std::lock_guard<std::mutex> lock(fsMutex);
    
    // Check if file exists or create if O_CREAT flag is set
    if (fileContents.find(path) == fileContents.end()) {
        if (flags & O_CREAT) {
            createFile(path);
        } else {
            return -1; // File not found
        }
    }
    
    int fd = nextFileDescriptor++;
    FileDescriptor fileDesc;
    fileDesc.path = path;
    fileDesc.flags = flags;
    fileDesc.position = 0;
    fileDesc.open = true;
    
    openFiles[fd] = fileDesc;
    
    std::cout << "Opened file " << path << " with fd " << fd << std::endl;
    return fd;
}

bool FileSystem::closeFile(int fd) {
    std::lock_guard<std::mutex> lock(fsMutex);
    
    auto it = openFiles.find(fd);
    if (it != openFiles.end()) {
        openFiles.erase(it);
        std::cout << "Closed file descriptor " << fd << std::endl;
        return true;
    }
    
    return false;
}

ssize_t FileSystem::readFile(int fd, void* buffer, size_t count) {
    std::lock_guard<std::mutex> lock(fsMutex);
    
    if (!isValidFileDescriptor(fd)) {
        return -1;
    }
    
    FileDescriptor& fileDesc = openFiles[fd];
    if (!(fileDesc.flags & O_RDONLY) && !(fileDesc.flags & O_RDWR)) {
        return -1; // File not opened for reading
    }
    
    auto it = fileContents.find(fileDesc.path);
    if (it == fileContents.end()) {
        return -1; // File not found
    }
    
    const std::string& content = it->second;
    size_t bytesToRead = std::min(count, content.length() - fileDesc.position);
    
    if (bytesToRead > 0) {
        std::memcpy(buffer, content.c_str() + fileDesc.position, bytesToRead);
        fileDesc.position += bytesToRead;
    }
    
    return bytesToRead;
}

ssize_t FileSystem::writeFile(int fd, const void* buffer, size_t count) {
    std::lock_guard<std::mutex> lock(fsMutex);
    
    if (!isValidFileDescriptor(fd)) {
        return -1;
    }
    
    FileDescriptor& fileDesc = openFiles[fd];
    if (!(fileDesc.flags & O_WRONLY) && !(fileDesc.flags & O_RDWR)) {
        return -1; // File not opened for writing
    }
    
    std::string& content = fileContents[fileDesc.path];
    
    if (fileDesc.flags & O_TRUNC) {
        content.clear();
        fileDesc.position = 0;
    }
    
    if (fileDesc.flags & O_APPEND) {
        fileDesc.position = content.length();
    }
    
    // Ensure content is large enough
    if (fileDesc.position + count > content.length()) {
        content.resize(fileDesc.position + count);
    }
    
    std::memcpy(&content[fileDesc.position], buffer, count);
    fileDesc.position += count;
    
    return count;
}

bool FileSystem::createFile(const std::string& path) {
    if (fileContents.find(path) == fileContents.end()) {
        fileContents[path] = "";
        std::cout << "Created file: " << path << std::endl;
        return true;
    }
    return false;
}

bool FileSystem::deleteFile(const std::string& path) {
    auto it = fileContents.find(path);
    if (it != fileContents.end()) {
        fileContents.erase(it);
        std::cout << "Deleted file: " << path << std::endl;
        return true;
    }
    return false;
}

bool FileSystem::isValidFileDescriptor(int fd) {
    return openFiles.find(fd) != openFiles.end() && openFiles[fd].open;
}

void FileSystem::initializeRootDirectory() {
    // Create some default files
    createFile("/etc/passwd");
    createFile("/etc/hosts");
    createFile("/proc/version");
    
    // Add some content to files
    fileContents["/proc/version"] = "Kernel v" KERNEL_VERSION " (C++ Implementation)";
    fileContents["/etc/hosts"] = "127.0.0.1 localhost\n::1 localhost";
    
    std::cout << "File system initialized with root directory" << std::endl;
}

// Device Driver implementation
DeviceDriver::DeviceDriver(const std::string& name) : name(name), initialized(false) {
}

DeviceDriver::~DeviceDriver() {
    // Don't call shutdown in destructor to avoid undefined behavior
    // Subclasses should handle their own cleanup
}

// Scheduler implementation
Scheduler::Scheduler() : currentProcess(nullptr), timeSlice(std::chrono::milliseconds(100)) {
}

Scheduler::~Scheduler() {
    // Cleanup scheduler
}

void Scheduler::addProcess(Process* process) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    
    if (process && process->getState() == PROCESS_READY) {
        readyQueue.push_back(std::unique_ptr<Process>(process));
        sortReadyQueue();
        std::cout << "Added process " << process->getName() << " to scheduler" << std::endl;
    }
}

void Scheduler::removeProcess(int pid) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    
    // Remove from ready queue
    readyQueue.erase(
        std::remove_if(readyQueue.begin(), readyQueue.end(),
            [pid](const std::unique_ptr<Process>& p) { return p->getPid() == pid; }),
        readyQueue.end()
    );
    
    // Remove from waiting queue
    waitingQueue.erase(
        std::remove_if(waitingQueue.begin(), waitingQueue.end(),
            [pid](const std::unique_ptr<Process>& p) { return p->getPid() == pid; }),
        waitingQueue.end()
    );
    
    if (currentProcess && currentProcess->getPid() == pid) {
        currentProcess = nullptr;
    }
}

Process* Scheduler::getNextProcess() {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    
    if (readyQueue.empty()) {
        return nullptr;
    }
    
    // Round-robin scheduling with priority
    if (currentProcess) {
        currentProcess->pause();
    }
    
    currentProcess = readyQueue.front().get();
    readyQueue.erase(readyQueue.begin());
    
    if (currentProcess) {
        currentProcess->resume();
    }
    
    return currentProcess;
}

void Scheduler::yield() {
    if (currentProcess) {
        currentProcess->pause();
        readyQueue.push_back(std::unique_ptr<Process>(currentProcess));
        currentProcess = nullptr;
    }
}

void Scheduler::sleep(int pid, std::chrono::milliseconds duration) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    
    Process* process = findProcess(pid);
    if (process) {
        process->setState(PROCESS_WAITING);
        waitingQueue.push_back(std::unique_ptr<Process>(process));
        
        // In a real kernel, this would use a timer to wake the process
        std::thread([this, pid, duration]() {
            std::this_thread::sleep_for(duration);
            wake(pid);
        }).detach();
    }
}

void Scheduler::wake(int pid) {
    std::lock_guard<std::mutex> lock(schedulerMutex);
    
    auto it = std::find_if(waitingQueue.begin(), waitingQueue.end(),
        [pid](const std::unique_ptr<Process>& p) { return p->getPid() == pid; });
    
    if (it != waitingQueue.end()) {
        (*it)->setState(PROCESS_READY);
        readyQueue.push_back(std::move(*it));
        waitingQueue.erase(it);
        sortReadyQueue();
    }
}

void Scheduler::sortReadyQueue() {
    std::sort(readyQueue.begin(), readyQueue.end(),
        [](const std::unique_ptr<Process>& a, const std::unique_ptr<Process>& b) {
            return a->getPriority() > b->getPriority();
        });
}

Process* Scheduler::findProcess(int pid) {
    for (auto& process : readyQueue) {
        if (process->getPid() == pid) return process.get();
    }
    for (auto& process : waitingQueue) {
        if (process->getPid() == pid) return process.get();
    }
    return nullptr;
}

// Interrupt Handler implementation
InterruptHandler::InterruptHandler() {
    // Register default interrupt handlers
    registerHandler(INT_TIMER, [](int data) {
        std::cout << "Timer interrupt received: " << data << std::endl;
    });
    
    registerHandler(INT_KEYBOARD, [](int data) {
        std::cout << "Keyboard interrupt received: " << data << std::endl;
    });
}

InterruptHandler::~InterruptHandler() {
    // Cleanup interrupt handlers
}

void InterruptHandler::registerHandler(InterruptType type, std::function<void(int)> handler) {
    std::lock_guard<std::mutex> lock(interruptMutex);
    interruptHandlers[type] = handler;
}

void InterruptHandler::handleInterrupt(InterruptType type, int data) {
    std::lock_guard<std::mutex> lock(interruptMutex);
    
    auto it = interruptHandlers.find(type);
    if (it != interruptHandlers.end()) {
        it->second(data);
    } else {
        std::cout << "Unhandled interrupt type: " << type << std::endl;
    }
}

void InterruptHandler::enableInterrupts() {
    std::cout << "Interrupts enabled" << std::endl;
}

void InterruptHandler::disableInterrupts() {
    std::cout << "Interrupts disabled" << std::endl;
}

// System Call implementation
SystemCall::SystemCall() {
    initializeDefaultHandlers();
}

SystemCall::~SystemCall() {
    // Cleanup system call handlers
}

void SystemCall::registerHandler(SystemCallNumber number, std::function<int64_t(int64_t, int64_t, int64_t)> handler) {
    std::lock_guard<std::mutex> lock(syscallMutex);
    syscallHandlers[number] = handler;
}

int64_t SystemCall::handleCall(SystemCallNumber number, int64_t arg1, int64_t arg2, int64_t arg3) {
    std::lock_guard<std::mutex> lock(syscallMutex);
    
    auto it = syscallHandlers.find(number);
    if (it != syscallHandlers.end()) {
        return it->second(arg1, arg2, arg3);
    }
    
    std::cerr << "Unhandled system call: " << number << std::endl;
    return -1;
}

void SystemCall::initializeDefaultHandlers() {
    // Register default system call handlers
    registerHandler(SYS_GETPID, [](int64_t, int64_t, int64_t) -> int64_t {
        // In a real kernel, this would return the current process ID
        return 1; // Dummy PID
    });
    
    registerHandler(SYS_SLEEP, [](int64_t arg1, int64_t, int64_t) -> int64_t {
        std::this_thread::sleep_for(std::chrono::milliseconds(arg1));
        return 0;
    });
    
    registerHandler(SYS_EXIT, [](int64_t arg1, int64_t, int64_t) -> int64_t {
        // In a real kernel, this would terminate the current process
        std::cout << "Process exiting with code: " << arg1 << std::endl;
        return 0;
    });
    
    std::cout << "System call handlers initialized" << std::endl;
}
