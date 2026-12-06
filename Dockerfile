# Reproducible build + test environment: GCC cross toolchain, CMake/Ninja, QEMU, GDB, clang.
#   docker build -t stm32-sim . && docker run --rm stm32-sim
FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        gcc-arm-none-eabi libnewlib-arm-none-eabi cmake ninja-build \
        qemu-system-arm gdb-multiarch python3 cppcheck clang gcc libc6-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /work
COPY . .
CMD ["bash", "-c", "set -e; \
    cmake --preset host-tests && cmake --build --preset host-tests && ctest --preset host-tests; \
    cmake --workflow --preset ci"]
