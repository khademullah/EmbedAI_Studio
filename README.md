
# EmbedAI_Studio Workbench
An institutional-grade, cross-platform Integrated Development Environment (IDE) purpose-built for high-assurance bare-metal software development and real-time static analysis. Powered by a robust C++/Qt framework, libclang Abstract Syntax Tree (AST) token parsing, and native toolchain automation pipelines, EmbedAI_Studio bridges the gap between low-level hardware nodes and advanced contextual code intelligence.

## Core Operational Features

### Static Algorithmic Big-O Profiling
Bypasses basic runtime profiling locks by implementing a recursive AST loop-nesting traversal engine inside libclang. Deduces exact computational complexity profiles (O(1), O(N), O(N^2)) statically before flashing code down to the stack frame.

### C/C++ Syntax Highlighting & Auto-Format Core
Enforces strict programming compliance policies in real time. Features an inline multi-preset clang-format invocation engine (Linux Kernel, Google C++, LLVM configurations) backed by a customized, line-numbered QSyntaxHighlighter canvas that styles logic paths instantly on the fly.

### Special Function Register (SFR) Silicon Tree Viewer
Eliminates tedious manual datasheet cross-referencing. Displays an interactive hardware peripheral silicon register map dashboard (GPIOA, USART1), tracking system bit transformations and register offsets in human-readable terms.

### One-Click In-System Programming (ISP)
Decouples development loops from external terminal scripts. Automatically spins up background openocd pipes over a non-blocking watchdog layer to flash, verify, and reset target microcontrollers directly via hardware USB debugging probes (ST-Link / J-Link).

## Toolchain Prerequisites

Ensure the following cross-compilation binaries, static analysis runtimes, and system headers are natively installed on your host Linux machine:

```bash
# 1. Base Compiler and Core Qt Graphics Development Suite
sudo apt update
sudo apt install -y build-essential qtbase5-dev qtchooser qt5-qmake qtbase5-dev-tools gcc g++

# 2. Clang Compiler Frontend and Python Binding Layers
sudo apt install -y clang libclang-dev python3 python3-pip clang-format
pip3 install clang

# 3. ARM GNU Embedded Toolchain and Hardware Flashing Servers
sudo apt install -y gcc-arm-none-eabi binutils-arm-none-eabi openocd

# 4. Multimedia Library Codec Headers (FUSE Video Storage Tracking Subsystems)
sudo apt install -y libfuse3-dev libzstd-dev libavcodec-dev libavformat-dev libavutil-dev ffmpeg
```

## Compilation & Deployment

To clone, map, and compile the workspace repository into a clean execution binary:

```bash
# Clone the repository
git clone https://github.com
cd EmbedAI_Studio

# Initialize the Qt Meta-Object Compiler (MOC) and generate the Makefile
qmake EmbedAI_Studio.pro

# Compile the target image layout with complete multi-threaded warning safety
make -j\$(nproc)

# Execute the local workbench app image natively
./EmbedAI_Studio
```

## Security & Compliance Policies

* **Zero-Warning Enforcement:** The project compilation tree explicitly binds warning parameters as error flags (QMAKE_CXXFLAGS += -Wall -Wextra -Werror) to maintain compiler-level parity with high-reliability system requirements.
* **Sandbox Safety:** The embedded parser scripts implement automated file boundary isolation safeguards, forcing libclang to drop external system macro noise and parse exclusively within your local virtual buffer file context.
* **USB Permission Rules:** If you meet low-level device access errors (Error: open failed) during flashing passes, force-inject the missing hardware controller permissions mapping profiles onto your host rules:
  ```bash
  sudo cp /usr/share/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
  sudo udevadm control --reload-rules && sudo udevadm trigger
  ```

## License and Compliance Requirements

Distributed under the strict terms of the **GNU General Public License v3.0 (GPL-3.0)**. 

### IP Protection and Copyleft Provisions
* **RecPRO_Mandatory Disclosures:** Any modifications, expansions, or adaptations of the `EmbedAI_Studio` core layout engines, compilers, or front-end interface modules must be completely open-sourced under the identical GPLv3 terms upon distribution.
* **Proprietary Linking Prohibitions:** Linking this architecture into closed-source or proprietary hardware utility wrappers without explicit legal authorization is strictly prohibited by law.
* **No-Warranty Disclaimer:** This software suite is delivered "as-is", without warranty of any kind, explicit or implied. The maintainers accept zero liability for low-level target hardware damages, core memory system corruptions, or stack crashes incurred during flashing loops.

See the accompanying full `LICENSE` file for detailed legal architecture text provisions.

