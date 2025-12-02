#!/bin/bash

################################################################################
# Real-Time System Resource Monitor - Execution Script
################################################################################
# This script compiles and runs the System Resource Monitor
# Checks for required dependencies (GCC) before execution
################################################################################

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Script configuration
SOURCE_FILE="monitor.c"
EXECUTABLE="monitor"
LOG_FILE="system_monitor.log"

################################################################################
# Function: print_header
# Displays script header
################################################################################
print_header() {
    echo -e "${BLUE}╔════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║  Real-Time System Resource Monitor - Build & Run Script   ║${NC}"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════╝${NC}"
    echo ""
}

################################################################################
# Function: check_gcc
# Checks if GCC is installed on the system
################################################################################
check_gcc() {
    echo -e "${YELLOW}[1/4] Checking for GCC compiler...${NC}"
    
    if ! command -v gcc &> /dev/null; then
        echo -e "${RED}✗ ERROR: GCC compiler not found!${NC}"
        echo -e "${YELLOW}Please install GCC using one of the following commands:${NC}"
        echo -e "  ${GREEN}sudo apt-get install build-essential${NC}  (Debian/Ubuntu)"
        echo -e "  ${GREEN}sudo yum install gcc${NC}                (RHEL/CentOS)"
        echo -e "  ${GREEN}sudo dnf install gcc${NC}                (Fedora)"
        exit 1
    fi
    
    GCC_VERSION=$(gcc --version | head -n 1)
    echo -e "${GREEN}✓ GCC found: ${GCC_VERSION}${NC}"
    echo ""
}

################################################################################
# Function: check_source
# Checks if source file exists
################################################################################
check_source() {
    echo -e "${YELLOW}[2/4] Checking for source file...${NC}"
    
    if [ ! -f "$SOURCE_FILE" ]; then
        echo -e "${RED}✗ ERROR: Source file '${SOURCE_FILE}' not found!${NC}"
        exit 1
    fi
    
    echo -e "${GREEN}✓ Source file found: ${SOURCE_FILE}${NC}"
    echo ""
}

################################################################################
# Function: compile_program
# Compiles the C source code
################################################################################
compile_program() {
    echo -e "${YELLOW}[3/4] Compiling the program...${NC}"
    
    # Remove old executable if exists
    if [ -f "$EXECUTABLE" ]; then
        rm -f "$EXECUTABLE"
        echo -e "${BLUE}  → Removed old executable${NC}"
    fi
    
    # Compile with C99 standard and warnings
    # -std=c99: Use C99 standard
    # -Wall: Enable all warnings
    # -Wextra: Enable extra warnings
    # -O2: Optimization level 2
    gcc -std=c99 -Wall -Wextra -O2 "$SOURCE_FILE" -o "$EXECUTABLE"
    
    # Check compilation status
    if [ $? -ne 0 ]; then
        echo -e "${RED}✗ Compilation failed!${NC}"
        exit 1
    fi
    
    echo -e "${GREEN}✓ Compilation successful!${NC}"
    echo -e "${BLUE}  → Executable created: ${EXECUTABLE}${NC}"
    echo ""
}

################################################################################
# Function: run_monitor
# Executes the compiled program
################################################################################
run_monitor() {
    echo -e "${YELLOW}[4/4] Starting System Resource Monitor...${NC}"
    echo -e "${BLUE}  → Log file: ${LOG_FILE}${NC}"
    echo -e "${BLUE}  → Refresh rate: 5 seconds${NC}"
    echo -e "${BLUE}  → Press Ctrl+C to exit${NC}"
    echo ""
    sleep 2
    
    # Check if executable exists
    if [ ! -f "$EXECUTABLE" ]; then
        echo -e "${RED}✗ ERROR: Executable not found!${NC}"
        exit 1
    fi
    
    # Make executable if not already
    chmod +x "$EXECUTABLE"
    
    # Run the monitor
    ./"$EXECUTABLE"
}

################################################################################
# Function: cleanup
# Cleanup handler for Ctrl+C
################################################################################
cleanup() {
    echo ""
    echo -e "${YELLOW}Shutting down System Resource Monitor...${NC}"
    echo -e "${GREEN}✓ Monitor stopped${NC}"
    echo -e "${BLUE}  → Logs saved to: ${LOG_FILE}${NC}"
    exit 0
}

################################################################################
# Main execution flow
################################################################################

# Trap Ctrl+C for graceful shutdown
trap cleanup SIGINT SIGTERM

# Execute functions in sequence
print_header
check_gcc
check_source
compile_program
run_monitor

# Script should not reach here normally
exit 0
