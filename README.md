# STM32F103C8T6 Blue Pill Bare-Metal Repository

This repository is a learning-focused bare-metal codebase for the STM32F103C8T6
Blue Pill board. The goal is to understand the MCU at register level while
building modular, MISRA C-oriented embedded drivers that can be maintained,
audited, and extended without mixing hardware register details with public
driver policy.

The codebase is being refactored incrementally. This README is a living
document and will be updated as modules are implemented and the architecture is
refined.

## Intent

- Build modular STM32 drivers under `BareMetal/`, keeping source code organized
  behind a stable directory boundary.
- Make `BareMetal/Core` the MCU-specific portability layer (register maps, base
  addresses, startup/linker support, device constants, and shared low-level
  utilities) so that switching to another STM32 series (for example, STM32F4)
  can be done by adapting Core/MCU-specific layers without changing application
  logic or application-facing source structure.
- Keep `BareMetal/Driver` reusable and peripheral-focused, built above Core.
- Keep `Projects` as application examples that consume public driver APIs and
  selected CMake components, not driver internals.
- Move the codebase toward MISRA C-compliant Embedded C practices in a
  controlled, module-by-module way.

## Coding Rules

`AGENTS.md` is the repository-wide coding-preference and planning authority.
Before any code or documentation change, read and follow
[`AGENTS.md`](./AGENTS.md).

Current baseline decisions for this refactor:

- Use enums for configuration/selector vocabulary where the driver API expresses
  a typed choice.
- Continue using macros for register bit-fields, masks, and register-field
  definitions, as the current MISRA C-compliant approach for this codebase.
- Keep raw MCU/register details in Core; do not leak register-level details
  into application code.
- Always use [`graphify-out/`](./graphify-out/) (for example `graph.json` and
  `manifest.json`) to understand function/module dependencies before planning or
  refactoring changes across the codebase.
- Follow the Driver -> Codec -> LL planning and audit method in
  `AGENTS.md` (Part 2) when planning, extending, or auditing a peripheral
  driver stack.
- Follow the Doxygen/source-formatting/naming rules in `AGENTS.md` (Part 1)
  when modifying code or performing a documentation pass.

- **Allman brace style** applies to macro definitions too — including
 `do { ... } while (0)` patterns. Example: `UTILS_REG_WRITE_IF_CHANGED` uses
  opening `{` on its own line after `do`, closing `}` before `while (0)`, with
  indented body. This mirrors the function definition brace rule in
  `AGENTS.md` Section 3.1 and ensures consistent readability across the codebase.

## Register Access Model

This refactor establishes a two-path register access model (recorded in
`AGENTS.md` Section 4.2) that must be respected in all future driver development:

- **Macro path** `UTILS_REG_*` — zero-overhead direct MMIO, no status return.
  Macros: `UTILS_REG_READ`, `UTILS_REG_WRITE`, `UTILS_REG_SET`, `UTILS_REG_CLEAR`,
  `UTILS_REG_TOGGLE`, `UTILS_REG_MODIFY`, `UTILS_REG_REG`, `UTILS_REG_FIELD_*`,
  `UTILS_REG_WRITE_IF_CHANGED`. These perform volatile register access without
  error reporting; callers guarantee valid peripheral pointers.

- **Inline-image path** `UTILS_Reg*` — pure `reg`-stage transformation, no MMIO,
  used by the Codec layer for multi-field composition before a single dirty write.
  Functions: `UTILS_RegStageField`, `UTILS_RegExtractFieldValue`, `UTILS_RegStageFieldValue`
  (these were eliminated in this refactor; their place is taken by the macro path).

- **MMIO never returns status** — all `driver_status_t`-returning MMIO wrappers
  (`RegOps_Read`, `RegOps_Write`, `RegOps_WriteIfChanged`, `RegOps_Set`,
  `RegOps_Clear`, `RegOps_Toggle`, `RegOps_WriteMasked`) have been eliminated
  from the codebase. Call sites have been updated to use `UTILS_REG_*` macros
  (direct assignment) or `UTILS_REG_WRITE_IF_CHANGED` (compare-and-write).

- **Naming convention** (per `AGENTS.md` Section 2.0): all typedefs, functions,
  and macros must carry an ownership prefix from their defining header/module.
  `stm32f1xx_utils.h` symbols use `UTILS_` / `UTILS_REG_*` prefix. ABI-fixed
  names (reset handlers, `main`, syscall hooks) are explicitly exempt.

## Scope

- `BareMetal/Core` owns MCU register maps, base addresses, shared scalar types,
  generic register utilities, startup/linker support, and device constants.
- `BareMetal/Driver` owns reusable peripheral drivers built above the Core
  register model.
- `Projects` owns application examples. Each project selects the driver modules
  it needs through CMake.
- `Reference_Docs` stores datasheets, reference manuals, and board documents.

## Architecture

The intended repository-wide driver architecture is documented in
[`ARCHITECTURE.md`](./ARCHITECTURE.md).

That document defines the reusable layer boundaries for all peripheral drivers:
Core, shared driver types, low-level hardware access, helper translation/staging,
public driver orchestration, and project/application code. Driver development
should follow those rules unless a peripheral has a clearly documented reason to
deviate.

The target-oriented build system, project-facing CMake contract, Driver
dependency graph, generated tooling, and current migration state are documented
in [`CMAKE_ARCHITECTURE.md`](./CMAKE_ARCHITECTURE.md).

## Repository Layout

```text
.
├── BareMetal
│   ├── CMake
│   ├── Core
│   │   ├── Inc
│   │   └── Src
│   └── Driver
│       ├── ADC
│       ├── BSP
│       ├── DMA
│       ├── GPIO
│       ├── I2C
│       ├── NVIC
│       ├── RCC
│       ├── Ring_Buffer
│       ├── SSD1306
│       ├── SysTick
│       ├── Timer
│       └── USART
├── Projects
│   ├── DMA
│   ├── GPIO
│   ├── PWM
│   ├── Template
│   ├── Timer
│   └── USART
├── Reference_Docs
├── graphify-out
├── AGENTS.md
├── ARCHITECTURE.md
├── CMAKE_ARCHITECTURE.md
├── Doxyfile
└── README.md
```

## Project Layout

New applications copied from `Projects/Template` follow this modular shape:

```text
<Project_Name>
├── CMakeLists.txt
├── Inc
│   ├── app_config.h
│   ├── app_delay.h
│   ├── app_init.h
│   ├── app_startup.h
│   ├── app_time.h
│   └── main.h
└── Src
    ├── app_delay.c
    ├── app_init.c
    ├── app_startup.c
    ├── app_time.c
    ├── main.c
    └── syscalls.c
```

Some existing examples still retain the legacy project-local `startup.c` and
`systick.c` layout while they are migrated. Their source layout does not change
the shared target-oriented CMake contract described below.

Project `CMakeLists.txt` files call:

- `stm32f103_setup_toolchain()` before `project(...)` to select the canonical
  Arm GNU toolchain file.
- `stm32f103_configure_project(...)` after `project(...)` to create the
  firmware and utility targets.
- `DRIVER_MODULES` to select application capabilities. Direct Driver
  dependencies are resolved by the shared component graph.

The shared pipeline represents build policy, Core, and every selected Driver
as separate CMake targets. Each component owns its sources, include directory,
and direct dependencies; the application target owns only application sources,
feature definitions, and the final linker transaction.

## Build Workflow

Example using the template project:

```bash
cd Projects/Template
cmake -S . -B Build
cmake --build Build
```

Useful CMake targets:

```bash
cmake --build Build --target flash
cmake --build Build --target flash_uart
cmake --build Build --target erase_flash
cmake --build Build --target debug
cmake --build Build --target clean_all
cmake --build Build --target info
```

The shared CMake pipeline generates `.elf`, `.bin`, `.hex`, a memory report, and
optional VS Code debug metadata. The default Arm GNU toolchain path is configured
by `BareMetal/CMake/Toolchains/arm-none-eabi-gcc.cmake`.

Generate VS Code metadata only when it is required:

```bash
cmake --build Build --target vscode_files
```

The generated editor configuration reads `Build/compile_commands.json`, so
IntelliSense observes the exact compiler definitions, include paths, and flags
used by the active application configuration.

Projects stored inside this repository locate the shared `BareMetal` build
infrastructure automatically. A project copied outside the repository can select
that infrastructure explicitly:

```bash
cmake -S . -B Build \
    -DSTM32F103_REPO_ROOT=/absolute/path/to/STM32F103C8T6
```

`STM32F103_REPO_ROOT` must identify the directory that contains `BareMetal`.

## Device Notes

| Specification | Details | Notes |
|---------------|---------|-------|
| MCU | STM32F103C8T6 | Medium-density STM32F1 |
| Core | Arm Cortex-M3 | Single core |
| HSI | 8 MHz | Internal oscillator |
| HSE | 8 MHz | Common Blue Pill external crystal |
| Max SYSCLK | 72 MHz | Device limit |
| Flash | 64 KB | Base `0x08000000` |
| SRAM | 20 KB | Base `0x20000000` |

## References

- [STM32F103C Reference Manual](./Reference_Docs/STM32F103C_Reference_Manual.pdf)
- [STM32F103C8T6 Datasheet](./Reference_Docs/STM32F103C8T6_Datasheet.pdf)
- [Blue Pill Pinout](./Reference_Docs/Blue_Pill_Pinout.gif)

Learning references used during development:

- [stm32f1-baremetal](https://github.com/csrohit/stm32f1-baremetal/tree/main)
- [stm32f103-1](https://github.com/freesources/stm32f103-1)
