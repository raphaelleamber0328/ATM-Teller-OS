# ATM Teller OS

## Project Overview

ATM Teller OS is an educational, bootable 32-bit operating system developed using C and x86 Assembly. It simulates an Automated Teller Machine while demonstrating fundamental operating system concepts, including task management, CPU scheduling, synchronization, resource allocation, and deadlock avoidance.

The system runs directly on a custom kernel using the GRUB bootloader and is tested through the QEMU emulator.

## Features

### ATM Banking System

- Account number validation
- Customer account login and logout
- Balance inquiry
- Cash deposit
- Cash withdrawal
- Insufficient funds detection
- Transaction amount validation
- Per-account transaction history
- Multiple teller simulation

### Operating System Features

- GRUB Multiboot-compatible kernel
- Global Descriptor Table (GDT)
- Interrupt Descriptor Table (IDT)
- Programmable Interrupt Controller (PIC)
- Programmable Interval Timer (PIT)
- Keyboard interrupt handling
- VGA text-mode display
- Kernel-level task management
- Cooperative CPU context switching
- Non-preemptive Shortest Job First scheduling
- Mutex synchronization
- Counting semaphores
- Banker's Algorithm for deadlock avoidance
- Task blocking and waking
- Optional kernel self-tests

## Technologies Used

| Technology | Purpose |
|---|---|
| C | Kernel and system functionality |
| x86 Assembly | Boot process and context switching |
| GCC | C compilation |
| NASM | Assembly compilation |
| GNU Make | Build automation |
| GNU LD | Kernel linking |
| GRUB | Operating system bootloader |
| QEMU | Operating system emulation |
| Ubuntu / WSL | Development environment |
| Visual Studio Code | Source code editing |
| Git and GitHub | Version control and collaboration |

## Project Structure

```
ATM-Teller-OS/
├── boot/
│   └── boot.asm
├── iso/
│   └── boot/
│       └── grub/
│           └── grub.cfg
├── kernel/
│   ├── arch/
│   │   └── i386/
│   ├── banking/
│   │   ├── account.c
│   │   ├── account.h
│   │   ├── banking.c
│   │   ├── banking.h
│   │   ├── history.c
│   │   └── history.h
│   ├── drivers/
│   │   ├── keyboard/
│   │   ├── timer/
│   │   └── video/
│   ├── process/
│   │   ├── context_switch.asm
│   │   ├── scheduler.c
│   │   ├── scheduler.h
│   │   ├── task.c
│   │   └── task.h
│   ├── resource/
│   │   ├── banker.c
│   │   └── banker.h
│   ├── shell/
│   ├── sync/
│   │   ├── mutex.c
│   │   ├── mutex.h
│   │   ├── semaphore.c
│   │   └── semaphore.h
│   ├── teller/
│   │   ├── teller.c
│   │   └── teller.h
│   └── kernel.c
├── linker.ld
├── Makefile
└── README.md
```

## Installation and Setup

### Prerequisites

An Ubuntu Linux environment or Windows Subsystem for Linux (WSL) is recommended.

Install the required development tools:

```bash
sudo apt update
sudo apt install build-essential gcc-multilib nasm binutils grub-common grub-pc-bin xorriso qemu-system-x86 git
```

### Clone the Repository

```bash
git clone https://github.com/raphaelleamber0328/ATM-Teller-OS.git
cd ATM-Teller-OS
```

Before the development branch is merged, switch to the implemented version using:

```bash
git switch samantha-concurrency
```

### Build and Run

```bash
make clean
make check
make run
```

Alternatively, execute all three commands together:

```bash
make clean && make check && make run
```

The operating system will launch inside QEMU.

## ATM Transaction Menu

The ATM interface provides the following options:

1. Check Balance
2. Deposit
3. Withdraw
4. Logout
5. Multiple Teller Simulation
6. Transaction History

## System Architecture

Customer transactions pass through the following components:

```
Customer Input
      |
Kernel Task Creation
      |
SJF Scheduler
      |
Banker's Algorithm
      |
Semaphore
      |
Mutex
      |
Banking Operations
      |
Transaction History
      |
ATM Interface
```

Successful deposits and withdrawals are recorded in the corresponding customer's transaction history.

## Operating System Concepts

### Task Management and Context Switching

Each kernel task has its own task control block and independent stack.

The context-switching routine is implemented using x86 Assembly. It saves the necessary CPU registers and stack pointer before transferring execution to another task.

Supported task states include:

- READY
- RUNNING
- BLOCKED
- FINISHED

### Shortest Job First Scheduling

The scheduler selects the ready task with the shortest estimated CPU burst time.

The implementation uses cooperative, non-preemptive scheduling. Tasks can voluntarily yield execution or block while waiting for resources.

Equal burst times are resolved using task creation order.

### Mutex Synchronization

Mutexes provide mutual exclusion when accessing shared account balances.

Only the owning task can release a mutex. Other tasks requesting an occupied mutex enter the BLOCKED state until they are awakened.

This mechanism prevents conflicting access to shared banking resources.

### Counting Semaphores

Counting semaphores manage limited resource permits.

When no permits are available, requesting tasks are blocked. Releasing a permit allows waiting tasks to become ready and attempt resource acquisition again.

### Banker's Algorithm

Banker's Algorithm is implemented to avoid unsafe resource allocations.

The system maintains the following resource allocation structures:

- Available resource vector
- Maximum resource matrix
- Allocation matrix
- Need matrix

The remaining resource requirement is calculated using:

```
Need = Maximum - Allocation
```

Before granting a resource request, the algorithm tentatively allocates the resources and checks whether a safe completion sequence exists.

Safe requests are granted, while unsafe requests are rejected and their tentative allocations are rolled back.

### Multiple Teller Simulation

The multiple teller simulation demonstrates cooperation between kernel tasks, scheduling, synchronization, and resource management.

Three teller tasks perform deposit, withdrawal, and balance inquiry operations using the existing banking functions.

The demonstration intentionally creates resource contention to verify task blocking, resource release, and task resumption.

The original account balance is restored after the demonstration, and simulated transactions are excluded from customer transaction history.

### Transaction History

Each account stores up to 20 recent successful transactions.

Each transaction record contains:

- Transaction ID
- Transaction type
- Transaction amount
- Balance after the transaction

When the storage limit is reached, the oldest record is removed.

Failed transactions are not recorded.

## Kernel Self-Tests

Development tests are preserved inside `kernel/kernel.c`.

To enable the startup tests, change:

```c
#define ENABLE_STARTUP_TESTS 0
```

To:

```c
#define ENABLE_STARTUP_TESTS 1
```

The available tests include:

- CPU context switching
- SJF scheduling
- Mutex synchronization
- Semaphore synchronization
- Banker's Algorithm
- Integrated multiple teller simulation

Set the value back to `0` to boot directly into the ATM interface.

Rebuild the operating system after changing this setting.

## Testing

The following components have been manually tested using QEMU:

| Component | Result |
|---|---|
| Kernel compilation | Passed |
| Multiboot verification | Passed |
| CPU context switching | Passed |
| SJF scheduling | Passed |
| Mutex synchronization | Passed |
| Semaphore synchronization | Passed |
| Banker's Algorithm | Passed |
| Multiple teller integration | Passed |
| Transaction history | Passed |
| Scheduled customer transactions | Passed |
| ATM interface | Passed |

## System Limitations

- The operating system uses single-core cooperative scheduling.
- CPU burst times are predefined estimates rather than measured execution times.
- Interactive customer transactions are submitted one at a time.
- Multiple-task resource contention is demonstrated through the multiple teller simulation.
- Account balances and transaction history are stored in RAM and reset after reboot.
- Transaction history is limited to 20 records per account.
- Account number authentication is intended for educational demonstration and is not production-grade banking security.
- Cash dispensers, printers, and other banking resources are modeled in software.

## Project Objective

The objective of ATM Teller OS is to demonstrate the practical application of fundamental operating system principles within a simulated banking environment.

The project integrates low-level kernel development with CPU scheduling, synchronization, deadlock avoidance, resource management, and banking operations to provide a functional educational operating system.

## Developers

- Raphaelle Amber Lerio
- Jade Chloe Gerona
- Shanna Leigh Heyrana
- Samantha Iza Tiu

## Disclaimer

ATM Teller OS is an academic project intended for educational and demonstration purposes. It is not designed for real-world financial transactions or production banking environments.