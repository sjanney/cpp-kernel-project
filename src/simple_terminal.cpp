#include "terminal.hpp"
#include "kernel.hpp"
#include <iostream>
#include <memory>
#include <string>
#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <chrono>
#include <thread>
#include <random>
#include <iomanip>
#include <sstream>

// Advanced terminal with Neovim support and cool features
class AdvancedTerminal {
private:
    VirtualFileSystem& vfs;
    Kernel* kernel;
    std::string prompt;
    bool running;
    std::vector<std::string> commandHistory;
    std::set<std::string> installedPackages;
    std::map<std::string, std::string> aliases;
    std::string currentTheme;
    std::vector<std::string> themes = {"default", "dark", "light", "matrix", "retro"};
    
public:
    AdvancedTerminal(VirtualFileSystem& filesystem, Kernel* k)
        : vfs(filesystem), kernel(k), prompt("kernel$ "), running(false), currentTheme("default") {
        initializePackages();
        initializeAliases();
    }
    
    void run() {
        running = true;
        printWelcome();
        
        while (running) {
            printPrompt();
            
            std::string input;
            std::getline(std::cin, input);
            
            if (input.empty()) {
                continue;
            }
            
            if (input == "exit" || input == "quit") {
                std::cout << "Goodbye!" << std::endl;
                break;
            }
            
            // Add to history
            if (!input.empty() && (commandHistory.empty() || commandHistory.back() != input)) {
                commandHistory.push_back(input);
                if (commandHistory.size() > 100) {
                    commandHistory.erase(commandHistory.begin());
                }
            }
            
            executeCommand(parseCommand(input));
        }
    }
    
    void stop() {
        running = false;
    }
    
private:
    void initializePackages() {
        installedPackages = {
            "core-utils", "text-editor", "network-tools", "system-monitor", 
            "development-tools", "multimedia", "games", "utilities"
        };
    }
    
    void initializeAliases() {
        aliases = {
            {"ll", "ls -la"},
            {"la", "ls -a"},
            {"l", "ls"},
            {"..", "cd .."},
            {"...", "cd ../.."},
            {"grep", "search"},
            {"cls", "clear"}
        };
    }
    
    void printWelcome() {
        std::cout << "\033[1;36m=== C++ Kernel Advanced Terminal ===\033[0m" << std::endl;
        std::cout << "\033[1;33mType 'help' for available commands\033[0m" << std::endl;
        std::cout << "\033[1;33mType 'exit' or 'quit' to quit\033[0m" << std::endl;
        std::cout << "\033[1;32mTry: neovim, package, monitor, network\033[0m" << std::endl;
        std::cout << std::endl;
    }
    
    void printPrompt() {
        std::string coloredPrompt = prompt;
        if (currentTheme == "matrix") {
            coloredPrompt = "\033[1;32m" + prompt + "\033[0m";
        } else if (currentTheme == "retro") {
            coloredPrompt = "\033[1;35m" + prompt + "\033[0m";
        }
        std::cout << coloredPrompt;
    }
    
    std::vector<std::string> parseCommand(const std::string& input) {
        std::vector<std::string> args;
        std::istringstream iss(input);
        std::string arg;
        
        while (iss >> arg) {
            args.push_back(arg);
        }
        
        return args;
    }
    
    void executeCommand(const std::vector<std::string>& args) {
        if (args.empty()) {
            return;
        }
        
        std::string command = args[0];
        
        // Check for redirection
        std::string inputFile, outputFile;
        bool appendOutput = false;
        std::vector<std::string> commandArgs;
        
        // Parse command arguments and redirection
        for (size_t i = 1; i < args.size(); ++i) {
            if (args[i] == ">") {
                if (i + 1 < args.size()) {
                    outputFile = args[i + 1];
                    break;
                }
            } else if (args[i] == ">>") {
                if (i + 1 < args.size()) {
                    outputFile = args[i + 1];
                    appendOutput = true;
                    break;
                }
            } else if (args[i] == "<") {
                if (i + 1 < args.size()) {
                    inputFile = args[i + 1];
                    break;
                }
            } else {
                commandArgs.push_back(args[i]);
            }
        }
        
        // Handle output redirection
        if (!outputFile.empty()) {
            // Capture output and write to file
            std::stringstream outputCapture;
            std::streambuf* oldCout = std::cout.rdbuf();
            std::cout.rdbuf(outputCapture.rdbuf());
            
            // Execute the command
            executeCommandInternal(command, commandArgs);
            
            // Restore cout and write to file
            std::cout.rdbuf(oldCout);
            std::string output = outputCapture.str();
            
            // Write output to file
            if (writeToFile(outputFile, output, appendOutput)) {
                std::cout << "Output written to: " << outputFile << std::endl;
            } else {
                std::cout << "Failed to write to: " << outputFile << std::endl;
            }
        } else if (!inputFile.empty()) {
            // Handle input redirection
            std::string input = readFromFile(inputFile);
            if (!input.empty()) {
                // For now, just echo the input
                std::cout << input;
            } else {
                std::cout << "Failed to read from: " << inputFile << std::endl;
            }
        } else {
            // No redirection, execute normally
            // Pass the original args (excluding the command name)
            std::vector<std::string> originalArgs(args.begin() + 1, args.end());
            executeCommandInternal(command, originalArgs);
        }
    }
    
    void executeCommandInternal(const std::string& command, const std::vector<std::string>& args) {
        // Check aliases first
        std::string actualCommand = command;
        std::vector<std::string> finalArgs = args;
        if (aliases.find(command) != aliases.end()) {
            std::vector<std::string> aliasArgs = parseCommand(aliases[command]);
            if (!aliasArgs.empty()) {
                actualCommand = aliasArgs[0];
                finalArgs.insert(finalArgs.begin(), aliasArgs.begin() + 1, aliasArgs.end());
            }
        }
        
        if (actualCommand == "ls") {
            cmd_ls(finalArgs);
        } else if (actualCommand == "cd") {
            cmd_cd(finalArgs);
        } else if (actualCommand == "pwd") {
            cmd_pwd(finalArgs);
        } else if (actualCommand == "cat") {
            cmd_cat(finalArgs);
        } else if (actualCommand == "echo") {
            cmd_echo(finalArgs);
        } else if (actualCommand == "mkdir") {
            cmd_mkdir(finalArgs);
        } else if (actualCommand == "rm") {
            cmd_rm(finalArgs);
        } else if (actualCommand == "touch") {
            cmd_touch(finalArgs);
        } else if (actualCommand == "clear") {
            cmd_clear(finalArgs);
        } else if (actualCommand == "help") {
            cmd_help(finalArgs);
        } else if (actualCommand == "status") {
            cmd_status(finalArgs);
        } else if (actualCommand == "tree") {
            cmd_tree(finalArgs);
        } else if (actualCommand == "neovim" || actualCommand == "nvim") {
            cmd_neovim(finalArgs);
        } else if (actualCommand == "package") {
            cmd_package(finalArgs);
        } else if (actualCommand == "monitor") {
            cmd_monitor(finalArgs);
        } else if (actualCommand == "network") {
            cmd_network(finalArgs);
        } else if (actualCommand == "theme") {
            cmd_theme(finalArgs);
        } else if (actualCommand == "history") {
            cmd_history(finalArgs);
        } else if (actualCommand == "alias") {
            cmd_alias(finalArgs);
        } else if (actualCommand == "search") {
            cmd_search(finalArgs);
        } else if (actualCommand == "process") {
            cmd_process(finalArgs);
        } else if (actualCommand == "memory") {
            cmd_memory(finalArgs);
        } else if (actualCommand == "uptime") {
            cmd_uptime(finalArgs);
        } else {
            std::cout << "Command not found: " << command << std::endl;
            std::cout << "Type 'help' for available commands" << std::endl;
        }
    }
    
    // Helper functions for file I/O
    bool writeToFile(const std::string& filename, const std::string& content, bool append = false) {
        std::string filePath = filename;
        if (filePath[0] != '/') {
            filePath = vfs.getCurrentDirectory() + "/" + filePath;
        }
        
        // Check if file exists
        VFSEntry* entry = vfs.getEntry(filePath);
        if (!entry) {
            // Create new file
            std::vector<uint8_t> data(content.begin(), content.end());
            return vfs.createFile(filePath, data);
        } else if (entry->isFile()) {
            // Update existing file
            if (append) {
                // Append to existing content
                std::string existingContent(entry->data.begin(), entry->data.end());
                existingContent += content;
                entry->data.assign(existingContent.begin(), existingContent.end());
                entry->size = entry->data.size();
            } else {
                // Overwrite existing content
                entry->data.assign(content.begin(), content.end());
                entry->size = entry->data.size();
            }
            entry->updateModifyTime();
            return true;
        }
        
        return false;
    }
    
    std::string readFromFile(const std::string& filename) {
        std::string filePath = filename;
        if (filePath[0] != '/') {
            filePath = vfs.getCurrentDirectory() + "/" + filePath;
        }
        
        VFSEntry* entry = vfs.getEntry(filePath);
        if (entry && entry->isFile()) {
            return std::string(entry->data.begin(), entry->data.end());
        }
        
        return "";
    }
    
    // Command implementations
    void cmd_ls(const std::vector<std::string>& args) {
        std::string path = args.size() > 1 ? args[1] : ".";
        bool longFormat = false;
        
        // Check for -la or -l flags
        for (const auto& arg : args) {
            if (arg == "-la" || arg == "-al") {
                longFormat = true;
                break;
            } else if (arg == "-l") {
                longFormat = true;
                break;
            } else if (arg == "-a") {
                // Show hidden files (implement later)
                break;
            }
        }
        
        if (path == ".") {
            path = vfs.getCurrentDirectory();
        } else if (path[0] != '/') {
            path = vfs.getCurrentDirectory() + "/" + path;
        }
        
        std::vector<std::string> entries = vfs.listDirectory(path);
        
        if (entries.empty()) {
            std::cout << "(empty directory)" << std::endl;
            return;
        }
        
        if (longFormat) {
            std::cout << std::setw(10) << "Size" << " " 
                      << std::setw(8) << "Type" << " " 
                      << std::setw(20) << "Modified" << " " 
                      << "Name" << std::endl;
            std::cout << std::string(50, '-') << std::endl;
        }
        
        for (const auto& entry : entries) {
            std::string fullPath = path + "/" + entry;
            VFSEntry* vfsEntry = vfs.getEntry(fullPath);
            
            if (vfsEntry) {
                if (longFormat) {
                    std::cout << std::setw(10) << vfsEntry->size << " "
                              << std::setw(8) << (vfsEntry->isDirectory() ? "dir" : "file") << " "
                              << std::setw(20) << "2024-01-01 12:00" << " ";
                }
                
                if (vfsEntry->isDirectory()) {
                    std::cout << "\033[34m" << entry << "/\033[0m" << std::endl;
                } else {
                    std::cout << entry << std::endl;
                }
            }
        }
    }
    
    void cmd_cd(const std::vector<std::string>& args) {
        std::string path = args.size() > 1 ? args[1] : "/home/user";
        
        if (vfs.changeDirectory(path)) {
            std::cout << "Changed to directory: " << vfs.getCurrentDirectory() << std::endl;
        } else {
            std::cout << "cd: " << path << ": No such directory" << std::endl;
        }
    }
    
    void cmd_pwd(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << vfs.getCurrentDirectory() << std::endl;
    }
    
    void cmd_cat(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: cat <file>" << std::endl;
            return;
        }
        
        std::string filePath = args[0];
        if (filePath[0] != '/') {
            filePath = vfs.getCurrentDirectory() + "/" + filePath;
        }
        
        VFSEntry* entry = vfs.getEntry(filePath);
        if (!entry || !entry->isFile()) {
            std::cout << "cat: " << args[1] << ": No such file" << std::endl;
            return;
        }
        
        std::string content(entry->data.begin(), entry->data.end());
        std::cout << content;
        
        if (!content.empty() && content.back() != '\n') {
            std::cout << std::endl;
        }
    }
    
    void cmd_echo(const std::vector<std::string>& args) {
        for (size_t i = 1; i < args.size(); ++i) {
            if (i > 1) std::cout << " ";
            std::cout << args[i];
        }
        std::cout << std::endl;
    }
    
    void cmd_mkdir(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: mkdir <path>" << std::endl;
            return;
        }
        
        std::string path = args[0];
        if (path[0] != '/') {
            path = vfs.getCurrentDirectory() + "/" + path;
        }
        
        if (vfs.createDirectory(path)) {
            std::cout << "Created directory: " << args[1] << std::endl;
        } else {
            std::cout << "mkdir: " << args[1] << ": Failed to create directory" << std::endl;
        }
    }
    
    void cmd_rm(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: rm <path>" << std::endl;
            return;
        }
        
        std::string path = args[0];
        if (path[0] != '/') {
            path = vfs.getCurrentDirectory() + "/" + path;
        }
        
        if (vfs.deleteEntry(path)) {
            std::cout << "Removed: " << args[1] << std::endl;
        } else {
            std::cout << "rm: " << args[1] << ": Failed to remove" << std::endl;
        }
    }
    
    void cmd_touch(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: touch <file>" << std::endl;
            return;
        }
        
        std::string filePath = args[0];
        if (filePath[0] != '/') {
            filePath = vfs.getCurrentDirectory() + "/" + filePath;
        }
        
        if (vfs.createFile(filePath)) {
            std::cout << "Created file: " << args[1] << std::endl;
        } else {
            std::cout << "touch: " << args[1] << ": Failed to create file" << std::endl;
        }
    }
    
    void cmd_clear(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[2J\033[H"; // Clear screen and move cursor to top
    }
    
    void cmd_help(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== Advanced Terminal Commands ===\033[0m" << std::endl;
        std::cout << std::endl;
        std::cout << "\033[1;33mFile Operations:\033[0m" << std::endl;
        std::cout << "  ls [path] [-la]  - List directory contents" << std::endl;
        std::cout << "  cd [path]         - Change directory" << std::endl;
        std::cout << "  pwd               - Print working directory" << std::endl;
        std::cout << "  cat <file>        - Display file contents" << std::endl;
        std::cout << "  echo <text>       - Display a line of text" << std::endl;
        std::cout << "  mkdir <path>      - Create directory" << std::endl;
        std::cout << "  rm <path>         - Remove file or directory" << std::endl;
        std::cout << "  touch <file>      - Create empty file" << std::endl;
        std::cout << std::endl;
        std::cout << "\033[1;33mAdvanced Features:\033[0m" << std::endl;
        std::cout << "  neovim <file>     - Neovim-like text editor" << std::endl;
        std::cout << "  package <cmd>     - Package manager" << std::endl;
        std::cout << "  monitor           - System monitoring" << std::endl;
        std::cout << "  network <cmd>     - Network tools" << std::endl;
        std::cout << "  theme <name>      - Change color theme" << std::endl;
        std::cout << "  history           - Command history" << std::endl;
        std::cout << "  alias <cmd>       - Manage aliases" << std::endl;
        std::cout << "  search <text>     - Search in files" << std::endl;
        std::cout << "  process           - Process monitoring" << std::endl;
        std::cout << "  memory            - Memory usage" << std::endl;
        std::cout << "  uptime            - System uptime" << std::endl;
        std::cout << std::endl;
        std::cout << "\033[1;33mSystem:\033[0m" << std::endl;
        std::cout << "  clear             - Clear screen" << std::endl;
        std::cout << "  help              - Show this help" << std::endl;
        std::cout << "  status            - Show system status" << std::endl;
        std::cout << "  tree [path]       - Show directory tree" << std::endl;
        std::cout << "  exit/quit         - Exit terminal" << std::endl;
        std::cout << std::endl;
        std::cout << "\033[1;33mRedirection:\033[0m" << std::endl;
        std::cout << "  echo Hello > file.txt    - Write output to file" << std::endl;
        std::cout << "  echo World >> file.txt   - Append output to file" << std::endl;
        std::cout << std::endl;
        std::cout << "\033[1;32mTry: neovim test.txt, package list, monitor, theme matrix\033[0m" << std::endl;
    }
    
    void cmd_status(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== System Status ===\033[0m" << std::endl;
        std::cout << "Current directory: " << vfs.getCurrentDirectory() << std::endl;
        std::cout << "Filesystem size: " << vfs.getTotalSize() / (1024 * 1024) << " MB" << std::endl;
        std::cout << "Used space: " << vfs.getUsedSize() << " bytes" << std::endl;
        
        if (kernel) {
            std::cout << "Kernel version: " << kernel->getKernelVersion() << std::endl;
            std::cout << "Process count: " << kernel->getProcessCount() << std::endl;
            std::cout << "Memory usage: " << kernel->getMemoryUsage() << " bytes" << std::endl;
        }
        
        std::cout << "Theme: " << currentTheme << std::endl;
        std::cout << "Installed packages: " << installedPackages.size() << std::endl;
    }
    
    void cmd_tree(const std::vector<std::string>& args) {
        std::string path = args.size() > 1 ? args[1] : vfs.getCurrentDirectory();
        
        if (path[0] != '/') {
            path = vfs.getCurrentDirectory() + "/" + path;
        }
        
        printTree(path, "", true);
    }
    
    void printTree(const std::string& path, const std::string& prefix, bool isLast) {
        std::vector<std::string> entries = vfs.listDirectory(path);
        
        if (entries.empty()) {
            return;
        }
        
        for (size_t i = 0; i < entries.size(); ++i) {
            std::string entry = entries[i];
            std::string fullPath = path + "/" + entry;
            VFSEntry* vfsEntry = vfs.getEntry(fullPath);
            
            if (!vfsEntry) continue;
            
            std::string connector = (i == entries.size() - 1) ? "└── " : "├── ";
            std::string newPrefix = prefix + (isLast ? "    " : "│   ");
            
            std::cout << prefix << connector;
            
            if (vfsEntry->isDirectory()) {
                std::cout << "\033[34m" << entry << "/\033[0m" << std::endl;
                printTree(fullPath, newPrefix, i == entries.size() - 1);
            } else {
                std::cout << entry << std::endl;
            }
        }
    }
    
    // NEW ADVANCED COMMANDS
    
    void cmd_neovim(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: neovim <file>" << std::endl;
            return;
        }
        
        std::string filename = args[0];
        std::cout << "\033[2J\033[H"; // Clear screen
        
        std::cout << "\033[1;36m=== Neovim-like Editor ===\033[0m" << std::endl;
        std::cout << "File: " << filename << std::endl;
        std::cout << "Commands: i (insert), :w (save), :q (quit), :wq (save & quit)" << std::endl;
        std::cout << std::string(50, '-') << std::endl;
        
        // Read existing content
        std::string content = readFromFile(filename);
        std::vector<std::string> lines;
        if (!content.empty()) {
            std::istringstream iss(content);
            std::string line;
            while (std::getline(iss, line)) {
                lines.push_back(line);
            }
        }
        
        if (lines.empty()) {
            lines.push_back("");
        }
        
        bool editing = true;
        size_t currentLine = 0;
        std::string mode = "normal";
        
        while (editing) {
            // Display content
            for (size_t i = 0; i < lines.size(); ++i) {
                if (i == currentLine) {
                    std::cout << "\033[7m" << (i + 1) << " " << lines[i] << "\033[0m" << std::endl;
                } else {
                    std::cout << (i + 1) << " " << lines[i] << std::endl;
                }
            }
            
            std::cout << "\n[" << mode << " mode] ";
            std::string input;
            std::getline(std::cin, input);
            
            if (input == ":q") {
                editing = false;
            } else if (input == ":w") {
                // Save file
                std::string newContent;
                for (const auto& line : lines) {
                    newContent += line + "\n";
                }
                if (writeToFile(filename, newContent, false)) {
                    std::cout << "File saved: " << filename << std::endl;
                }
            } else if (input == ":wq") {
                // Save and quit
                std::string newContent;
                for (const auto& line : lines) {
                    newContent += line + "\n";
                }
                if (writeToFile(filename, newContent, false)) {
                    std::cout << "File saved: " << filename << std::endl;
                }
                editing = false;
            } else if (input == "i") {
                mode = "insert";
                std::cout << "Entering insert mode. Type your text:" << std::endl;
                std::string newLine;
                std::getline(std::cin, newLine);
                if (currentLine < lines.size()) {
                    lines[currentLine] = newLine;
                } else {
                    lines.push_back(newLine);
                }
                mode = "normal";
            } else if (input == "j" && currentLine < lines.size() - 1) {
                currentLine++;
            } else if (input == "k" && currentLine > 0) {
                currentLine--;
            } else if (input == "o") {
                // Add new line below
                lines.insert(lines.begin() + currentLine + 1, "");
                currentLine++;
            } else if (input == "dd") {
                // Delete current line
                if (lines.size() > 1) {
                    lines.erase(lines.begin() + currentLine);
                    if (currentLine >= lines.size()) {
                        currentLine = lines.size() - 1;
                    }
                }
            }
            
            std::cout << "\033[2J\033[H"; // Clear screen
        }
        
        std::cout << "\033[2J\033[H"; // Clear screen
        std::cout << "Editor closed." << std::endl;
    }
    
    void cmd_package(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: package <command> [package_name]" << std::endl;
            std::cout << "Commands: list, install, remove, search, update" << std::endl;
            return;
        }
        
        std::string command = args[0];
        
        if (command == "list") {
            std::cout << "\033[1;36m=== Installed Packages ===\033[0m" << std::endl;
            for (const auto& pkg : installedPackages) {
                std::cout << "  ✓ " << pkg << std::endl;
            }
        } else if (command == "install" && args.size() > 1) {
            std::string package = args[1];
            if (installedPackages.find(package) != installedPackages.end()) {
                std::cout << "Package " << package << " is already installed." << std::endl;
            } else {
                installedPackages.insert(package);
                std::cout << "Installed package: " << package << std::endl;
            }
        } else if (command == "remove" && args.size() > 1) {
            std::string package = args[1];
            if (installedPackages.find(package) != installedPackages.end()) {
                installedPackages.erase(package);
                std::cout << "Removed package: " << package << std::endl;
            } else {
                std::cout << "Package " << package << " is not installed." << std::endl;
            }
        } else if (command == "search" && args.size() > 1) {
            std::string query = args[1];
            std::cout << "Searching for packages containing: " << query << std::endl;
            // Simulate search results
            std::vector<std::string> searchResults = {"search-result-1", "search-result-2"};
            for (const auto& result : searchResults) {
                std::cout << "  " << result << std::endl;
            }
        } else if (command == "update") {
            std::cout << "Updating package database..." << std::endl;
            std::cout << "All packages are up to date." << std::endl;
        } else {
            std::cout << "Invalid package command. Use 'package list' for help." << std::endl;
        }
    }
    
    void cmd_monitor(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== System Monitor ===\033[0m" << std::endl;
        
        // Simulate real-time monitoring
        for (int i = 0; i < 5; ++i) {
            std::cout << "\rCPU: " << (20 + i * 10) << "% | Memory: " << (30 + i * 5) << "% | Load: " << (1.2 + i * 0.1);
            std::cout.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        std::cout << std::endl;
        
        if (kernel) {
            std::cout << "Kernel processes: " << kernel->getProcessCount() << std::endl;
            std::cout << "Memory usage: " << kernel->getMemoryUsage() << " bytes" << std::endl;
        }
    }
    
    void cmd_network(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: network <command> [target]" << std::endl;
            std::cout << "Commands: ping, curl, status" << std::endl;
            return;
        }
        
        std::string command = args[0];
        
        if (command == "ping" && args.size() > 1) {
            std::string target = args[1];
            std::cout << "PING " << target << " (127.0.0.1): 56 data bytes" << std::endl;
            for (int i = 1; i <= 4; ++i) {
                std::cout << "64 bytes from 127.0.0.1: icmp_seq=" << i << " time=0.1 ms" << std::endl;
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }
        } else if (command == "curl" && args.size() > 1) {
            std::string url = args[1];
            std::cout << "HTTP/1.1 200 OK" << std::endl;
            std::cout << "Content-Type: text/html" << std::endl;
            std::cout << "Content-Length: 1234" << std::endl;
            std::cout << std::endl;
            std::cout << "<html><body><h1>Hello from " << url << "</h1></body></html>" << std::endl;
        } else if (command == "status") {
            std::cout << "Network interfaces:" << std::endl;
            std::cout << "  lo0: 127.0.0.1 (localhost)" << std::endl;
            std::cout << "  en0: 192.168.1.100 (WiFi)" << std::endl;
        } else {
            std::cout << "Invalid network command. Use 'network status' for help." << std::endl;
        }
    }
    
    void cmd_theme(const std::vector<std::string>& args) {
        if (args.size() < 2) {
            std::cout << "Available themes: ";
            for (const auto& theme : themes) {
                std::cout << theme << " ";
            }
            std::cout << std::endl;
            std::cout << "Current theme: " << currentTheme << std::endl;
            std::cout << "Usage: theme <theme_name>" << std::endl;
            return;
        }
        
        std::string newTheme = args[1];
        if (std::find(themes.begin(), themes.end(), newTheme) != themes.end()) {
            currentTheme = newTheme;
            std::cout << "Theme changed to: " << currentTheme << std::endl;
            
            if (currentTheme == "matrix") {
                std::cout << "\033[1;32mMatrix theme activated!\033[0m" << std::endl;
            } else if (currentTheme == "retro") {
                std::cout << "\033[1;35mRetro theme activated!\033[0m" << std::endl;
            }
        } else {
            std::cout << "Unknown theme: " << newTheme << std::endl;
        }
    }
    
    void cmd_history(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== Command History ===\033[0m" << std::endl;
        for (size_t i = 0; i < commandHistory.size(); ++i) {
            std::cout << std::setw(3) << (i + 1) << " " << commandHistory[i] << std::endl;
        }
    }
    
    void cmd_alias(const std::vector<std::string>& args) {
        if (args.size() < 2) {
            std::cout << "\033[1;36m=== Aliases ===\033[0m" << std::endl;
            for (const auto& [alias, command] : aliases) {
                std::cout << alias << " -> " << command << std::endl;
            }
            std::cout << "Usage: alias <alias> <command>" << std::endl;
            return;
        }
        
        if (args.size() < 3) {
            std::cout << "Usage: alias <alias> <command>" << std::endl;
            return;
        }
        
        std::string alias = args[1];
        std::string command = args[2];
        aliases[alias] = command;
        std::cout << "Alias created: " << alias << " -> " << command << std::endl;
    }
    
    void cmd_search(const std::vector<std::string>& args) {
        if (args.size() < 1) {
            std::cout << "Usage: search <text>" << std::endl;
            return;
        }
        
        std::string searchText = args[0];
        std::cout << "Searching for: " << searchText << std::endl;
        
        // Simulate search in current directory
        std::vector<std::string> entries = vfs.listDirectory(vfs.getCurrentDirectory());
        int foundCount = 0;
        
        for (const auto& entry : entries) {
            std::string fullPath = vfs.getCurrentDirectory() + "/" + entry;
            VFSEntry* vfsEntry = vfs.getEntry(fullPath);
            
            if (vfsEntry && vfsEntry->isFile()) {
                std::string content = std::string(vfsEntry->data.begin(), vfsEntry->data.end());
                if (content.find(searchText) != std::string::npos) {
                    std::cout << "Found in: " << entry << std::endl;
                    foundCount++;
                }
            }
        }
        
        std::cout << "Search complete. Found " << foundCount << " matches." << std::endl;
    }
    
    void cmd_process(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== Process Monitor ===\033[0m" << std::endl;
        std::cout << std::setw(8) << "PID" << " " 
                  << std::setw(15) << "Name" << " " 
                  << std::setw(10) << "Status" << " " 
                  << std::setw(10) << "CPU%" << " " 
                  << std::setw(10) << "Memory" << std::endl;
        std::cout << std::string(60, '-') << std::endl;
        
        // Simulate process list
        std::vector<std::tuple<int, std::string, std::string, int, std::string>> processes = {
            {1, "kernel", "running", 5, "2.1 MB"},
            {2, "terminal", "running", 2, "1.8 MB"},
            {3, "filesystem", "sleeping", 1, "0.9 MB"},
            {4, "network", "running", 3, "1.2 MB"}
        };
        
        for (const auto& [pid, name, status, cpu, memory] : processes) {
            std::cout << std::setw(8) << pid << " "
                      << std::setw(15) << name << " "
                      << std::setw(10) << status << " "
                      << std::setw(10) << cpu << " "
                      << std::setw(10) << memory << std::endl;
        }
    }
    
    void cmd_memory(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== Memory Usage ===\033[0m" << std::endl;
        
        if (kernel) {
            size_t totalMemory = kernel->getMemoryUsage() * 2; // Simulate total memory
            size_t usedMemory = kernel->getMemoryUsage();
            size_t freeMemory = totalMemory - usedMemory;
            
            std::cout << "Total Memory: " << totalMemory / (1024 * 1024) << " MB" << std::endl;
            std::cout << "Used Memory: " << usedMemory / (1024 * 1024) << " MB" << std::endl;
            std::cout << "Free Memory: " << freeMemory / (1024 * 1024) << " MB" << std::endl;
            
            // Memory bar
            int usedPercent = (usedMemory * 100) / totalMemory;
            std::cout << "Memory Bar: [";
            for (int i = 0; i < 50; ++i) {
                if (i < (usedPercent / 2)) {
                    std::cout << "\033[1;31m█\033[0m";
                } else {
                    std::cout << "\033[1;32m█\033[0m";
                }
            }
            std::cout << "] " << usedPercent << "%" << std::endl;
        }
    }
    
    void cmd_uptime(const std::vector<std::string>& args) {
        (void)args; // Suppress unused parameter warning
        std::cout << "\033[1;36m=== System Uptime ===\033[0m" << std::endl;
        
        // Simulate uptime
        auto now = std::chrono::system_clock::now();
        auto start = now - std::chrono::hours(24) - std::chrono::minutes(30);
        auto uptime = now - start;
        
        auto hours = std::chrono::duration_cast<std::chrono::hours>(uptime);
        auto minutes = std::chrono::duration_cast<std::chrono::minutes>(uptime) % 60;
        
        std::cout << "System has been up for: " << hours.count() << " hours, " << minutes.count() << " minutes" << std::endl;
        std::cout << "Load average: 0.52, 0.48, 0.45" << std::endl;
        std::cout << "Users logged in: 1" << std::endl;
    }
};

int main() {
    std::cout << "\033[1;36m=== C++ Kernel with Advanced Terminal ===\033[0m" << std::endl;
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
        
        std::cout << "\nStarting advanced terminal..." << std::endl;
        std::cout << "========================================" << std::endl;
        
        // Create and run advanced terminal
        AdvancedTerminal terminal(*vfs, kernel);
        terminal.run();
        
        // Cleanup
        kernel->shutdown();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    std::cout << "Kernel terminal session ended." << std::endl;
    return 0;
}
