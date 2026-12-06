# CMake toolchain file: Arm Compiler 6 (armclang + armlink), the compiler shipped with
# Keil MDK. Lets the same CMake project build with the Keil toolchain outside uVision,
# e.g. in CI with an Arm Compiler license, or from a Keil MDK install on Windows:
#
#   cmake --preset armclang-sim -DARMCLANG_ROOT="C:/Keil_v5/ARM/ARMCLANG"
#
# CMake's built-in ARMClang support derives -mcpu and armlink --cpu from
# CMAKE_SYSTEM_PROCESSOR and uses armlink automatically.
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m4)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

if(DEFINED ENV{ARMCLANG_ROOT} AND NOT ARMCLANG_ROOT)
    set(ARMCLANG_ROOT $ENV{ARMCLANG_ROOT})
endif()
set(ARMCLANG_ROOT "${ARMCLANG_ROOT}" CACHE PATH "Arm Compiler 6 install dir (contains bin/armclang)")

if(ARMCLANG_ROOT)
    set(CMAKE_C_COMPILER ${ARMCLANG_ROOT}/bin/armclang)
else()
    set(CMAKE_C_COMPILER armclang)
endif()
set(CMAKE_C_COMPILER_TARGET arm-arm-none-eabi)

# Same ABI choices as the GCC build so the two binaries are comparable.
set(CMAKE_C_FLAGS_INIT "-mthumb -mfloat-abi=soft")
set(CMAKE_C_FLAGS_DEBUG_INIT      "-O1 -g")     # armclang -Og is not supported in all versions
set(CMAKE_C_FLAGS_RELEASE_INIT    "-O2 -g -DNDEBUG")
set(CMAKE_C_FLAGS_MINSIZEREL_INIT "-Oz -g -DNDEBUG")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
