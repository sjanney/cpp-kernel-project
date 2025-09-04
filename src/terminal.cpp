#include "terminal.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <chrono>
#include <thread>
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>

// VFSEntry implementation
VFSEntry::VFSEntry(Type t, const std::string& n, const std::string& p)
    : type(t), name(n), path(p), size(0), created(std::time(nullptr)),
      modified(std::time(nullptr)), accessed(std::time(nullptr)),
      permissions(0644), owner("root"), group("root") {
    
    if (type == DIRECTORY) {
        permissions = 0755;
    }
}

void VFSEntry::updateAccessTime() {
    accessed = std::time(nullptr);
}

void VFSEntry::updateModifyTime() {
    modified = std::time(nullptr);
    updateAccessTime();
}

std::string VFSEntry::getPermissionsString() const {
    std::string perms = type == DIRECTORY ? "d" : "-";
    
    perms += (permissions & 0400) ? "r" : "-";
    perms += (permissions & 0200) ? "w" : "-";
    perms += (permissions & 0100) ? "x" : "-";
    perms += (permissions & 0040) ? "r" : "-";
    perms += (permissions & 0020) ? "w" : "-";
    perms += (permissions & 0010) ? "x" : "-";
    perms += (permissions & 0004) ? "r" : "-";
    perms += (permissions & 0002) ? "w" : "-";
    perms += (permissions & 0001) ? "x" : "-";
    
    return perms;
}

std::string VFSEntry::getSizeString() const {
    if (type == DIRECTORY) return "<DIR>";
    
    const char* units[] = {"B", "KB", "MB", "GB"};
    size_t size = this->size;
    int unit = 0;
    
    while (size >= 1024 && unit < 3) {
        size /= 1024;
        unit++;
    }
    
    std::ostringstream oss;
    if (unit == 0) {
        oss << size << " " << units[unit];
    } else {
        oss << size << "." << std::setw(2) << std::setfill('0') 
            << (this->size % (1024 * (1 << (unit * 10))) / (1024 * (1 << ((unit - 1) * 10)))) 
            << " " << units[unit];
    }
    
    return oss.str();
}

std::string VFSEntry::getTimeString(time_t time) const {
    std::ostringstream oss;
    std::tm* tm = std::localtime(&time);
    oss << std::put_time(tm, "%b %d %H:%M");
    return oss.str();
}

// VirtualFileSystem implementation
VirtualFileSystem::VirtualFileSystem() 
    : currentWorkingDirectory("/"), rootPath("/"), nextFileDescriptor(0) {
    initializeDefaultStructure();
}

VirtualFileSystem::~VirtualFileSystem() {
    // Cleanup open files
    for (auto& [fd, _] : openFiles) {
        closeFile(fd);
    }
}

void VirtualFileSystem::initializeDefaultStructure() {
    // Create root directory
    createDirectory("/");
    
    // Create standard directories
    createDirectory("/bin");
    createDirectory("/etc");
    createDirectory("/home");
    createDirectory("/tmp");
    createDirectory("/var");
    createDirectory("/proc");
    createDirectory("/sys");
    createDirectory("/dev");
    createDirectory("/usr");
    createDirectory("/usr/bin");
    createDirectory("/usr/lib");
    createDirectory("/usr/include");
    
    // Create some default files
    std::vector<uint8_t> passwd_data = {'r', 'o', 'o', 't', ':', 'x', ':', '0', ':', '0', ':', 'r', 'o', 'o', 't', ':', '/', 'r', 'o', 'o', 't', ':', '/', 'b', 'i', 'n', '/', 'b', 'a', 's', 'h'};
    createFile("/etc/passwd", passwd_data);
    
    std::vector<uint8_t> hosts_data = {'1', '2', '7', '.', '0', '.', '0', '.', '1', ' ', 'l', 'o', 'c', 'a', 'l', 'h', 'o', 's', 't'};
    createFile("/etc/hosts", hosts_data);
    
    std::vector<uint8_t> version_data = {'K', 'e', 'r', 'n', 'e', 'l', ' ', 'v', '1', '.', '0', '.', '0', ' ', '(', 'C', '+', '+', ' ', 'I', 'm', 'p', 'l', 'e', 'm', 'e', 'n', 't', 'a', 't', 'i', 'o', 'n', ')'};
    createFile("/proc/version", version_data);
    
    // Create home directory for current user
    createDirectory("/home/user");
    
    // Create some example files in home
    std::vector<uint8_t> welcome_data = {'W', 'e', 'l', 'c', 'o', 'm', 'e', ' ', 't', 'o', ' ', 't', 'h', 'e', ' ', 'C', '+', '+', ' ', 'K', 'e', 'r', 'n', 'e', 'l', '!', '\n'};
    createFile("/home/user/welcome.txt", welcome_data);
    
    std::vector<uint8_t> readme_data = {'T', 'h', 'i', 's', ' ', 'i', 's', ' ', 'a', ' ', 'v', 'i', 'r', 't', 'u', 'a', 'l', ' ', 'f', 'i', 'l', 'e', 's', 'y', 's', 't', 'e', 'm', '.', '\n'};
    createFile("/home/user/README.md", readme_data);
}

bool VirtualFileSystem::createFile(const std::string& path, const std::vector<uint8_t>& data) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    
    if (entries.find(normalizedPath) != entries.end()) {
        return false; // File already exists
    }
    
    // Create parent directories if they don't exist
    if (!createParentDirectories(normalizedPath)) {
        return false;
    }
    
    auto entry = std::make_unique<VFSEntry>(VFSEntry::FILE, getFileName(normalizedPath), normalizedPath);
    entry->data = data;
    entry->size = data.size();
    
    entries[normalizedPath] = std::move(entry);
    updateParentTimes(normalizedPath);
    
    return true;
}

bool VirtualFileSystem::createDirectory(const std::string& path) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    
    if (entries.find(normalizedPath) != entries.end()) {
        return false; // Directory already exists
    }
    
    // Create parent directories if they don't exist
    if (!createParentDirectories(normalizedPath)) {
        return false;
    }
    
    auto entry = std::make_unique<VFSEntry>(VFSEntry::DIRECTORY, getFileName(normalizedPath), normalizedPath);
    entries[normalizedPath] = std::move(entry);
    updateParentTimes(normalizedPath);
    
    return true;
}

bool VirtualFileSystem::deleteEntry(const std::string& path) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    auto it = entries.find(normalizedPath);
    
    if (it == entries.end()) {
        return false;
    }
    
    // Check if it's a directory and has contents
    if (it->second->isDirectory()) {
        for (const auto& [entryPath, entry] : entries) {
            if (entryPath != normalizedPath && entryPath.find(normalizedPath) == 0) {
                return false; // Directory not empty
            }
        }
    }
    
    entries.erase(it);
    updateParentTimes(getParentDirectory(normalizedPath));
    
    return true;
}

int VirtualFileSystem::openFile(const std::string& path, int flags) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    auto it = entries.find(normalizedPath);
    
    if (it == entries.end()) {
        if (flags & O_CREAT) {
            if (!createFile(normalizedPath)) {
                return -1;
            }
        } else {
            return -1;
        }
    }
    
    int fd = nextFileDescriptor++;
    openFiles[fd] = std::make_pair(normalizedPath, 0);
    
    return fd;
}

bool VirtualFileSystem::closeFile(int fd) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    auto it = openFiles.find(fd);
    if (it == openFiles.end()) {
        return false;
    }
    
    openFiles.erase(it);
    return true;
}

ssize_t VirtualFileSystem::readFile(int fd, void* buffer, size_t count) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    auto it = openFiles.find(fd);
    if (it == openFiles.end()) {
        return -1;
    }
    
    const std::string& path = it->second.first;
    size_t& position = it->second.second;
    
    auto entryIt = entries.find(path);
    if (entryIt == entries.end() || !entryIt->second->isFile()) {
        return -1;
    }
    
    VFSEntry* entry = entryIt->second.get();
    if (position >= entry->data.size()) {
        return 0; // EOF
    }
    
    size_t bytesToRead = std::min(count, entry->data.size() - position);
    std::memcpy(buffer, entry->data.data() + position, bytesToRead);
    position += bytesToRead;
    
    entry->updateAccessTime();
    return bytesToRead;
}

ssize_t VirtualFileSystem::writeFile(int fd, const void* buffer, size_t count) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    auto it = openFiles.find(fd);
    if (it == openFiles.end()) {
        return -1;
    }
    
    const std::string& path = it->second.first;
    size_t& position = it->second.second;
    
    auto entryIt = entries.find(path);
    if (entryIt == entries.end() || !entryIt->second->isFile()) {
        return -1;
    }
    
    VFSEntry* entry = entryIt->second.get();
    
    // Ensure the file is large enough
    if (position + count > entry->data.size()) {
        entry->data.resize(position + count);
        entry->size = entry->data.size();
    }
    
    std::memcpy(entry->data.data() + position, buffer, count);
    position += count;
    
    entry->updateModifyTime();
    return count;
}

std::vector<std::string> VirtualFileSystem::listDirectory(const std::string& path) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    std::vector<std::string> result;
    
    for (const auto& [entryPath, entry] : entries) {
        if (entryPath.find(normalizedPath) == 0 && entryPath != normalizedPath) {
            std::string relativePath = entryPath.substr(normalizedPath.length());
            if (relativePath[0] == '/') {
                relativePath = relativePath.substr(1);
            }
            
            // Only show immediate children
            if (relativePath.find('/') == std::string::npos) {
                result.push_back(relativePath);
            }
        }
    }
    
    std::sort(result.begin(), result.end());
    return result;
}

bool VirtualFileSystem::changeDirectory(const std::string& path) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    
    if (normalizedPath == ".") {
        return true;
    }
    
    if (normalizedPath == "..") {
        if (currentWorkingDirectory != "/") {
            currentWorkingDirectory = getParentDirectory(currentWorkingDirectory);
            if (currentWorkingDirectory.empty()) {
                currentWorkingDirectory = "/";
            }
        }
        return true;
    }
    
    if (normalizedPath[0] == '/') {
        // Absolute path
        if (entries.find(normalizedPath) != entries.end() && entries[normalizedPath]->isDirectory()) {
            currentWorkingDirectory = normalizedPath;
            return true;
        }
    } else {
        // Relative path
        std::string fullPath = normalizePath(currentWorkingDirectory + "/" + normalizedPath);
        if (entries.find(fullPath) != entries.end() && entries[fullPath]->isDirectory()) {
            currentWorkingDirectory = fullPath;
            return true;
        }
    }
    
    return false;
}

std::string VirtualFileSystem::getCurrentDirectory() const {
    return currentWorkingDirectory;
}

std::string VirtualFileSystem::getAbsolutePath(const std::string& path) const {
    if (path[0] == '/') {
        return normalizePath(path);
    } else {
        return normalizePath(currentWorkingDirectory + "/" + path);
    }
}

std::string VirtualFileSystem::normalizePath(const std::string& path) const {
    std::string result = path;
    
    // Handle multiple slashes
    while (result.find("//") != std::string::npos) {
        result.replace(result.find("//"), 2, "/");
    }
    
    // Handle . and ..
    std::vector<std::string> components;
    std::istringstream iss(result);
    std::string component;
    
    while (std::getline(iss, component, '/')) {
        if (component.empty() || component == ".") {
            continue;
        }
        if (component == "..") {
            if (!components.empty()) {
                components.pop_back();
            }
        } else {
            components.push_back(component);
        }
    }
    
    result = "/";
    for (const auto& comp : components) {
        result += comp + "/";
    }
    
    if (result.length() > 1 && result.back() == '/') {
        result.pop_back();
    }
    
    return result;
}

std::string VirtualFileSystem::getParentDirectory(const std::string& path) const {
    if (path == "/") return "";
    
    size_t lastSlash = path.find_last_of('/');
    if (lastSlash == 0) return "/";
    return path.substr(0, lastSlash);
}

std::string VirtualFileSystem::getFileName(const std::string& path) const {
    if (path == "/") return "/";
    
    size_t lastSlash = path.find_last_of('/');
    return path.substr(lastSlash + 1);
}

bool VirtualFileSystem::pathExists(const std::string& path) const {
    return entries.find(normalizePath(path)) != entries.end();
}

bool VirtualFileSystem::createParentDirectories(const std::string& path) {
    std::string parent = getParentDirectory(path);
    if (parent.empty() || parent == "/") {
        return true;
    }
    
    if (!pathExists(parent)) {
        if (!createParentDirectories(parent)) {
            return false;
        }
        createDirectory(parent);
    }
    
    return true;
}

void VirtualFileSystem::updateParentTimes(const std::string& path) {
    std::string parent = getParentDirectory(path);
    if (!parent.empty() && pathExists(parent)) {
        auto it = entries.find(parent);
        if (it != entries.end()) {
            it->second->updateModifyTime();
        }
    }
}

size_t VirtualFileSystem::getTotalSize() const {
    return 1024 * 1024 * 1024; // 1GB virtual filesystem
}

size_t VirtualFileSystem::getUsedSize() const {
    size_t used = 0;
    for (const auto& [path, entry] : entries) {
        used += entry->size;
    }
    return used;
}

VFSEntry* VirtualFileSystem::getEntry(const std::string& path) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    auto it = entries.find(normalizedPath);
    
    if (it != entries.end()) {
        return it->second.get();
    }
    
    return nullptr;
}

bool VirtualFileSystem::setEntryPermissions(const std::string& path, uint16_t permissions) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    auto it = entries.find(normalizedPath);
    
    if (it != entries.end()) {
        it->second->permissions = permissions;
        return true;
    }
    
    return false;
}

bool VirtualFileSystem::setEntryOwner(const std::string& path, const std::string& owner, const std::string& group) {
    std::lock_guard<std::mutex> lock(vfsMutex);
    
    std::string normalizedPath = normalizePath(path);
    auto it = entries.find(normalizedPath);
    
    if (it != entries.end()) {
        it->second->owner = owner;
        it->second->group = group;
        return true;
    }
    
    return false;
}

// TerminalCommand implementation
TerminalCommand::TerminalCommand(const std::string& n, const std::string& desc, const std::string& u,
                               std::function<int(const std::vector<std::string>&, VirtualFileSystem&)> h)
    : name(n), description(desc), usage(u), handler(h) {
}

// Terminal implementation
Terminal::Terminal(VirtualFileSystem& filesystem, Kernel* k)
    : prompt("kernel$ "), historyIndex(0), vfs(filesystem), kernel(k), running(false),
      cursorPosition(0) {
    registerBuiltinCommands();
}

Terminal::~Terminal() {
    stop();
}

void Terminal::run() {
    running = true;
    printWelcome();
    
    // Set terminal to raw mode for better input handling
    struct termios oldTermios, newTermios;
    tcgetattr(STDIN_FILENO, &oldTermios);
    newTermios = oldTermios;
    newTermios.c_lflag &= ~(ICANON | ECHO);
    newTermios.c_cc[VMIN] = 1;
    newTermios.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newTermios);
    
    while (running) {
        printPrompt();
        
        currentInput.clear();
        cursorPosition = 0;
        
        while (running) {
            char c;
            if (read(STDIN_FILENO, &c, 1) <= 0) {
                break;
            }
            
            if (c == '\n' || c == '\r') {
                std::cout << std::endl;
                break;
            } else if (c == 127 || c == 8) { // Backspace
                if (cursorPosition > 0) {
                    currentInput.erase(cursorPosition - 1, 1);
                    cursorPosition--;
                    std::cout << "\b \b";
                }
            } else if (c == 27) { // Escape sequence
                char next;
                if (read(STDIN_FILENO, &next, 1) > 0 && next == '[') {
                    char direction;
                    if (read(STDIN_FILENO, &direction, 1) > 0) {
                        if (direction == 'A') { // Up arrow
                            navigateHistory(-1);
                        } else if (direction == 'B') { // Down arrow
                            navigateHistory(1);
                        }
                    }
                }
            } else if (c >= 32 && c <= 126) { // Printable character
                currentInput.insert(cursorPosition, 1, c);
                std::cout << c;
                cursorPosition++;
            }
        }
        
        if (!currentInput.empty()) {
            addToHistory(currentInput);
            executeCommand(parseCommand(currentInput));
        }
    }
    
    // Restore terminal
    tcsetattr(STDIN_FILENO, TCSANOW, &oldTermios);
}

void Terminal::stop() {
    running = false;
}

void Terminal::registerBuiltinCommands() {
    commands["ls"] = TerminalCommand("ls", "List directory contents", "ls [path]", TerminalCommands::cmd_ls);
    commands["cd"] = TerminalCommand("cd", "Change directory", "cd [path]", TerminalCommands::cmd_cd);
    commands["pwd"] = TerminalCommand("pwd", "Print working directory", "pwd", TerminalCommands::cmd_pwd);
    commands["cat"] = TerminalCommand("cat", "Display file contents", "cat <file>", TerminalCommands::cmd_cat);
    commands["echo"] = TerminalCommand("echo", "Display a line of text", "echo <text>", TerminalCommands::cmd_echo);
    commands["mkdir"] = TerminalCommand("mkdir", "Create directory", "mkdir <path>", TerminalCommands::cmd_mkdir);
    commands["rm"] = TerminalCommand("rm", "Remove file or directory", "rm <path>", TerminalCommands::cmd_rm);
    commands["cp"] = TerminalCommand("cp", "Copy file or directory", "cp <source> <dest>", TerminalCommands::cmd_cp);
    commands["mv"] = TerminalCommand("mv", "Move file or directory", "mv <source> <dest>", TerminalCommands::cmd_mv);
    commands["touch"] = TerminalCommand("touch", "Create empty file", "touch <file>", TerminalCommands::cmd_touch);
    commands["chmod"] = TerminalCommand("chmod", "Change file permissions", "chmod <mode> <file>", TerminalCommands::cmd_chmod);
    commands["chown"] = TerminalCommand("chown", "Change file owner", "chown <owner>[:<group>] <file>", TerminalCommands::cmd_chown);
    commands["df"] = TerminalCommand("df", "Show disk usage", "df", TerminalCommands::cmd_df);
    commands["mount"] = TerminalCommand("mount", "Mount filesystem", "mount <source> <target>", TerminalCommands::cmd_mount);
    commands["umount"] = TerminalCommand("umount", "Unmount filesystem", "umount <target>", TerminalCommands::cmd_umount);
    commands["ps"] = TerminalCommand("ps", "Show process status", "ps", TerminalCommands::cmd_ps);
    commands["kill"] = TerminalCommand("kill", "Terminate process", "kill <pid>", TerminalCommands::cmd_kill);
    commands["mem"] = TerminalCommand("mem", "Show memory usage", "mem", TerminalCommands::cmd_mem);
    commands["clear"] = TerminalCommand("clear", "Clear screen", "clear", TerminalCommands::cmd_clear);
    commands["help"] = TerminalCommand("help", "Show help", "help [command]", TerminalCommands::cmd_help);
    commands["exit"] = TerminalCommand("exit", "Exit terminal", "exit", TerminalCommands::cmd_exit);
    commands["history"] = TerminalCommand("history", "Show command history", "history", TerminalCommands::cmd_history);
    commands["alias"] = TerminalCommand("alias", "Create command alias", "alias <name>='<command>'", TerminalCommands::cmd_alias);
    commands["unalias"] = TerminalCommand("unalias", "Remove command alias", "unalias <name>", TerminalCommands::cmd_unalias);
}

std::vector<std::string> Terminal::parseCommand(const std::string& input) {
    std::vector<std::string> args;
    std::istringstream iss(input);
    std::string arg;
    
    while (iss >> arg) {
        args.push_back(arg);
    }
    
    return args;
}

int Terminal::executeCommand(const std::vector<std::string>& args) {
    if (args.empty()) {
        return 0;
    }
    
    std::string commandName = args[0];
    auto it = commands.find(commandName);
    
    if (it != commands.end()) {
        return it->second.handler(args, vfs);
    } else {
        std::cout << TerminalColors::RED << "Command not found: " << commandName << TerminalColors::RESET << std::endl;
        return 1;
    }
}

void Terminal::addToHistory(const std::string& command) {
    if (command != lastCommand) {
        commandHistory.push_back(command);
        if (commandHistory.size() > 100) {
            commandHistory.pop_front();
        }
        lastCommand = command;
    }
    historyIndex = commandHistory.size();
}

void Terminal::navigateHistory(int direction) {
    if (commandHistory.empty()) return;
    
    if (direction < 0 && historyIndex > 0) {
        historyIndex--;
    } else if (direction > 0 && historyIndex < commandHistory.size()) {
        historyIndex++;
    }
    
    if (historyIndex < commandHistory.size()) {
        currentInput = commandHistory[historyIndex];
        cursorPosition = currentInput.length();
        
        // Clear line and show new input
        std::cout << "\r" << prompt << currentInput;
    }
}

void Terminal::printPrompt() {
    std::cout << TerminalColors::GREEN << prompt << TerminalColors::RESET;
}

void Terminal::printWelcome() {
    std::cout << TerminalColors::CYAN << "=== C++ Kernel Terminal ===" << TerminalColors::RESET << std::endl;
    std::cout << "Type 'help' for available commands" << std::endl;
    std::cout << "Type 'exit' to quit" << std::endl;
    std::cout << std::endl;
}

void Terminal::printHelp() {
    std::cout << TerminalColors::YELLOW << "Available commands:" << TerminalColors::RESET << std::endl;
    for (const auto& [name, cmd] : commands) {
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << name 
                  << TerminalColors::RESET << " - " << cmd.description << std::endl;
    }
}

// Command implementations
namespace TerminalCommands {

int cmd_ls(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::string path = args.size() > 1 ? args[1] : ".";
    
    if (path == ".") {
        path = vfs.getCurrentDirectory();
    } else if (path[0] != '/') {
        path = vfs.getCurrentDirectory() + "/" + path;
    }
    
    std::vector<std::string> entries = vfs.listDirectory(path);
    
    if (entries.empty()) {
        std::cout << "(empty directory)" << std::endl;
        return 0;
    }
    
    for (const auto& entry : entries) {
        std::string fullPath = path + "/" + entry;
        VFSEntry* vfsEntry = vfs.getEntry(fullPath);
        
        if (vfsEntry) {
            std::string color = vfsEntry->isDirectory() ? TerminalColors::BLUE : TerminalColors::WHITE;
            std::cout << color << entry << TerminalColors::RESET;
            
            if (vfsEntry->isDirectory()) {
                std::cout << "/";
            }
            std::cout << std::endl;
        }
    }
    
    return 0;
}

int cmd_cd(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::string path = args.size() > 1 ? args[1] : "/home/user";
    
    if (vfs.changeDirectory(path)) {
        return 0;
    } else {
        std::cout << TerminalColors::RED << "cd: " << path << ": No such directory" << TerminalColors::RESET << std::endl;
        return 1;
    }
}

int cmd_pwd(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << vfs.getCurrentDirectory() << std::endl;
    return 0;
}

int cmd_cat(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    if (args.size() < 2) {
        std::cout << TerminalColors::RED << "Usage: cat <file>" << TerminalColors::RESET << std::endl;
        return 1;
    }
    
    std::string filePath = args[1];
    if (filePath[0] != '/') {
        filePath = vfs.getCurrentDirectory() + "/" + filePath;
    }
    
    VFSEntry* entry = vfs.getEntry(filePath);
    if (!entry || !entry->isFile()) {
        std::cout << TerminalColors::RED << "cat: " << args[1] << ": No such file" << TerminalColors::RESET << std::endl;
        return 1;
    }
    
    std::string content(entry->data.begin(), entry->data.end());
    std::cout << content;
    
    if (!content.empty() && content.back() != '\n') {
        std::cout << std::endl;
    }
    
    return 0;
}

int cmd_echo(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    for (size_t i = 1; i < args.size(); ++i) {
        if (i > 1) std::cout << " ";
        std::cout << args[i];
    }
    std::cout << std::endl;
    return 0;
}

int cmd_mkdir(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    if (args.size() < 2) {
        std::cout << TerminalColors::RED << "Usage: mkdir <path>" << TerminalColors::RESET << std::endl;
        return 1;
    }
    
    std::string path = args[1];
    if (path[0] != '/') {
        path = vfs.getCurrentDirectory() + "/" + path;
    }
    
    if (vfs.createDirectory(path)) {
        std::cout << "Created directory: " << args[1] << std::endl;
        return 0;
    } else {
        std::cout << TerminalColors::RED << "mkdir: " << args[1] << ": Failed to create directory" << TerminalColors::RESET << std::endl;
        return 1;
    }
}

int cmd_rm(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    if (args.size() < 2) {
        std::cout << TerminalColors::RED << "Usage: rm <path>" << TerminalColors::RESET << std::endl;
        return 1;
    }
    
    std::string path = args[1];
    if (path[0] != '/') {
        path = vfs.getCurrentDirectory() + "/" + path;
    }
    
    if (vfs.deleteEntry(path)) {
        std::cout << "Removed: " << args[1] << std::endl;
        return 0;
    } else {
        std::cout << TerminalColors::RED << "rm: " << args[1] << ": Failed to remove" << TerminalColors::RESET << std::endl;
        return 1;
    }
}

int cmd_touch(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    if (args.size() < 2) {
        std::cout << TerminalColors::RED << "Usage: touch <file>" << TerminalColors::RESET << std::endl;
        return 1;
    }
    
    std::string filePath = args[1];
    if (filePath[0] != '/') {
        filePath = vfs.getCurrentDirectory() + "/" + filePath;
    }
    
    if (vfs.createFile(filePath)) {
        std::cout << "Created file: " << args[1] << std::endl;
        return 0;
    } else {
        std::cout << TerminalColors::RED << "touch: " << args[1] << ": Failed to create file" << TerminalColors::RESET << std::endl;
        return 1;
    }
}

int cmd_clear(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "\033[2J\033[H"; // Clear screen and move cursor to top
    return 0;
}

int cmd_help(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    if (args.size() > 1) {
        std::string commandName = args[1];
        std::cout << TerminalColors::YELLOW << "Help for: " << commandName << TerminalColors::RESET << std::endl;
        std::cout << "Command help not yet implemented" << std::endl;
    } else {
        // Show general help
        std::cout << TerminalColors::CYAN << "C++ Kernel Terminal Help" << TerminalColors::RESET << std::endl;
        std::cout << "Type 'help <command>' for detailed help on a specific command" << std::endl;
        std::cout << std::endl;
        
        std::cout << "Available commands:" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "ls" 
                  << TerminalColors::RESET << " - List directory contents" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "cd" 
                  << TerminalColors::RESET << " - Change directory" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "pwd" 
                  << TerminalColors::RESET << " - Print working directory" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "cat" 
                  << TerminalColors::RESET << " - Display file contents" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "echo" 
                  << TerminalColors::RESET << " - Display a line of text" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "mkdir" 
                  << TerminalColors::RESET << " - Create directory" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "rm" 
                  << TerminalColors::RESET << " - Remove file or directory" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "touch" 
                  << TerminalColors::RESET << " - Create empty file" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "clear" 
                  << TerminalColors::RESET << " - Clear screen" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "help" 
                  << TerminalColors::RESET << " - Show help" << std::endl;
        std::cout << "  " << TerminalColors::GREEN << std::setw(10) << std::left << "exit" 
                  << TerminalColors::RESET << " - Exit terminal" << std::endl;
    }
    return 0;
}

int cmd_exit(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "Goodbye!" << std::endl;
    exit(0);
    return 0;
}

// Placeholder implementations for other commands
int cmd_cp(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "cp command not yet implemented" << std::endl;
    return 0;
}

int cmd_mv(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "mv command not yet implemented" << std::endl;
    return 0;
}

int cmd_chmod(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "chmod command not yet implemented" << std::endl;
    return 0;
}

int cmd_chown(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "chown command not yet implemented" << std::endl;
    return 0;
}

int cmd_df(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "df command not yet implemented" << std::endl;
    return 0;
}

int cmd_mount(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "mount command not yet implemented" << std::endl;
    return 0;
}

int cmd_umount(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "umount command not yet implemented" << std::endl;
    return 0;
}

int cmd_ps(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "ps command not yet implemented" << std::endl;
    return 0;
}

int cmd_kill(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "kill command not yet implemented" << std::endl;
    return 0;
}

int cmd_mem(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "mem command not yet implemented" << std::endl;
    return 0;
}

int cmd_history(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "history command not yet implemented" << std::endl;
    return 0;
}

int cmd_alias(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "alias command not yet implemented" << std::endl;
    return 0;
}

int cmd_unalias(const std::vector<std::string>& args, VirtualFileSystem& vfs) {
    std::cout << "unalias command not yet implemented" << std::endl;
    return 0;
}

} // namespace TerminalCommands
