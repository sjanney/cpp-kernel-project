#ifndef DEVICE_DRIVERS_HPP
#define DEVICE_DRIVERS_HPP

#include "kernel.hpp"
#include <queue>
#include <random>
#include <thread>
#include <chrono>

// Console Device Driver
class ConsoleDriver : public DeviceDriver {
private:
    std::queue<char> inputBuffer;
    std::queue<char> outputBuffer;
    std::mutex bufferMutex;
    std::thread inputThread;
    std::thread outputThread;
    bool shouldStop;

public:
    ConsoleDriver();
    ~ConsoleDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    void simulateInput(const std::string& input);
    void processOutput();

private:
    void inputLoop();
    void outputLoop();
};

// Timer Device Driver
class TimerDriver : public DeviceDriver {
private:
    std::chrono::steady_clock::time_point lastTick;
    std::chrono::milliseconds interval;
    std::thread timerThread;
    bool shouldStop;
    std::function<void()> tickCallback;

public:
    TimerDriver(std::chrono::milliseconds interval = std::chrono::milliseconds(100));
    ~TimerDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    void setTickCallback(std::function<void()> callback);
    std::chrono::steady_clock::time_point getLastTick() const;

private:
    void timerLoop();
};

// Memory Device Driver (for memory-mapped I/O simulation)
class MemoryDriver : public DeviceDriver {
private:
    std::vector<uint8_t> memory;
    size_t memorySize;
    std::mutex memoryMutex;

public:
    MemoryDriver(size_t size = 1024);
    ~MemoryDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    void* getMemoryAddress() { return memory.data(); }
    size_t getMemorySize() const { return memorySize; }
    void clearMemory();
    void setMemoryValue(size_t offset, uint8_t value);
    uint8_t getMemoryValue(size_t offset) const;
};

// Network Device Driver (simulated)
class NetworkDriver : public DeviceDriver {
private:
    struct Packet {
        std::vector<uint8_t> data;
        std::string source;
        std::string destination;
        uint16_t port;
    };
    
    std::queue<Packet> receiveQueue;
    std::queue<Packet> transmitQueue;
    std::mutex queueMutex;
    std::string macAddress;
    std::string ipAddress;
    bool connected;

public:
    NetworkDriver();
    ~NetworkDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    bool connect(const std::string& ip, const std::string& gateway);
    void disconnect();
    bool isConnected() const { return connected; }
    
    // Network operations
    bool sendPacket(const std::string& destination, uint16_t port, const void* data, size_t size);
    bool receivePacket(std::string& source, uint16_t& port, void* buffer, size_t& size);
    
    // Simulate network activity
    void simulateNetworkTraffic();

private:
    void generateMacAddress();
    void generateIpAddress();
};

// Disk Device Driver (simulated)
class DiskDriver : public DeviceDriver {
private:
    struct DiskBlock {
        std::vector<uint8_t> data;
        bool dirty;
        uint64_t blockNumber;
    };
    
    std::map<uint64_t, DiskBlock> blocks;
    size_t blockSize;
    uint64_t totalBlocks;
    std::mutex diskMutex;
    std::string diskPath;
    bool mounted;

public:
    DiskDriver(size_t blockSize = 512, uint64_t totalBlocks = 1000000);
    ~DiskDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    // Disk operations
    bool mount(const std::string& path);
    void unmount();
    bool isMounted() const { return mounted; }
    
    bool readBlock(uint64_t blockNumber, void* buffer);
    bool writeBlock(uint64_t blockNumber, const void* buffer);
    bool formatDisk();
    
    // Disk information
    size_t getBlockSize() const { return blockSize; }
    uint64_t getTotalBlocks() const { return totalBlocks; }
    uint64_t getFreeBlocks() const;
    double getDiskUsage() const;

private:
    void initializeBlocks();
    void flushDirtyBlocks();
};

// Random Number Generator Device Driver
class RandomDriver : public DeviceDriver {
private:
    std::random_device rd;
    std::mt19937 gen;
    std::uniform_int_distribution<uint32_t> dist;
    std::mutex randomMutex;

public:
    RandomDriver();
    ~RandomDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    uint32_t getRandomUint32();
    int32_t getRandomInt32();
    double getRandomDouble();
    void seed(uint32_t seed);
};

// Sound Device Driver (simulated)
class SoundDriver : public DeviceDriver {
private:
    struct AudioSample {
        int16_t left;
        int16_t right;
    };
    
    std::queue<AudioSample> audioBuffer;
    size_t bufferSize;
    uint32_t sampleRate;
    uint8_t channels;
    std::mutex audioMutex;
    bool playing;
    std::thread audioThread;

public:
    SoundDriver(uint32_t sampleRate = 44100, uint8_t channels = 2);
    ~SoundDriver();
    
    bool initialize() override;
    void shutdown() override;
    int read(void* buffer, size_t count) override;
    int write(const void* buffer, size_t count) override;
    bool isReady() const override;
    
    // Audio operations
    bool play();
    void pause();
    void stop();
    bool isPlaying() const { return playing; }
    
    // Audio configuration
    void setSampleRate(uint32_t rate);
    void setChannels(uint8_t numChannels);
    void setBufferSize(size_t size);
    
    uint32_t getSampleRate() const { return sampleRate; }
    uint8_t getChannels() const { return channels; }
    size_t getBufferSize() const { return bufferSize; }

private:
    void audioLoop();
    void generateSilence();
};

#endif // DEVICE_DRIVERS_HPP
