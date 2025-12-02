# ============================================================================
# Makefile for Real-Time System Resource Monitor
# ============================================================================

# Compiler settings
CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2 -D_POSIX_C_SOURCE=200809L
LDFLAGS =

# Target executable
TARGET = monitor

# Source files
SOURCES = monitor.c
OBJECTS = $(SOURCES:.c=.o)

# Log file
LOG_FILE = system_monitor.log

# Default target
.PHONY: all
all: $(TARGET)

# Build executable
$(TARGET): $(OBJECTS)
	@echo "Linking $(TARGET)..."
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJECTS) $(LDFLAGS)
	@echo "Build successful!"

# Compile source files
%.o: %.c
	@echo "Compiling $<..."
	$(CC) $(CFLAGS) -c $< -o $@

# Run the monitor
.PHONY: run
run: $(TARGET)
	@echo "Starting System Resource Monitor..."
	@./$(TARGET)

# Clean build artifacts
.PHONY: clean
clean:
	@echo "Cleaning build artifacts..."
	rm -f $(OBJECTS) $(TARGET)
	@echo "Clean complete!"

# Clean everything including logs
.PHONY: cleanall
cleanall: clean
	@echo "Removing log files..."
	rm -f $(LOG_FILE)
	@echo "All clean!"

# Install (copy to /usr/local/bin)
.PHONY: install
install: $(TARGET)
	@echo "Installing $(TARGET) to /usr/local/bin..."
	sudo cp $(TARGET) /usr/local/bin/
	sudo chmod 755 /usr/local/bin/$(TARGET)
	@echo "Installation complete! Run with: $(TARGET)"

# Uninstall
.PHONY: uninstall
uninstall:
	@echo "Uninstalling $(TARGET)..."
	sudo rm -f /usr/local/bin/$(TARGET)
	@echo "Uninstall complete!"

# Display help
.PHONY: help
help:
	@echo "Real-Time System Resource Monitor - Makefile"
	@echo ""
	@echo "Available targets:"
	@echo "  make           - Build the monitor"
	@echo "  make run       - Build and run the monitor"
	@echo "  make clean     - Remove build artifacts"
	@echo "  make cleanall  - Remove build artifacts and logs"
	@echo "  make install   - Install to /usr/local/bin (requires sudo)"
	@echo "  make uninstall - Remove from /usr/local/bin (requires sudo)"
	@echo "  make help      - Show this help message"

# Check for GCC
.PHONY: check
check:
	@echo "Checking for GCC compiler..."
	@which gcc > /dev/null && echo "✓ GCC found: $$(gcc --version | head -n1)" || echo "✗ GCC not found!"
