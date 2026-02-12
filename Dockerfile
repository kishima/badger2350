FROM ubuntu:24.04

# Avoid interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Install basic build tools
RUN apt-get update && apt-get install -y \
    git \
    build-essential \
    ccache \
    cmake \
    python3 \
    python3-pip \
    python3-venv \
    wget \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Install ARM GCC Toolchain (version 13.2)
RUN cd /tmp && \
    wget -q https://developer.arm.com/-/media/Files/downloads/gnu/13.2.rel1/binrel/arm-gnu-toolchain-13.2.rel1-x86_64-arm-none-eabi.tar.xz && \
    tar -xf arm-gnu-toolchain-13.2.rel1-x86_64-arm-none-eabi.tar.xz -C /opt/ && \
    ln -sf /opt/arm-gnu-toolchain-13.2.Rel1-x86_64-arm-none-eabi/bin/* /usr/local/bin/ && \
    rm arm-gnu-toolchain-13.2.rel1-x86_64-arm-none-eabi.tar.xz

# Install Python dependencies
RUN python3 -m pip install --break-system-packages littlefs-python==0.12.0 platformdirs pyserial

# Install Pico SDK
ARG PICO_SDK_VERSION=2.2.0
RUN git clone --branch ${PICO_SDK_VERSION} --depth 1 \
    https://github.com/raspberrypi/pico-sdk.git /opt/pico-sdk && \
    cd /opt/pico-sdk && \
    git submodule update --init --depth 1

# Set Pico SDK environment variable
ENV PICO_SDK_PATH=/opt/pico-sdk

# Create working directory
WORKDIR /workspace

# Set up git safe directory (for mounted volumes)
RUN git config --global --add safe.directory /workspace

# Verify installations
RUN echo "=== Build Environment Info ===" && \
    cmake --version && \
    arm-none-eabi-gcc --version && \
    python3 --version && \
    python3 -m pip list | grep littlefs && \
    echo "Pico SDK: ${PICO_SDK_PATH}" && \
    ls -la /opt/pico-sdk

# Default command
CMD ["/bin/bash"]
