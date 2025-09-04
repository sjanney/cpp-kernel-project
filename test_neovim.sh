#!/bin/bash
# Test script for Neovim functionality

echo "Testing Neovim editor..."
echo "Commands to run:"
echo "1. touch test.txt"
echo "2. echo 'Hello World' > test.txt"
echo "3. neovim test.txt"
echo "4. exit"

# Run the commands one by one
echo "touch test.txt" | ./build/bin/advanced_terminal
echo "echo 'Hello World' > test.txt" | ./build/bin/advanced_terminal
echo "neovim test.txt" | ./build/bin/advanced_terminal
