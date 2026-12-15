# erdemOS
Simple Linux userspace environment with a custom init system and shell (ersh) that boots with the host system's Linux kernel in QEMU.

![erdemOS 0.0.4](doc/erdemOS_0_0_4.png)

## Features
- **Custom init system** - Minimal init process with proper signal handling
- **ersh (Erdem Shell)** - Custom shell with built-in commands
- **Colorized output** - ANSI color support with erdemOS color scheme
- **Power management** - Integrated poweroff command
- **Static binaries** - Self-contained executables with no dependencies

## Requirements
- gcc (with static linking support)
- qemu-system-x86_64
- Linux kernel (available at /boot/vmlinuz-*)
- cpio, gzip

On Debian/Ubuntu: `sudo apt-get install build-essential qemu-system-x86 cpio gzip`

## Build and run
```bash
./build.sh   # Compiles init, ersh, and poweroff; creates initramfs
./run.sh     # Boots with host kernel in QEMU
./clean.sh   # Removes build artifacts
```

## Copyright and License
Copyright (c) 2025-2026 Erdem Ersoy (eersoy93)

Licensed with Apache License 2.0

Used with GitHub Copilot.
