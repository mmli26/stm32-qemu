cmake_minimum_required(VERSION 3.20)

# Two ways to configure this project (see CMakePresets.json):
#   cross build : -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake  (GCC)
#                 -DCMAKE_TOOLCHAIN_FILE=cmake/armclang.cmake       (Keil MDK's Arm Compiler 6)
#                 -> firmware.elf/.bin/.map + QEMU tests in CTest
#   host build  : no toolchain file -> unit tests of the portable modules (CTest)
project(stm32_sim_firmware VERSION 1.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)          # gnu11: inline asm keyword, $ in linker symbols
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug, Release, MinSizeRel" FORCE)
endif()

# Hardware-independent modules: compiled into the firmware AND unit-tested on the host.
set(PORTABLE_SOURCES src/ringbuf.c src/fmt.c src/cli.c)

enable_testing()

if(CMAKE_CROSSCOMPILING)
    # ------------------------------------------------------------------ firmware
    option(SIM_QEMU    "Build for the QEMU netduinoplus2 machine (skip RCC/PLL bring-up)" ON)
    option(SEMIHOSTING "Use semihosting to exit QEMU with a status code" ${SIM_QEMU})
    set(FLASH_BUDGET 8192 CACHE STRING "Flash budget in bytes (size check fails above)")
    set(RAM_BUDGET   1024 CACHE STRING "Static RAM budget in bytes (.data + .bss)")

    add_executable(firmware
        src/startup.c src/system.c src/main.c src/uart.c src/systick.c
        src/timer.c src/fault.c src/semihost.c ${PORTABLE_SOURCES})
    set_target_properties(firmware PROPERTIES SUFFIX ".elf")
    target_include_directories(firmware PRIVATE src)
    target_compile_definitions(firmware PRIVATE
        CONFIG_SIM_QEMU=$<BOOL:${SIM_QEMU}>
        CONFIG_SEMIHOSTING=$<BOOL:${SEMIHOSTING}>
        FW_VERSION="${PROJECT_VERSION}")

    set(ELF ${CMAKE_BINARY_DIR}/firmware.elf)
    set(BIN ${CMAKE_BINARY_DIR}/firmware.bin)
    set(MAP ${CMAKE_BINARY_DIR}/firmware.map)

    if(CMAKE_C_COMPILER_ID STREQUAL "ARMClang")
        # Keil MDK / Arm Compiler 6: armlink + scatter file; fromelf makes the raw binary.
        target_compile_options(firmware PRIVATE -ffunction-sections -fdata-sections -Wall -Wextra)
        target_link_options(firmware PRIVATE
            --scatter=${CMAKE_SOURCE_DIR}/keil/stm32f405.sct
            --entry=Reset_Handler
            --map --list=${MAP} --info=sizes,totals,unused)
        find_program(FROMELF fromelf HINTS ${ARMCLANG_ROOT}/bin REQUIRED)
        add_custom_command(TARGET firmware POST_BUILD
            COMMAND ${FROMELF} --bin --output=${BIN} ${ELF}
            COMMAND ${FROMELF} --text -z ${ELF}
            BYPRODUCTS ${BIN} ${MAP})
    else()
        # GCC + GNU ld
        target_compile_options(firmware PRIVATE -Wall -Wextra -Wshadow -Wundef -Werror=implicit-function-declaration)
        target_link_options(firmware PRIVATE
            -T${CMAKE_SOURCE_DIR}/src/linker.ld
            -Wl,-Map=${MAP},--cref
            -Wl,--print-memory-usage
            --specs=nano.specs --specs=nosys.specs)
        set_property(TARGET firmware APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/src/linker.ld)
        # At -O2/-Os GCC rewrites the .data copy / .bss zero loops in Reset_Handler into
        # calls to newlib memcpy/memset (+470 B, and library code running before the C
        # runtime is initialised). Keep them as plain loops.
        set_source_files_properties(src/startup.c PROPERTIES
            COMPILE_OPTIONS -fno-tree-loop-distribute-patterns)
        add_custom_command(TARGET firmware POST_BUILD
            COMMAND ${CMAKE_OBJCOPY} -O binary ${ELF} ${BIN}
            COMMAND ${CMAKE_SIZE} ${ELF}
            BYPRODUCTS ${BIN} ${MAP})
    endif()

    # Convenience targets: cmake --build build --target run|debug|size
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_custom_target(run
        COMMAND ${CMAKE_SOURCE_DIR}/scripts/run_qemu.sh ${ELF}
        DEPENDS firmware USES_TERMINAL)
    add_custom_target(debug
        COMMAND ${CMAKE_SOURCE_DIR}/scripts/gdb_test.sh ${ELF}
        DEPENDS firmware USES_TERMINAL)
    add_custom_target(size
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/check_size.py ${ELF}
                --flash ${FLASH_BUDGET} --ram ${RAM_BUDGET}
        DEPENDS firmware)

    # CTest: size budget always; QEMU tests only for simulator builds.
    add_test(NAME size_budget
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/check_size.py ${ELF}
                --flash ${FLASH_BUDGET} --ram ${RAM_BUDGET})
    find_program(QEMU_ARM qemu-system-arm)
    if(SIM_QEMU AND SEMIHOSTING AND QEMU_ARM)
        foreach(suite boot shell timing fault)
            add_test(NAME qemu_${suite}
                COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/test.py ${ELF} --suite ${suite}
                WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
            set_tests_properties(qemu_${suite} PROPERTIES TIMEOUT 60 LABELS qemu)
        endforeach()
        find_program(GDB NAMES gdb-multiarch arm-none-eabi-gdb)
        if(GDB)
            add_test(NAME qemu_gdb COMMAND ${CMAKE_SOURCE_DIR}/scripts/gdb_test.sh ${ELF}
                WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
            set_tests_properties(qemu_gdb PROPERTIES TIMEOUT 60 LABELS qemu
                PASS_REGULAR_EXPRESSION "GDB TEST PASS")
        endif()
    endif()
else()
    # ------------------------------------------------------------------ host unit tests
    option(ENABLE_SANITIZERS "Build host tests with ASan/UBSan" ON)
    foreach(t ringbuf fmt cli)
        add_executable(test_${t} tests/host/test_${t}.c ${PORTABLE_SOURCES})
        target_include_directories(test_${t} PRIVATE src tests/host)
        target_compile_options(test_${t} PRIVATE -Wall -Wextra -Werror)
        if(ENABLE_SANITIZERS AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(test_${t} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(test_${t} PRIVATE -fsanitize=address,undefined)
        endif()
        add_test(NAME unit_${t} COMMAND test_${t})
        set_tests_properties(unit_${t} PROPERTIES LABELS unit)
    endforeach()

    # Keil MDK project consistency (uvprojx sources, scatter file, armclang code path).
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_test(NAME keil_project_check
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/scripts/keil_check.py)
    set_tests_properties(keil_project_check PROPERTIES LABELS keil PASS_REGULAR_EXPRESSION "KEIL CHECK PASS")
endif()
