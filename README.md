# CS205 Assignment 3: Hot Dog Factory Simulation

A multi-threaded C program that simulates a concurrent hot dog production system using POSIX threads (pthreads).

## Overview

This program simulates a factory with:
- **Making machines** that produce hot dogs
- **Packing machines** that pack hot dogs
- A **hot dog pool** (circular buffer) that stores hot dogs between making and packing
- A **manager** (main thread) that coordinates the production

## Prerequisites

- A C compiler with pthread support (GCC recommended)
- POSIX-compliant operating system (Linux, macOS, or Windows with WSL/Cygwin)
- Make utility (optional, for using the Makefile)

## Compilation

### Using Makefile (Recommended)

```bash
make
```

This will compile the program and create an executable named `hotdog_manager`.

To clean compiled files and log output:
```bash
make clean
```

### Manual Compilation

```bash
gcc -Wall -Wextra -pthread -std=c11 -o hotdog_manager hotdog_manager.c
```

**Important flags:**
- `-pthread`: Enables POSIX thread support
- `-std=c11`: Uses C11 standard
- `-Wall -Wextra`: Enables additional compiler warnings

## Usage

Run the program with four command-line arguments:

```bash
./hotdog_manager <N> <S> <M> <P>
```

### Parameters

- **N**: Number of hot dogs to make (must be positive)
- **S**: Number of slots in the hot dog pool (must be less than N)
- **M**: Number of making machines (1 ≤ M ≤ 30)
- **P**: Number of packing machines (1 ≤ P ≤ 30)

### Example

```bash
./hotdog_manager 10 3 2 2
```

This command will:
- Produce 10 hot dogs
- Use a pool with 3 slots
- Create 2 making machines (m1, m2)
- Create 2 packing machines (p1, p2)

## Output

The program creates a log file named `log.txt` in the current directory. The log file contains:

1. **Header**: Production parameters
   ```
   order:10
   capacity:3
   making machines:2
   packing machines:2
   -----
   ```

2. **Production Log**: Records of hot dogs being made and packed
   ```
   m1 puts 1
   m2 puts 2
   p1 gets 1 from m1
   ...
   ```

3. **Summary**: Statistics of hot dogs made and packed by each machine
   ```
   -----
   summary:
   m1 made 5
   m2 made 5
   p1 packed 5
   p2 packed 5
   ```

## Program Behavior

### Making Machines
- Each making machine is identified as `m1`, `m2`, ..., `mM`
- Takes 4 units of time to make one hot dog
- Takes 1 unit of time to send the hot dog to the pool
- Logs: `<machine_id> puts <hot_dog_id>`
- Stops when N hot dogs have been made

### Packing Machines
- Each packing machine is identified as `p1`, `p2`, ..., `pP`
- Takes 1 unit of time to take a hot dog from the pool
- Takes 2 units of time to pack the hot dog
- Logs: `<machine_id> gets <hot_dog_id> from <making_machine_id>`
- Stops when N hot dogs have been packed

### Hot Dog Pool
- Circular buffer with S slots
- First-come-first-serve (FIFO) ordering
- Making machines wait when pool is full
- Packing machines wait when pool is empty

## Notes

- The program uses thread synchronization (mutexes and condition variables) to ensure thread-safe operations
- All file I/O operations are synchronized to prevent race conditions
- The `do_work()` function simulates time-consuming operations
- The order of log entries may vary between runs due to concurrent execution

## Troubleshooting

**Compilation errors:**
- Ensure you have pthread support: `gcc --version` should show a recent version
- On some systems, you may need to use `-lpthread` instead of `-pthread`

**Runtime errors:**
- Ensure S < N (pool capacity must be less than number of hot dogs)
- Ensure 1 ≤ M, P ≤ 30 (machine counts must be within valid range)
- Check that you have write permissions in the current directory (for log.txt)

**Program hangs:**
- This usually indicates a deadlock. Check that all threads are properly synchronized
- Ensure the pool size S is reasonable (not too small relative to N)

## Files

- `hotdog_manager.c`: Main source code
- `Makefile`: Build configuration
- `README.md`: This file
- `log.txt`: Output log file (created at runtime)

