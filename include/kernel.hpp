#ifndef KERNEL_HPP
#define KERNEL_HPP

#include <vector>
#include <map>
#include <queue>
#include <memory>
#include <functional>
#include <string>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <iostream>

// Forward declarations
class Process;
class MemoryManager;
class FileSystem;
class DeviceDriver;
class Scheduler;
class InterruptHandler;
class SystemCall;

// Kernel version and configuration
#define KERNEL_VERSION "1.0.0"
#define MAX_PROCESSES 256
#define MAX_MEMORY_PAGES 1024
#define PAGE_SIZE 4096
#define MAX_OPEN_FILES 64

// System call numbers
enum SystemCallNumber {
    SYS_FORK = 1,
    SYS_EXEC = 2,
    SYS_EXIT = 3,
    SYS_READ = 4,
    SYS_WRITE = 5,
    SYS_OPEN = 6,
    SYS_CLOSE = 7,
    SYS_BRK = 8,
    SYS_SLEEP = 9,
    SYS_GETPID = 10,
    SYS_KILL = 11,
    SYS_SIGNAL = 12
};

// Process states
enum ProcessState {
    PROCESS_NEW,
    PROCESS_READY,
    PROCESS_RUNNING,
    PROCESS_WAITING,
    PROCESS_TERMINATED
};

// Process priority levels
enum ProcessPriority {
    PRIORITY_LOW = 0,
    PRIORITY_NORMAL = 1,
    PRIORITY_HIGH = 2,
    PRIORITY_REALTIME = 3
};

// Memory protection flags
enum MemoryProtection {
    PROT_NONE = 0,
    PROT_READ = 1,
    PROT_WRITE = 2,
    PROT_EXEC = 4
};

// File access modes
enum FileAccessMode {
    O_RDONLY = 1,
    O_WRONLY = 2,
    O_RDWR = 3,
    O_CREAT = 4,
    O_TRUNC = 8,
    O_APPEND = 16
};

// Interrupt types
enum InterruptType {
    INT_TIMER = 0,
    INT_KEYBOARD = 1,
    INT_DISK = 2,
    INT_NETWORK = 3,
    INT_SYSCALL = 4
};

// Main Kernel class
class Kernel {
private:
    static Kernel* instance;
    std::unique_ptr<MemoryManager> memoryManager;
    std::unique_ptr<FileSystem> fileSystem;
    std::unique_ptr<Scheduler> scheduler;
    std::unique_ptr<InterruptHandler> interruptHandler;
    std::unique_ptr<SystemCall> systemCall;
    
    std::map<int, std::unique_ptr<Process>> processes;
    std::map<std::string, std::unique_ptr<DeviceDriver>> deviceDrivers;
    
    std::atomic<bool> running;
    std::mutex kernelMutex;
    std::condition_variable kernelCV;
    
    int nextProcessId;
    std::chrono::steady_clock::time_point bootTime;

public:
    Kernel();
    ~Kernel();
    
    // Singleton pattern
    static Kernel* getInstance();
    
    // Core kernel functions
    bool initialize();
    void run();
    void shutdown();
    
    // Process management
    int createProcess(const std::string& name, std::function<void()> entryPoint);
    bool terminateProcess(int pid);
    Process* getProcess(int pid);
    
    // Memory management
    void* allocateMemory(size_t size);
    bool freeMemory(void* ptr);
    
    // File system operations
    int openFile(const std::string& path, int flags);
    bool closeFile(int fd);
    ssize_t readFile(int fd, void* buffer, size_t count);
    ssize_t writeFile(int fd, const void* buffer, size_t count);
    
    // Device driver management
    bool registerDeviceDriver(const std::string& name, std::unique_ptr<DeviceDriver> driver);
    DeviceDriver* getDeviceDriver(const std::string& name);
    
    // System information
    std::string getKernelVersion() const;
    std::chrono::steady_clock::duration getUptime() const;
    size_t getProcessCount() const;
    size_t getMemoryUsage() const;
    
    // Interrupt handling
    void handleInterrupt(InterruptType type, int data);
    
    // System call interface
    int64_t handleSystemCall(SystemCallNumber syscall, int64_t arg1, int64_t arg2, int64_t arg3);
    
private:
    void initializeSubsystems();
    void cleanupSubsystems();
    void processSystemCalls();
    void handleTimerInterrupt();
};

// Process class
class Process {
private:
    int pid;
    std::string name;
    ProcessState state;
    ProcessPriority priority;
    std::function<void()> entryPoint;
    void* stackPointer;
    void* heapPointer;
    size_t stackSize;
    size_t heapSize;
    std::chrono::steady_clock::time_point creationTime;
    std::chrono::steady_clock::time_point lastRunTime;
    std::map<int, int> openFiles;

public:
    Process(int pid, const std::string& name, std::function<void()> entryPoint);
    ~Process();
    
    // Process control
    void start();
    void pause();
    void resume();
    void terminate();
    
    // State management
    ProcessState getState() const { return state; }
    void setState(ProcessState newState) { state = newState; }
    
    // Priority management
    ProcessPriority getPriority() const { return priority; }
    void setPriority(ProcessPriority newPriority) { priority = newPriority; }
    
    // Memory management
    void* getStackPointer() const { return stackPointer; }
    void* getHeapPointer() const { return heapPointer; }
    void setStackPointer(void* sp) { stackPointer = sp; }
    void setHeapPointer(void* hp) { heapPointer = hp; }
    
    // File management
    bool openFile(int fd, int fileDescriptor);
    bool closeFile(int fd);
    int getFileDescriptor(int fd);
    
    // Getters
    int getPid() const { return pid; }
    std::string getName() const { return name; }
    std::chrono::steady_clock::time_point getCreationTime() const { return creationTime; }
    std::chrono::steady_clock::time_point getLastRunTime() const { return lastRunTime; }
    void updateLastRunTime() { lastRunTime = std::chrono::steady_clock::now(); }
};

// Memory Manager class
class MemoryManager {
private:
    struct MemoryPage {
        void* address;
        size_t size;
        MemoryProtection protection;
        bool allocated;
        int processId;
    };
    
    std::vector<MemoryPage> pages;
    std::map<int, std::vector<void*>> processMemory;
    std::mutex memoryMutex;
    size_t totalMemory;
    size_t usedMemory;

public:
    MemoryManager(size_t totalMemorySize);
    ~MemoryManager();
    
    void* allocatePage(size_t size, int processId, MemoryProtection protection);
    bool freePage(void* address);
    bool protectPage(void* address, MemoryProtection protection);
    size_t getTotalMemory() const { return totalMemory; }
    size_t getUsedMemory() const { return usedMemory; }
    size_t getFreeMemory() const { return totalMemory - usedMemory; }
    
private:
    void initializePages();
    MemoryPage* findFreePage(size_t size);
};

// File System class
class FileSystem {
private:
    struct FileDescriptor {
        std::string path;
        int flags;
        size_t position;
        bool open;
    };
    
    std::map<int, FileDescriptor> openFiles;
    std::map<std::string, std::string> fileContents;
    std::mutex fsMutex;
    int nextFileDescriptor;

public:
    FileSystem();
    ~FileSystem();
    
    int openFile(const std::string& path, int flags);
    bool closeFile(int fd);
    ssize_t readFile(int fd, void* buffer, size_t count);
    ssize_t writeFile(int fd, const void* buffer, size_t count);
    bool createFile(const std::string& path);
    bool deleteFile(const std::string& path);
    
private:
    bool isValidFileDescriptor(int fd);
    void initializeRootDirectory();
};

// Device Driver base class
class DeviceDriver {
protected:
    std::string name;
    bool initialized;

public:
    DeviceDriver(const std::string& name);
    virtual ~DeviceDriver();
    
    virtual bool initialize() = 0;
    virtual void shutdown() = 0;
    virtual int read(void* buffer, size_t count) = 0;
    virtual int write(const void* buffer, size_t count) = 0;
    virtual bool isReady() const = 0;
    
    std::string getName() const { return name; }
    bool isInitialized() const { return initialized; }
};

// Scheduler class
class Scheduler {
private:
    std::vector<std::unique_ptr<Process>> readyQueue;
    std::vector<std::unique_ptr<Process>> waitingQueue;
    Process* currentProcess;
    std::mutex schedulerMutex;
    std::chrono::milliseconds timeSlice;

public:
    Scheduler();
    ~Scheduler();
    
    void addProcess(Process* process);
    void removeProcess(int pid);
    Process* getNextProcess();
    void yield();
    void sleep(int pid, std::chrono::milliseconds duration);
    void wake(int pid);
    
private:
    void sortReadyQueue();
    Process* findProcess(int pid);
};

// Interrupt Handler class
class InterruptHandler {
private:
    std::map<InterruptType, std::function<void(int)>> interruptHandlers;
    std::mutex interruptMutex;

public:
    InterruptHandler();
    ~InterruptHandler();
    
    void registerHandler(InterruptType type, std::function<void(int)> handler);
    void handleInterrupt(InterruptType type, int data);
    void enableInterrupts();
    void disableInterrupts();
};

// System Call handler class
class SystemCall {
private:
    std::map<SystemCallNumber, std::function<int64_t(int64_t, int64_t, int64_t)>> syscallHandlers;
    std::mutex syscallMutex;

public:
    SystemCall();
    ~SystemCall();
    
    void registerHandler(SystemCallNumber number, std::function<int64_t(int64_t, int64_t, int64_t)> handler);
    int64_t handleCall(SystemCallNumber number, int64_t arg1, int64_t arg2, int64_t arg3);
    
private:
    void initializeDefaultHandlers();
};

#endif // KERNEL_HPP
