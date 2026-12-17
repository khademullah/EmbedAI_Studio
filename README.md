# EmbedAI_Studio

**Deterministic Static AST Verification, Silicon Register Inspection, and Bare-Metal ARM Cross-Compilation Workbench**

[![License: GPL-3.0](https://shields.io)](https://gnu.org)
[![Language: C++17 / Python 3](https://shields.io)](https://isocpp.org)
[![Compiler Backend: LLVM / libclang](https://shields.io)](https://llvm.org)
[![Target ISA: ARM Bare-Metal](https://shields.io)](https://arm.com)

`EmbedAI_Studio` is a native C++ firmware engineering environment designed to eliminate non-determinism and toolchain fragmentation in bare-metal microcontroller and SoC bring-up. By unifying `libclang` Abstract Syntax Tree (AST) static analysis, strict freestanding ARM cross-compilation, and hardware debug probe orchestration into a single low-latency desktop pipeline, it enables firmware engineers to verify algorithmic bounds, inspect memory-mapped registers, and validate binary footprints prior to target execution.

## Workbench Preview

<div align="center">
  <img src="docs/workbench_preview.png" alt="EmbedAI_Studio Bare-Metal ARM Workbench Preview" width="100%">
  <p><em>EmbedAI_Studio compiling a freestanding ARM Cortex-R/M MMIO GPIO driver—displaying live SFR peripheral register tracking (GPIOA/USART1), Linux Kernel style enforcement, ELF section headers, and Flash memory allocation sizing (136 bytes <code>.text</code>).</em></p>
</div>

## Key Engineering Capabilities

* **Static Algorithmic Complexity Analysis (`libclang` AST)**
  Executes recursive AST loop-nesting and control-flow traversal (`llm_tutor.py`) to compute worst-case computational complexity bounds (O(1), O(N), O(N²)) statically—preventing unbounded execution loops in real-time interrupt handlers and bare-metal super-loops.
* **Freestanding Cross-Compilation & Binary Introspection**
  Drives the GNU Arm Embedded Toolchain (`arm-none-eabi-g++`, `ld`, `objdump`, `objcopy`, `readelf`, `size`) under strict `-nostdlib -ffreestanding -Wall -Wextra -Werror` isolation. Automatically surfaces instruction-level disassembly (`.dis`), Intel HEX images (`.hex`), and ELF section allocations (`.text`, `.data`, `.bss`).
* **Automated Coding Standard Enforcement**
  Integrates an inline `clang-format` transformation pass supporting **Linux Kernel**, **Google C++**, and **LLVM** style profiles prior to static analysis and compilation.
* **Special Function Register (SFR) Silicon Map**
  Provides a structured peripheral hierarchy (`GPIOA`, `USART1`) mapping memory-mapped I/O (MMIO) base addresses, register offsets, and control bitfields alongside the active translation unit.
* **Non-Blocking In-System Programming (ISP)**
  Orchestrates background `openocd` sessions over USB debug interfaces (**ST-Link**, **J-Link**) to flash, verify, and reset physical target hardware directly from the workbench.


## System Architecture

```text
┌────────────────────────────────────────────────────────────────────────────┐
│                          EmbedAI_Studio Workbench                          │
│  ┌───────────────────────────────────┐  ┌───────────────────────────────┐  │
│  │       Translation Unit Buffer     │  │   SFR Silicon Register Map    │  │
│  │   (Syntax-Highlighted Source)     │  │   (MMIO Offsets & Bitfields)  │  │
│  └─────────────────┬─────────────────┘  └───────────────────────────────┘  │
└────────────────────┼───────────────────────────────────────────────────────┘
                     │
                     ▼
          [ clang-format Normalization ]
          (Linux Kernel | Google | LLVM)
                     │
         ┌───────────┴───────────┐
         ▼                       ▼
┌────────────────────┐   ┌───────────────────────────────────────────────────┐
│   Static Analysis  │   │         Freestanding ARM Build Pipeline           │
│                    │   │                                                   │
│ • libclang AST     │   │ • arm-none-eabi-g++  (-nostdlib -ffreestanding)   │
│ • Big-O Estimator  │   │ • arm-none-eabi-ld       ──► firmware.elf         │
│ • Diagnostic Lints │   │ • arm-none-eabi-objdump  ──► Disassembly (.dis)   │
└────────────────────┘   │ • arm-none-eabi-objcopy  ──► Intel HEX (.hex)     │
                         │ • arm-none-eabi-readelf  ──► Section Table & Size │
                         │ • openocd (SWD/JTAG)     ──► Target Flash & Reset │
                         └───────────────────────────────────────────────────┘
## Prerequisites & Environment Setup

### Supported Platforms
* **Linux:** Ubuntu 22.04 LTS / 24.04 LTS (x86_64)
* **Windows:** Windows 10 / 11 via WSL2 (Ubuntu) with WSLg enabled

### Toolchain Installation

```bash
sudo apt update
sudo apt install -y \
  build-essential gcc g++ make \
  clang libclang-dev clang-format \
  python3 python3-venv python3-clang \
  gcc-arm-none-eabi binutils-arm-none-eabi openocd

> **Library Resolution Note (LLVM 21+):**  
> If your distribution installs a version-suffixed shared library (e.g., `libclang-21.so`), create an unversioned symlink so `clang.cindex` resolves the runtime dynamically:
> ```bash
> sudo ln -sf /usr/lib/x86_64-linux-gnu/libclang-21.so /usr/lib/x86_64-linux-gnu/libclang.so
> ```


## Building from Source

```bash
git clone https://github.com/<org-or-user>/EmbedAI_Studio.git
cd EmbedAI_Studio
make -j\$(nproc)
./EmbedAI_Studio
```


## Verification & Hardware Safety Guarantees

### 1. Host USB Debug Probe Permissions (`udev`)
To grant non-root users access to SWD/JTAG debuggers (`ST-Link`, `J-Link`, `CMSIS-DAP`) under Linux:

```bash
sudo cp /usr/share/openocd/contrib/60-openocd.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules && sudo udevadm trigger
```

### 2. Compiler & Runtime Isolation
* **Zero-Warning Policy:** Both host and cross-compilation targets enforce `-Wall -Wextra -Werror`, rejecting implicit type narrowing, format-specifier mismatches, and uninitialized registers at compile time.
* **Freestanding Hermeticity:** Firmware builds execute with `-nostdlib -ffreestanding`, immediately catching accidental dependencies on hosted OS headers (`<iostream>`, `<cstdlib>`) or dynamic heap allocators.
* **Scoped AST Boundary:** Static analysis restricts `libclang` traversal strictly to the active firmware buffer, preventing host system headers from distorting loop-depth complexity calculations.


## Example: Freestanding Bare-Metal Verification

Paste the following MMIO register driver into the editor and select **Build ARM Firmware** to verify `.dis`, `.hex`, and ELF section generation:

```c
/**
 * @file    blinky_baremetal.c
 * @brief   Bare-metal ARM Cortex-R/M GPIO Toggle Demo (Zero-OS / Freestanding)
 * @details Directly configures memory-mapped peripheral registers (MMIO)
 *          without vendor HALs or standard C runtime libraries (-nostdlib).
 */

#include <stdint.h>

/* ============================================================================
 * 1. MEMORY-MAPPED I/O (MMIO) PERIPHERAL DEFINITIONS
 *    Matches GPIOA Base Address (0x40020000) in the SFR Silicon Register Map
 * ============================================================================ */
#define GPIOA_BASE_ADDR  (0x40020000UL)

/* GPIO Port Mode Register (Offset: 0x00) - Controls pin direction (Input/Output) */
#define GPIOA_MODER      (*(volatile uint32_t *)(GPIOA_BASE_ADDR + 0x00UL))

/* GPIO Port Output Data Register (Offset: 0x14) - Drives logic HIGH/LOW on pins */
#define GPIOA_ODR        (*(volatile uint32_t *)(GPIOA_BASE_ADDR + 0x14UL))

/* Bitfield Macros for Pin PA5 (On-board Status LED) */
#define LED_PIN          (5U)
#define MODER_OUTPUT_BIT (1U << (LED_PIN * 2U)) /* Set bits [11:10] to 01 (Output) */
#define ODR_LED_MASK     (1U << LED_PIN)        /* Bit 5 controls PA5 output state */

/* ============================================================================
 * 2. BARE-METAL ENTRY POINT (RESET HANDLER)
 *    Invoked directly by the hardware vector table on power-on or system reset
 * ============================================================================ */
void Reset_Handler(void)
{
    /* Step 1: Configure Pin PA5 as a General-Purpose Digital Output */
    GPIOA_MODER |= MODER_OUTPUT_BIT;

    /* Step 2: Super-loop (Infinite firmware execution cycle) */
    while (1) {
        /* Toggle Pin PA5 state (HIGH <-> LOW) using bitwise XOR */
        GPIOA_ODR ^= ODR_LED_MASK;

        /* Blocking software delay loop.
         * 'volatile' prevents the compiler (-O2/-O3) from optimizing away
         * an empty loop that has no visible side effects. */
        for (volatile uint32_t delay = 0; delay < 10000U; delay++) {
            /* Busy-wait cycle */
        }
    }
}

```

## License & Compliance

`EmbedAI_Studio` is licensed under the **GNU General Public License v3.0 (GPL-3.0)**. See [`LICENSE`](LICENSE) for full legal terms.

* **Copyleft Disclosure:** Any modified or derivative distribution of `EmbedAI_Studio` must be made available under the identical **GPL-3.0** license with full source code disclosed.
* **Proprietary Linking:** Linking or embedding this software into closed-source commercial toolchains without explicit written authorization is prohibited under GPL-3.0.
* **Disclaimer of Warranty:** Distributed **"AS IS"** without warranty of any kind, express or implied. Maintainers assume no liability for target hardware damage, flash corruption, or system faults incurred during In-System Programming operations.
