/*
 * ============================================================================
 * Real-Time System Resource Monitor
 * ============================================================================
 * Course: Linux System Programming
 * Language: C (C99 Standard)
 * System: Linux (Ubuntu)
 * 
 * Architecture:
 *   - Parent Process: Dashboard/Display Handler
 *   - Child Process 1: CPU Monitor (reads /proc/stat)
 *   - Child Process 2: Memory Monitor (reads /proc/meminfo)
 *   - Child Process 3: Network Monitor (reads /proc/net/dev)
 * 
 * IPC Mechanism: Unnamed Pipes (pipe())
 * System Calls Used: fork(), pipe(), open(), read(), write(), close(), sleep()
 * ============================================================================
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>

/* Buffer sizes for reading /proc files */
#define BUFFER_SIZE 4096
#define PIPE_MSG_SIZE 256
#define LOG_FILE "system_monitor.log"

/* ANSI color codes for better terminal output */
#define COLOR_RESET   "\033[0m"
#define COLOR_CYAN    "\033[1;36m"
#define COLOR_GREEN   "\033[1;32m"
#define COLOR_YELLOW  "\033[1;33m"
#define COLOR_BLUE    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"

/* Structure to hold CPU statistics */
typedef struct {
    unsigned long long user;
    unsigned long long nice;
    unsigned long long system;
    unsigned long long idle;
    unsigned long long iowait;
    unsigned long long irq;
    unsigned long long softirq;
} CPUStats;

/* Previous CPU stats for calculating delta */
static CPUStats prev_cpu_stats = {0};

/*
 * Function: read_proc_file
 * ------------------------
 * Uses low-level system calls to read /proc files
 * 
 * Parameters:
 *   filepath: Path to the /proc file
 *   buffer: Buffer to store the read data
 *   size: Size of the buffer
 * 
 * Returns: Number of bytes read, or -1 on error
 */
ssize_t read_proc_file(const char *filepath, char *buffer, size_t size) {
    int fd;
    ssize_t bytes_read;
    
    /* Open file using low-level system call */
    fd = open(filepath, O_RDONLY);
    if (fd == -1) {
        perror("open");
        return -1;
    }
    
    /* Read file content */
    bytes_read = read(fd, buffer, size - 1);
    if (bytes_read == -1) {
        perror("read");
        close(fd);
        return -1;
    }
    
    /* Null-terminate the buffer */
    buffer[bytes_read] = '\0';
    
    /* Close file descriptor */
    close(fd);
    
    return bytes_read;
}

/*
 * Function: cpu_monitor_process
 * ------------------------------
 * Child Process 1: Monitors CPU usage by reading /proc/stat
 * 
 * Formula: CPU_Usage = ((user + nice + system) / total_time) * 100
 * 
 * Parameters:
 *   pipe_fd: File descriptor for writing to pipe
 */
void cpu_monitor_process(int pipe_fd) {
    char buffer[BUFFER_SIZE];
    char message[PIPE_MSG_SIZE];
    CPUStats current_stats;
    
    while (1) {
        /* Read /proc/stat using system calls */
        ssize_t bytes_read = read_proc_file("/proc/stat", buffer, BUFFER_SIZE);
        
        if (bytes_read > 0) {
            /* Parse the first line (cpu aggregated stats) */
            sscanf(buffer, "cpu %llu %llu %llu %llu %llu %llu %llu",
                   &current_stats.user,
                   &current_stats.nice,
                   &current_stats.system,
                   &current_stats.idle,
                   &current_stats.iowait,
                   &current_stats.irq,
                   &current_stats.softirq);
            
            /* Calculate CPU usage percentage */
            if (prev_cpu_stats.user != 0) {  /* Not first iteration */
                unsigned long long prev_idle = prev_cpu_stats.idle + prev_cpu_stats.iowait;
                unsigned long long curr_idle = current_stats.idle + current_stats.iowait;
                
                unsigned long long prev_total = prev_cpu_stats.user + prev_cpu_stats.nice +
                                                prev_cpu_stats.system + prev_idle +
                                                prev_cpu_stats.irq + prev_cpu_stats.softirq;
                
                unsigned long long curr_total = current_stats.user + current_stats.nice +
                                                current_stats.system + curr_idle +
                                                current_stats.irq + current_stats.softirq;
                
                unsigned long long total_diff = curr_total - prev_total;
                unsigned long long idle_diff = curr_idle - prev_idle;
                
                double cpu_usage = 0.0;
                if (total_diff > 0) {
                    cpu_usage = ((double)(total_diff - idle_diff) / total_diff) * 100.0;
                }
                
                /* Format message for pipe */
                snprintf(message, PIPE_MSG_SIZE, "CPU:%.2f%%", cpu_usage);
                
                /* Write to pipe using system call */
                ssize_t bytes_written = write(pipe_fd, message, strlen(message) + 1);
                (void)bytes_written;  /* Suppress unused warning */
            }
            
            /* Store current stats for next iteration */
            prev_cpu_stats = current_stats;
        }
        
        /* Sleep for 5 seconds as per requirements */
        sleep(5);
    }
}

/*
 * Function: memory_monitor_process
 * ---------------------------------
 * Child Process 2: Monitors Memory usage by reading /proc/meminfo
 * 
 * Formula: Mem_Usage_Percent = ((MemTotal - MemAvailable) / MemTotal) * 100
 * 
 * Parameters:
 *   pipe_fd: File descriptor for writing to pipe
 */
void memory_monitor_process(int pipe_fd) {
    char buffer[BUFFER_SIZE];
    char message[PIPE_MSG_SIZE];
    
    while (1) {
        /* Read /proc/meminfo using system calls */
        ssize_t bytes_read = read_proc_file("/proc/meminfo", buffer, BUFFER_SIZE);
        
        if (bytes_read > 0) {
            unsigned long mem_total = 0, mem_available = 0;
            char *line = strtok(buffer, "\n");
            
            /* Parse MemTotal and MemAvailable */
            while (line != NULL) {
                if (strncmp(line, "MemTotal:", 9) == 0) {
                    sscanf(line, "MemTotal: %lu kB", &mem_total);
                } else if (strncmp(line, "MemAvailable:", 13) == 0) {
                    sscanf(line, "MemAvailable: %lu kB", &mem_available);
                    break;  /* Found both values */
                }
                line = strtok(NULL, "\n");
            }
            
            /* Calculate memory usage */
            if (mem_total > 0) {
                unsigned long mem_used = mem_total - mem_available;
                double mem_usage_percent = ((double)mem_used / mem_total) * 100.0;
                
                /* Convert to MB for better readability */
                double mem_used_mb = mem_used / 1024.0;
                double mem_total_mb = mem_total / 1024.0;
                
                /* Format message for pipe */
                snprintf(message, PIPE_MSG_SIZE, 
                         "MEM:%.2f%%|%.2fMB/%.2fMB", 
                         mem_usage_percent, mem_used_mb, mem_total_mb);
                
                /* Write to pipe using system call */
                ssize_t bytes_written = write(pipe_fd, message, strlen(message) + 1);
                (void)bytes_written;  /* Suppress unused warning */
            }
        }
        
        /* Sleep for 5 seconds */
        sleep(5);
    }
}

/*
 * Function: network_monitor_process
 * ----------------------------------
 * Child Process 3: Monitors Network usage by reading /proc/net/dev
 * 
 * Tracks RX (Received) and TX (Transmitted) bytes/packets
 * 
 * Parameters:
 *   pipe_fd: File descriptor for writing to pipe
 */
void network_monitor_process(int pipe_fd) {
    char buffer[BUFFER_SIZE];
    char message[PIPE_MSG_SIZE];
    static unsigned long long prev_rx_bytes = 0, prev_tx_bytes = 0;
    
    while (1) {
        /* Read /proc/net/dev using system calls */
        ssize_t bytes_read = read_proc_file("/proc/net/dev", buffer, BUFFER_SIZE);
        
        if (bytes_read > 0) {
            char *line = strtok(buffer, "\n");
            unsigned long long rx_bytes = 0, tx_bytes = 0;
            char interface[32] = "N/A";
            int found_interface = 0;
            
            /* Skip first two header lines */
            if (line) line = strtok(NULL, "\n");
            if (line) line = strtok(NULL, "\n");
            
            /* Find active network interface (skip loopback) */
            while (line != NULL) {
                char iface[32];
                unsigned long long r_bytes, r_packets, t_bytes, t_packets;
                
                /* Parse network interface line */
                if (sscanf(line, " %31[^:]: %llu %llu %*u %*u %*u %*u %*u %*u %llu %llu",
                          iface, &r_bytes, &r_packets, &t_bytes, &t_packets) == 5) {
                    
                    /* Skip loopback interface */
                    if (strcmp(iface, "lo") != 0 && (r_bytes > 0 || t_bytes > 0)) {
                        rx_bytes = r_bytes;
                        tx_bytes = t_bytes;
                        strncpy(interface, iface, sizeof(interface) - 1);
                        interface[sizeof(interface) - 1] = '\0';  /* Ensure null termination */
                        found_interface = 1;
                        break;  /* Use first active interface */
                    }
                }
                line = strtok(NULL, "\n");
            }
            
            if (found_interface) {
                /* Calculate delta (speed) if not first iteration */
                double rx_speed_mbps = 0.0, tx_speed_mbps = 0.0;
                
                if (prev_rx_bytes > 0) {
                    /* Convert bytes/5sec to Mbps */
                    rx_speed_mbps = ((rx_bytes - prev_rx_bytes) * 8.0) / (5.0 * 1024.0 * 1024.0);
                    tx_speed_mbps = ((tx_bytes - prev_tx_bytes) * 8.0) / (5.0 * 1024.0 * 1024.0);
                }
                
                prev_rx_bytes = rx_bytes;
                prev_tx_bytes = tx_bytes;
                
                /* Convert total to MB */
                double rx_mb = rx_bytes / (1024.0 * 1024.0);
                double tx_mb = tx_bytes / (1024.0 * 1024.0);
                
                /* Format message for pipe */
                snprintf(message, PIPE_MSG_SIZE, 
                         "NET:%s|RX:%.2fMB(%.2fMbps)|TX:%.2fMB(%.2fMbps)",
                         interface, rx_mb, rx_speed_mbps, tx_mb, tx_speed_mbps);
                
                /* Write to pipe using system call */
                ssize_t bytes_written = write(pipe_fd, message, strlen(message) + 1);
                (void)bytes_written;  /* Suppress unused warning */
            }
        }
        
        /* Sleep for 5 seconds */
        sleep(5);
    }
}

/*
 * Function: get_hostname
 * ----------------------
 * Retrieves system hostname
 * 
 * Parameters:
 *   hostname: Buffer to store hostname
 *   size: Size of buffer
 */
void get_hostname(char *hostname, size_t size) {
    if (gethostname(hostname, size) == -1) {
        strncpy(hostname, "Unknown", size);
    }
}

/*
 * Function: get_timestamp
 * -----------------------
 * Gets current timestamp in readable format
 * 
 * Parameters:
 *   timestamp: Buffer to store timestamp
 *   size: Size of buffer
 */
void get_timestamp(char *timestamp, size_t size) {
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(timestamp, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

/*
 * Function: display_dashboard
 * ----------------------------
 * Parent Process: Displays formatted dashboard with received data
 * 
 * Parameters:
 *   cpu_data: CPU usage data
 *   mem_data: Memory usage data
 *   net_data: Network usage data
 *   log_fd: Log file descriptor for writing logs
 */
void display_dashboard(const char *cpu_data, const char *mem_data, 
                       const char *net_data, int log_fd) {
    char timestamp[64];
    char hostname[128];
    char log_entry[512];
    
    get_timestamp(timestamp, sizeof(timestamp));
    get_hostname(hostname, sizeof(hostname));
    
    /* Clear screen using ANSI escape code */
    const char *clear_screen = "\033[2J\033[H";
    ssize_t bytes_written = write(STDOUT_FILENO, clear_screen, strlen(clear_screen));
    (void)bytes_written;  /* Suppress unused warning */
    
    /* Display header */
    printf("%s╔════════════════════════════════════════════════════════════════════════╗%s\n", 
           COLOR_CYAN, COLOR_RESET);
    printf("%s║        REAL-TIME SYSTEM RESOURCE MONITOR (Linux Ubuntu)               ║%s\n", 
           COLOR_CYAN, COLOR_RESET);
    printf("%s╠════════════════════════════════════════════════════════════════════════╣%s\n", 
           COLOR_CYAN, COLOR_RESET);
    printf("%s║%s  Hostname: %-58s %s║%s\n", 
           COLOR_CYAN, COLOR_GREEN, hostname, COLOR_CYAN, COLOR_RESET);
    printf("%s║%s  Timestamp: %-57s %s║%s\n", 
           COLOR_CYAN, COLOR_GREEN, timestamp, COLOR_CYAN, COLOR_RESET);
    printf("%s╠════════════════════════════════════════════════════════════════════════╣%s\n", 
           COLOR_CYAN, COLOR_RESET);
    
    /* Display CPU data */
    printf("%s║%s  CPU USAGE:%s                                                              %s║%s\n", 
           COLOR_CYAN, COLOR_YELLOW, COLOR_RESET, COLOR_CYAN, COLOR_RESET);
    printf("%s║%s    %s%-64s  %s║%s\n", 
           COLOR_CYAN, COLOR_RESET, COLOR_GREEN, cpu_data, COLOR_CYAN, COLOR_RESET);
    printf("%s╠════════════════════════════════════════════════════════════════════════╣%s\n", 
           COLOR_CYAN, COLOR_RESET);
    
    /* Display Memory data */
    printf("%s║%s  MEMORY USAGE:%s                                                           %s║%s\n", 
           COLOR_CYAN, COLOR_YELLOW, COLOR_RESET, COLOR_CYAN, COLOR_RESET);
    printf("%s║%s    %s%-64s  %s║%s\n", 
           COLOR_CYAN, COLOR_RESET, COLOR_GREEN, mem_data, COLOR_CYAN, COLOR_RESET);
    printf("%s╠════════════════════════════════════════════════════════════════════════╣%s\n", 
           COLOR_CYAN, COLOR_RESET);
    
    /* Display Network data */
    printf("%s║%s  NETWORK USAGE:%s                                                          %s║%s\n", 
           COLOR_CYAN, COLOR_YELLOW, COLOR_RESET, COLOR_CYAN, COLOR_RESET);
    printf("%s║%s    %s%-64s  %s║%s\n", 
           COLOR_CYAN, COLOR_RESET, COLOR_GREEN, net_data, COLOR_CYAN, COLOR_RESET);
    printf("%s╠════════════════════════════════════════════════════════════════════════╣%s\n", 
           COLOR_CYAN, COLOR_RESET);
    
    printf("%s║%s  Refresh Rate: 5 seconds | Press Ctrl+C to exit                       %s║%s\n", 
           COLOR_CYAN, COLOR_BLUE, COLOR_CYAN, COLOR_RESET);
    printf("%s╚════════════════════════════════════════════════════════════════════════╝%s\n", 
           COLOR_CYAN, COLOR_RESET);
    
    fflush(stdout);
    
    /* Write to log file using low-level system call */
    if (log_fd != -1) {
        snprintf(log_entry, sizeof(log_entry), 
                 "[%s] %s | %s | %s\n", 
                 timestamp, cpu_data, mem_data, net_data);
        ssize_t bytes_written = write(log_fd, log_entry, strlen(log_entry));
        (void)bytes_written;  /* Suppress unused warning */
    }
}

/*
 * Function: main
 * --------------
 * Main function: Creates pipes, forks child processes, and manages IPC
 * 
 * Returns: EXIT_SUCCESS on normal termination, EXIT_FAILURE on error
 */
int main(void) {
    /* Pipe file descriptors: [0] = read end, [1] = write end */
    int cpu_pipe[2], mem_pipe[2], net_pipe[2];
    pid_t cpu_pid, mem_pid, net_pid;
    int log_fd;
    
    /* Buffers for reading from pipes */
    char cpu_data[PIPE_MSG_SIZE] = "Initializing...";
    char mem_data[PIPE_MSG_SIZE] = "Initializing...";
    char net_data[PIPE_MSG_SIZE] = "Initializing...";
    
    /* Open log file using low-level system call */
    log_fd = open(LOG_FILE, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log_fd == -1) {
        perror("Failed to open log file");
        /* Continue without logging */
    }
    
    /* Create pipes for IPC */
    if (pipe(cpu_pipe) == -1) {
        perror("CPU pipe creation failed");
        return EXIT_FAILURE;
    }
    
    if (pipe(mem_pipe) == -1) {
        perror("Memory pipe creation failed");
        close(cpu_pipe[0]);
        close(cpu_pipe[1]);
        return EXIT_FAILURE;
    }
    
    if (pipe(net_pipe) == -1) {
        perror("Network pipe creation failed");
        close(cpu_pipe[0]);
        close(cpu_pipe[1]);
        close(mem_pipe[0]);
        close(mem_pipe[1]);
        return EXIT_FAILURE;
    }
    
    /* Fork Child Process 1: CPU Monitor */
    cpu_pid = fork();
    if (cpu_pid == -1) {
        perror("Failed to fork CPU monitor process");
        return EXIT_FAILURE;
    }
    
    if (cpu_pid == 0) {
        /* Child Process 1: CPU Monitor */
        close(cpu_pipe[0]);  /* Close read end */
        close(mem_pipe[0]);  /* Close unused pipes */
        close(mem_pipe[1]);
        close(net_pipe[0]);
        close(net_pipe[1]);
        
        cpu_monitor_process(cpu_pipe[1]);
        
        close(cpu_pipe[1]);
        exit(EXIT_SUCCESS);
    }
    
    /* Fork Child Process 2: Memory Monitor */
    mem_pid = fork();
    if (mem_pid == -1) {
        perror("Failed to fork Memory monitor process");
        return EXIT_FAILURE;
    }
    
    if (mem_pid == 0) {
        /* Child Process 2: Memory Monitor */
        close(mem_pipe[0]);  /* Close read end */
        close(cpu_pipe[0]);  /* Close unused pipes */
        close(cpu_pipe[1]);
        close(net_pipe[0]);
        close(net_pipe[1]);
        
        memory_monitor_process(mem_pipe[1]);
        
        close(mem_pipe[1]);
        exit(EXIT_SUCCESS);
    }
    
    /* Fork Child Process 3: Network Monitor */
    net_pid = fork();
    if (net_pid == -1) {
        perror("Failed to fork Network monitor process");
        return EXIT_FAILURE;
    }
    
    if (net_pid == 0) {
        /* Child Process 3: Network Monitor */
        close(net_pipe[0]);  /* Close read end */
        close(cpu_pipe[0]);  /* Close unused pipes */
        close(cpu_pipe[1]);
        close(mem_pipe[0]);
        close(mem_pipe[1]);
        
        network_monitor_process(net_pipe[1]);
        
        close(net_pipe[1]);
        exit(EXIT_SUCCESS);
    }
    
    /* Parent Process: Dashboard/Display Handler */
    /* Close write ends of all pipes (not needed in parent) */
    close(cpu_pipe[1]);
    close(mem_pipe[1]);
    close(net_pipe[1]);
    
    /* Set pipes to non-blocking mode for efficient reading */
    fcntl(cpu_pipe[0], F_SETFL, O_NONBLOCK);
    fcntl(mem_pipe[0], F_SETFL, O_NONBLOCK);
    fcntl(net_pipe[0], F_SETFL, O_NONBLOCK);
    
    /* Main display loop */
    while (1) {
        ssize_t bytes_read;
        
        /* Read from CPU pipe */
        bytes_read = read(cpu_pipe[0], cpu_data, PIPE_MSG_SIZE - 1);
        if (bytes_read > 0) {
            cpu_data[bytes_read] = '\0';
        }
        
        /* Read from Memory pipe */
        bytes_read = read(mem_pipe[0], mem_data, PIPE_MSG_SIZE - 1);
        if (bytes_read > 0) {
            mem_data[bytes_read] = '\0';
        }
        
        /* Read from Network pipe */
        bytes_read = read(net_pipe[0], net_data, PIPE_MSG_SIZE - 1);
        if (bytes_read > 0) {
            net_data[bytes_read] = '\0';
        }
        
        /* Display dashboard with current data */
        display_dashboard(cpu_data, mem_data, net_data, log_fd);
        
        /* Sleep briefly to avoid busy waiting */
        sleep(1);
    }
    
    /* Cleanup (unreachable in normal execution) */
    close(cpu_pipe[0]);
    close(mem_pipe[0]);
    close(net_pipe[0]);
    
    if (log_fd != -1) {
        close(log_fd);
    }
    
    /* Wait for child processes */
    waitpid(cpu_pid, NULL, 0);
    waitpid(mem_pid, NULL, 0);
    waitpid(net_pid, NULL, 0);
    
    return EXIT_SUCCESS;
}
