# SYSTEM RESOURCE MONITOR - TECHNICAL DOCUMENTATION

## Project Information
**Project Title:** Real-Time System Resource Monitor for Linux  
**Language:** C (C99 Standard)  
**Platform:** Linux (Ubuntu)  
**Paradigm:** System Programming with POSIX System Calls  

---

## 1. INTRODUCTION

This project implements a professional-grade system resource monitor using low-level POSIX system calls and inter-process communication. The monitor tracks CPU, memory, and network usage in real-time, demonstrating advanced Linux system programming concepts.

### 1.1 Key Technologies
- **Process Management:** `fork()` system call for parallel processing
- **Inter-Process Communication:** Unnamed pipes (`pipe()`)
- **Low-Level I/O:** `open()`, `read()`, `write()`, `close()`
- **Proc Filesystem:** `/proc/stat`, `/proc/meminfo`, `/proc/net/dev`

---

## 2. ARCHITECTURE DESIGN

### 2.1 Process Hierarchy

```
Parent Process (Dashboard)
├── Child Process 1: CPU Monitor    → Pipe 1
├── Child Process 2: Memory Monitor → Pipe 2
└── Child Process 3: Network Monitor → Pipe 3
```

### 2.2 Communication Flow

1. **Initialization Phase:**
   - Parent creates 3 unnamed pipes
   - Parent forks 3 child processes
   - Each child inherits all pipe file descriptors
   - Processes close unused pipe ends

2. **Execution Phase:**
   - Children enter infinite monitoring loops
   - Every 5 seconds, each child:
     * Reads respective `/proc` file
     * Parses and calculates metrics
     * Writes formatted data to pipe
   - Parent continuously:
     * Reads from all pipes (non-blocking)
     * Updates terminal display
     * Logs data to file

3. **Termination Phase:**
   - User presses Ctrl+C
   - Signal handler triggers cleanup
   - All file descriptors closed
   - Child processes terminated
   - Log file finalized

---

## 3. SYSTEM CALLS IMPLEMENTATION

### 3.1 Process Creation - `fork()`

```c
pid_t cpu_pid = fork();

if (cpu_pid == -1) {
    // Error handling
    perror("fork failed");
    exit(EXIT_FAILURE);
} else if (cpu_pid == 0) {
    // Child process code
    cpu_monitor_process(pipe_fd);
} else {
    // Parent process continues
}
```

**Purpose:** Creates identical child processes for parallel monitoring

### 3.2 Inter-Process Communication - `pipe()`

```c
int cpu_pipe[2];  // [0] = read end, [1] = write end

if (pipe(cpu_pipe) == -1) {
    perror("pipe creation failed");
    exit(EXIT_FAILURE);
}

// Child writes to pipe[1]
write(cpu_pipe[1], data, size);

// Parent reads from pipe[0]
read(cpu_pipe[0], buffer, size);
```

**Purpose:** Enables one-way communication from children to parent

### 3.3 Low-Level File I/O

```c
// Open file
int fd = open("/proc/stat", O_RDONLY);

// Read contents
ssize_t bytes = read(fd, buffer, BUFFER_SIZE - 1);

// Close file descriptor
close(fd);
```

**Purpose:** Direct system-level file operations without stdio buffering

### 3.4 Non-Blocking I/O - `fcntl()`

```c
fcntl(pipe_fd[0], F_SETFL, O_NONBLOCK);
```

**Purpose:** Prevents parent from blocking while waiting for pipe data

---

## 4. METRIC CALCULATION FORMULAS

### 4.1 CPU Usage

**Source:** `/proc/stat` (first line)

**Format:**
```
cpu user nice system idle iowait irq softirq ...
```

**Algorithm:**
```c
// Read current stats
current_idle = idle + iowait;
current_total = user + nice + system + idle + iowait + irq + softirq;

// Calculate deltas
delta_idle = current_idle - previous_idle;
delta_total = current_total - previous_total;

// Compute usage percentage
cpu_usage = ((delta_total - delta_idle) / delta_total) × 100;
```

**Formula:**
$$
\text{CPU Usage} = \left(\frac{\text{Total}_{\text{active}}}{\text{Total}_{\text{time}}}\right) \times 100
$$

### 4.2 Memory Usage

**Source:** `/proc/meminfo`

**Relevant Lines:**
```
MemTotal:     8192000 kB
MemAvailable: 4096000 kB
```

**Algorithm:**
```c
mem_used = mem_total - mem_available;
mem_usage_percent = (mem_used / mem_total) × 100;
mem_used_mb = mem_used / 1024;
```

**Formula:**
$$
\text{Memory Usage} = \left(\frac{\text{MemTotal} - \text{MemAvailable}}{\text{MemTotal}}\right) \times 100
$$

### 4.3 Network Usage

**Source:** `/proc/net/dev`

**Format:**
```
interface: rx_bytes rx_packets ... tx_bytes tx_packets ...
```

**Algorithm:**
```c
// Calculate delta (over 5 seconds)
rx_delta = current_rx_bytes - previous_rx_bytes;
tx_delta = current_tx_bytes - previous_tx_bytes;

// Convert to Mbps
rx_speed_mbps = (rx_delta × 8) / (5 × 1024 × 1024);
tx_speed_mbps = (tx_delta × 8) / (5 × 1024 × 1024);
```

**Formula:**
$$
\text{Speed (Mbps)} = \frac{\text{Bytes} \times 8}{5 \times 1024 \times 1024}
$$

---

## 5. ERROR HANDLING

### 5.1 Pipe Creation Failures
```c
if (pipe(cpu_pipe) == -1) {
    perror("pipe");
    // Cleanup previously created resources
    return EXIT_FAILURE;
}
```

### 5.2 Fork Failures
```c
if (pid == -1) {
    perror("fork");
    // Close all pipes
    // Exit gracefully
}
```

### 5.3 File Open Errors
```c
fd = open(filepath, O_RDONLY);
if (fd == -1) {
    perror("open");
    return -1;  // Caller handles error
}
```

### 5.4 Resource Cleanup
```c
// Always close file descriptors
close(pipe_fd);

// In parent: wait for children
waitpid(pid, NULL, 0);
```

---

## 6. COMPILATION & EXECUTION

### 6.1 Using Bash Script
```bash
./run.sh
```

**Features:**
- Checks for GCC installation
- Verifies source file exists
- Compiles with optimization flags
- Executes the monitor

### 6.2 Using Makefile
```bash
make          # Compile
make run      # Compile and execute
make clean    # Remove binaries
```

### 6.3 Manual Compilation
```bash
gcc -std=c99 -Wall -Wextra -O2 monitor.c -o monitor
./monitor
```

**Compiler Flags Explained:**
- `-std=c99`: Use C99 standard
- `-Wall`: Enable all warnings
- `-Wextra`: Enable extra warnings
- `-O2`: Optimization level 2

---

## 7. DATA STRUCTURES

### 7.1 CPU Statistics Structure
```c
typedef struct {
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
} CPUStats;
```

### 7.2 Buffer Definitions
```c
#define BUFFER_SIZE 4096        // /proc file reading
#define PIPE_MSG_SIZE 256       // Pipe communication
```

---

## 8. PERFORMANCE CONSIDERATIONS

### 8.1 Refresh Rate
- **Child Processes:** 5-second intervals (as per spec)
- **Parent Display:** 1-second updates
- **Rationale:** Balance between CPU usage and data freshness

### 8.2 Non-Blocking Pipes
- Prevents parent from stalling
- Allows smooth UI updates
- Uses last available data if new data not ready

### 8.3 Memory Efficiency
- Stack-allocated buffers (no dynamic allocation)
- Minimal memory footprint per process
- Efficient string operations

---

## 9. FILE STRUCTURE

```
Resource_Monitor/
├── monitor.c              # Main implementation (21 KB)
├── run.sh                 # Execution script (5.3 KB)
├── Makefile              # Build automation (2.2 KB)
├── README.md             # User documentation (9.1 KB)
├── DOCUMENTATION.md      # Technical documentation (this file)
├── monitor               # Compiled executable
└── system_monitor.log    # Runtime log file
```

---

## 10. TESTING METHODOLOGY

### 10.1 Compilation Test
```bash
gcc -std=c99 -Wall -Wextra -O2 monitor.c -o monitor
# Expected: No warnings or errors
```

### 10.2 Execution Test
```bash
./monitor
# Expected: Display updates every second
#           No crashes or segmentation faults
#           Graceful exit on Ctrl+C
```

### 10.3 Data Validation
- Compare CPU usage with `top` command
- Verify memory stats against `free -m`
- Check network data with `ifconfig` or `ip`

---

## 11. LIMITATIONS & FUTURE ENHANCEMENTS

### 11.1 Current Limitations
- Single network interface tracking
- No GPU monitoring
- No disk I/O statistics
- Text-based UI only

### 11.2 Possible Enhancements
- Add disk I/O monitoring (`/proc/diskstats`)
- Support multiple network interfaces
- Implement ncurses for better UI
- Add historical graphs
- Export data to CSV/JSON
- Web-based dashboard

---

## 12. LEARNING OUTCOMES

### 12.1 System Programming Concepts
✅ Process creation and management  
✅ Inter-process communication  
✅ File descriptor management  
✅ Signal handling  
✅ Resource cleanup  

### 12.2 Linux-Specific Knowledge
✅ `/proc` filesystem structure  
✅ System call interface  
✅ POSIX standards  
✅ Low-level I/O operations  

### 12.3 C Programming Skills
✅ Pointer manipulation  
✅ Structure usage  
✅ String parsing  
✅ Error handling patterns  
✅ Code organization  

---

## 13. REFERENCES

1. **Linux Man Pages**
   - `man 2 fork` - Process creation
   - `man 2 pipe` - Pipe creation
   - `man 2 read` - Read system call
   - `man 2 write` - Write system call
   - `man 5 proc` - Proc filesystem

2. **Standards**
   - POSIX.1-2008 Standard
   - C99 ISO/IEC 9899:1999

3. **Books**
   - "Advanced Programming in the UNIX Environment" by W. Richard Stevens
   - "The Linux Programming Interface" by Michael Kerrisk

---

## 14. CONCLUSION

This project successfully demonstrates a production-quality system resource monitor using pure C and POSIX system calls. The implementation showcases:

- **Robust Architecture:** Multi-process design with efficient IPC
- **Error Handling:** Comprehensive error checking and resource management
- **Performance:** Optimized with non-blocking I/O and minimal overhead
- **Usability:** Professional UI with logging capabilities
- **Maintainability:** Well-documented, modular code structure

The monitor serves as an excellent educational tool for understanding Linux system programming fundamentals while providing practical utility as a lightweight system monitoring solution.

---

**Project Completed:** December 2, 2025  
**Author:** Muhammad Fasih  
**Course:** Linux System Programming  
