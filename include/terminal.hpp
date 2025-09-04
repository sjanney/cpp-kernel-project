#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include "kernel.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include <deque>

// Terminal colors
namespace TerminalColors {
    const std::string RESET = "\033[0m";
    const std::string RED = "\033[31m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string BLUE = "\033[34m";
    const std::string MAGENTA = "\033[35m";
    const std::string CYAN = "\033[36m";
    const std::string WHITE = "\033[37m";
    const std::string BOLD = "\033[1m";
    const std::string DIM = "\033[2m";
}

// Virtual File System Entry
struct VFSEntry {
    enum Type { FILE, DIRECTORY, SYMLINK, DEVICE } type;
    std::string name;
    std::string path;
    std::vector<uint8_t> data;
    std::map<std::string, std::string> metadata;
    size_t size;
    time_t created;
    time_t modified;
    time_t accessed;
    uint16_t permissions;
    std::string owner;
    std::string group;
    
    VFSEntry(Type t = FILE, const std::string& n = "", const std::string& p = "");
    
    bool isDirectory() const { return type == DIRECTORY; }
    bool isFile() const { return type == FILE; }
    bool isSymlink() const { return type == SYMLINK; }
    bool isDevice() const { return type == DEVICE; }
    
    void updateAccessTime();
    void updateModifyTime();
    std::string getPermissionsString() const;
    std::string getSizeString() const;
    std::string getTimeString(time_t time) const;
};

// Virtual File System
class VirtualFileSystem {
private:
    std::map<std::string, std::unique_ptr<VFSEntry>> entries;
    std::string currentWorkingDirectory;
    std::string rootPath;
    std::mutex vfsMutex;
    
    // Mount points
    std::map<std::string, std::string> mountPoints;
    
    // File descriptors
    std::map<int, std::pair<std::string, size_t>> openFiles;
    int nextFileDescriptor;
    
public:
    VirtualFileSystem();
    ~VirtualFileSystem();
    
    // File operations
    bool createFile(const std::string& path, const std::vector<uint8_t>& data = {});
    bool createDirectory(const std::string& path);
    bool deleteEntry(const std::string& path);
    bool moveEntry(const std::string& from, const std::string& to);
    bool copyEntry(const std::string& from, const std::string& to);
    
    // File access
    int openFile(const std::string& path, int flags);
    bool closeFile(int fd);
    ssize_t readFile(int fd, void* buffer, size_t count);
    ssize_t writeFile(int fd, const void* buffer, size_t count);
    
    // Directory operations
    std::vector<std::string> listDirectory(const std::string& path);
    bool changeDirectory(const std::string& path);
    std::string getCurrentDirectory() const;
    std::string getAbsolutePath(const std::string& path) const;
    
    // VFS entry management
    VFSEntry* getEntry(const std::string& path);
    bool setEntryPermissions(const std::string& path, uint16_t permissions);
    bool setEntryOwner(const std::string& path, const std::string& owner, const std::string& group);
    
    // File system operations
    bool mount(const std::string& source, const std::string& target);
    bool unmount(const std::string& target);
    void format();
    size_t getTotalSize() const;
    size_t getUsedSize() const;
    
    // Utility functions
    std::string normalizePath(const std::string& path) const;
    std::string getParentDirectory(const std::string& path) const;
    std::string getFileName(const std::string& path) const;
    bool pathExists(const std::string& path) const;
    
private:
    void initializeDefaultStructure();
    std::string resolveSymlink(const std::string& path) const;
    bool createParentDirectories(const std::string& path);
    void updateParentTimes(const std::string& path);
};

// Terminal Command
struct TerminalCommand {
    std::string name;
    std::string description;
    std::string usage;
    std::function<int(const std::vector<std::string>&, VirtualFileSystem&)> handler;
    
    TerminalCommand() = default;
    TerminalCommand(const std::string& n, const std::string& desc, const std::string& u,
                   std::function<int(const std::vector<std::string>&, VirtualFileSystem&)> h);
};

// Terminal Frontend
class Terminal {
private:
    std::string prompt;
    std::deque<std::string> commandHistory;
    size_t historyIndex;
    std::map<std::string, TerminalCommand> commands;
    VirtualFileSystem& vfs;
    Kernel* kernel;
    bool running;
    
    // Terminal state
    std::string currentInput;
    size_t cursorPosition;
    std::string lastCommand;
    
    // Auto-completion
    std::vector<std::string> getCompletions(const std::string& partial);
    void showCompletions(const std::vector<std::string>& completions);
    
    // Command processing
    std::vector<std::string> parseCommand(const std::string& input);
    int executeCommand(const std::vector<std::string>& args);
    void registerBuiltinCommands();
    
    // Input handling
    void handleInput(char c);
    void handleSpecialKeys();
    void updateDisplay();
    void clearLine();
    
    // History management
    void addToHistory(const std::string& command);
    void navigateHistory(int direction);
    
    // Display functions
    void printPrompt();
    void printWelcome();
    void printHelp();
    
public:
    Terminal(VirtualFileSystem& filesystem, Kernel* k);
    ~Terminal();
    
    // Main terminal loop
    void run();
    void stop();
    
    // Command registration
    void registerCommand(const TerminalCommand& command);
    void unregisterCommand(const std::string& name);
    
    // Terminal control
    void setPrompt(const std::string& newPrompt);
    void clearScreen();
    void printStatus();
    
    // File system integration
    VirtualFileSystem& getFileSystem() { return vfs; }
    
    // Utility functions
    std::string getCurrentInput() const { return currentInput; }
    size_t getCursorPosition() const { return cursorPosition; }
    bool isRunning() const { return running; }
};

// Built-in command handlers
namespace TerminalCommands {
    int cmd_ls(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_cd(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_pwd(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_cat(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_echo(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_mkdir(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_rm(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_cp(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_mv(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_touch(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_chmod(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_chown(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_df(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_mount(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_umount(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_ps(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_kill(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_mem(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_clear(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_help(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_exit(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_history(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_alias(const std::vector<std::string>& args, VirtualFileSystem& vfs);
    int cmd_unalias(const std::vector<std::string>& args, VirtualFileSystem& vfs);
}

#endif // TERMINAL_HPP
