# Real-Time System Resource Monitor

A professional text-based system resource monitor for Linux (Ubuntu) built using **C Language** and **POSIX System Calls** with **Inter-Process Communication (IPC)**.

## 📋 Project Overview

This project demonstrates advanced Linux system programming concepts including:
- **Process Management**: Using `fork()` to create parallel monitoring processes
- **Inter-Process Communication**: Using `pipe()` for data exchange between processes
- **Low-Level I/O**: Using `open()`, `read()`, `write()`, `close()` system calls
- **Proc Filesystem**: Reading `/proc/stat`, `/proc/meminfo`, `/proc/net/dev`

## 🏗️ Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                    PARENT PROCESS                           │
│              (Dashboard & Display Handler)                  │
│                                                             │
│  Reads from 3 pipes, displays formatted output,            │
│  and logs data to system_monitor.log                       │
└──────────┬──────────────┬──────────────┬───────────────────┘
           │              │              │
      PIPE 1         PIPE 2         PIPE 3
           │              │              │
┌──────────▼─────┐ ┌──────▼──────┐ ┌─────▼───────────┐
│ CHILD PROCESS 1│ │CHILD PROCESS│ │ CHILD PROCESS 3 │
│  CPU Monitor   │ │2 Memory Mon │ │ Network Monitor │
│                │ │             │ │                 │
│ /proc/stat     │ │/proc/meminfo│ │ /proc/net/dev   │
└────────────────┘ └─────────────┘ └─────────────────┘
```

## 📊 Features

### 1. **CPU Usage Monitor**
- Reads `/proc/stat` every 5 seconds
- Calculates CPU usage percentage using the formula:
  ```
  CPU_Usage = ((user + nice + system) / total_time) × 100
  ```
- Tracks delta between measurements for accurate real-time usage

### 2. **Memory Usage Monitor**
- Reads `/proc/meminfo` every 5 seconds
- Extracts `MemTotal` and `MemAvailable`
- Calculates memory usage:
  ```
  Memory_Usage = ((MemTotal - MemAvailable) / MemTotal) × 100
  ```
- Displays usage in MB and percentage

### 3. **Network Usage Monitor**
- Reads `/proc/net/dev` every 5 seconds
- Detects active network interface (skips loopback)
- Tracks RX (Received) and TX (Transmitted) bytes
- Calculates transfer speed in Mbps
- Shows total data transferred in MB

### 4. **Real-Time Dashboard**
- Clean ASCII-bordered terminal UI
- Color-coded output for better readability
- Shows timestamp and hostname
- Updates every 1 second with latest data
- Non-blocking pipe reads for responsive UI

### 5. **Logging System**
- Logs all metrics to `system_monitor.log`
- Timestamped entries for historical analysis
- Uses low-level file I/O (`open()`, `write()`)

## 🔧 Technical Implementation

### System Calls Used
- `fork()` - Create child processes
- `pipe()` - Create unnamed pipes for IPC
- `open()` - Open `/proc` files and log file
- `read()` - Read file contents and pipe data
- `write()` - Write to pipes, stdout, and log file
- `close()` - Close file descriptors
- `sleep()` - Control refresh intervals
- `fcntl()` - Set pipes to non-blocking mode

### Process Communication Flow
1. Parent creates 3 pipes (one for each child)
2. Parent forks 3 child processes
3. Each child:
   - Closes unused pipe ends
   - Enters infinite loop
   - Reads `/proc` file every 5 seconds
   - Calculates metrics
   - Writes results to its pipe
4. Parent:
   - Closes write ends of pipes
   - Reads from all pipes (non-blocking)
   - Updates dashboard display
   - Logs data to file

## 🚀 Usage

### Quick Start
```bash
./run.sh
```

The script will:
1. Check for GCC compiler
2. Verify source file exists
3. Compile `monitor.c`
4. Execute the monitor

### Manual Compilation & Execution
```bash
# Compile
gcc -std=c99 -Wall -Wextra -O2 monitor.c -o monitor

# Run
./monitor
```

### Exit
Press `Ctrl+C` to stop the monitor gracefully.

## 📁 Project Structure

```
Resource_Monitor/
├── monitor.c           # Main C source code with IPC implementation
├── run.sh             # Bash script for compilation and execution
├── README.md          # This file
├── monitor            # Compiled executable (after running)
└── system_monitor.log # Log file (created during execution)
```

## 🔍 Code Highlights

### Fork and Pipe Creation
```c
int cpu_pipe[2], mem_pipe[2], net_pipe[2];

pipe(cpu_pipe);  // Create pipe for CPU data
cpu_pid = fork(); // Fork CPU monitor process

if (cpu_pid == 0) {
    close(cpu_pipe[0]);  // Child closes read end
    cpu_monitor_process(cpu_pipe[1]);
}
```

### Low-Level File Reading
```c
int fd = open("/proc/stat", O_RDONLY);
ssize_t bytes_read = read(fd, buffer, BUFFER_SIZE - 1);
buffer[bytes_read] = '\0';
close(fd);
```

### Non-Blocking Pipe Communication
```c
fcntl(cpu_pipe[0], F_SETFL, O_NONBLOCK);
bytes_read = read(cpu_pipe[0], cpu_data, PIPE_MSG_SIZE - 1);
```

## 📝 Requirements

- **OS**: Linux (Ubuntu) or compatible distribution
- **Compiler**: GCC (C99 standard)
- **Libraries**: Standard POSIX libraries (already included in Linux)

### Install GCC (if not installed)
```bash
sudo apt-get update
sudo apt-get install build-essential
```

## 🎨 Sample Output

```
╔════════════════════════════════════════════════════════════════════════╗
║        REAL-TIME SYSTEM RESOURCE MONITOR (Linux Ubuntu)               ║
╠════════════════════════════════════════════════════════════════════════╣
║  Hostname: ubuntu-machine                                              ║
║  Timestamp: 2025-12-02 13:24:15                                       ║
╠════════════════════════════════════════════════════════════════════════╣
║  CPU USAGE:                                                            ║
║    CPU:15.23%                                                          ║
╠════════════════════════════════════════════════════════════════════════╣
║  MEMORY USAGE:                                                         ║
║    MEM:42.15%|3456.78MB/8192.00MB                                     ║
╠════════════════════════════════════════════════════════════════════════╣
║  NETWORK USAGE:                                                        ║
║    NET:wlan0|RX:1234.56MB(0.45Mbps)|TX:567.89MB(0.12Mbps)            ║
╠════════════════════════════════════════════════════════════════════════╣
║  Refresh Rate: 5 seconds | Press Ctrl+C to exit                       ║
╚════════════════════════════════════════════════════════════════════════╝
```

## 🧪 Testing

The monitor has been tested on:
- Ubuntu 20.04 LTS
- Ubuntu 22.04 LTS

### Verify Compilation
```bash
gcc -std=c99 -Wall -Wextra -O2 monitor.c -o monitor
# Should compile with no warnings or errors
```

## 📖 Learning Outcomes

This project demonstrates:
1. ✅ Process creation and management with `fork()`
2. ✅ Inter-process communication using pipes
3. ✅ Low-level file I/O operations
4. ✅ Parsing `/proc` filesystem
5. ✅ Non-blocking I/O
6. ✅ Resource cleanup and error handling
7. ✅ Real-time data processing
8. ✅ C programming best practices

## 🐛 Error Handling

The code includes robust error handling for:
- Pipe creation failures
- Fork failures
- File open errors
- Read/write failures
- Proper cleanup of file descriptors

## 📄 License

This is an educational project for demonstrating Linux system programming concepts.

## 👨‍💻 Author

Muhammad Fasih

## 🔗 References

- Linux `man` pages: `man 2 fork`, `man 2 pipe`, `man 2 read`, `man 2 write`
- `/proc` filesystem documentation
- POSIX.1-2008 Standard

---

**Note**: This monitor requires Linux `/proc` filesystem and will not work on non-Linux systems.
