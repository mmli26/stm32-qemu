# CMake toolchain file: GNU Arm Embedded (arm-none-eabi-gcc) for the STM32F405 (Cortex-M4F).
# Usage: cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
# Optional: -DARM_GCC_ROOT=/opt/arm-gnu-toolchain-13.2 if the tools are not on PATH.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)
# No OS to link a test program against, so CMake's compiler check builds a library instead.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(_prefix arm-none-eabi-)
if(ARM_GCC_ROOT)
    set(_prefix ${ARM_GCC_ROOT}/bin/arm-none-eabi-)
endif()
set(CMAKE_C_COMPILER   ${_prefix}gcc)
set(CMAKE_ASM_COMPILER ${_prefix}gcc)
set(CMAKE_OBJCOPY      ${_prefix}objcopy CACHE FILEPATH "")
set(CMAKE_SIZE         ${_prefix}size    CACHE FILEPATH "")

# STM32F405 = Cortex-M4F. Soft-float ABI: no FPU context to manage in ISRs or QEMU bring-up.
# (Hard float would be -mfloat-abi=hard -mfpu=fpv4-sp-d16 plus enabling CP10/CP11 in CPACR.)
set(MCU_FLAGS "-mcpu=cortex-m4 -mthumb -mfloat-abi=soft")
set(CMAKE_C_FLAGS_INIT          "${MCU_FLAGS} -ffunction-sections -fdata-sections -fno-common")
set(CMAKE_ASM_FLAGS_INIT        "${MCU_FLAGS}")
set(CMAKE_EXE_LINKER_FLAGS_INIT "${MCU_FLAGS} -nostartfiles -Wl,--gc-sections")

set(CMAKE_C_FLAGS_DEBUG_INIT      "-Og -g3")
set(CMAKE_C_FLAGS_RELEASE_INIT    "-O2 -g -DNDEBUG")
set(CMAKE_C_FLAGS_MINSIZEREL_INIT "-Os -g -DNDEBUG")

# Never pick up host libraries/headers when cross-compiling.
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
