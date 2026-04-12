FROM ubuntu:24.04

ARG ARM_TOOLCHAIN_VERSION=13.3.rel1

ENV DEBIAN_FRONTEND=noninteractive

# Install system dependencies
RUN apt-get update && apt-get install -y \
    build-essential \
    ccache \
    cmake \
    curl \
    git \
    imagemagick \
    python3 \
    python3-pip \
    ruby \
    ruby-dev \
    wget \
    xz-utils \
    && rm -rf /var/lib/apt/lists/*

# Install Ruby gems
RUN gem install bundler rake mini_magick

# Install ARM GNU Toolchain
RUN mkdir -p /opt/arm-toolchain && \
    wget -q "https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_TOOLCHAIN_VERSION}/binrel/arm-gnu-toolchain-${ARM_TOOLCHAIN_VERSION}-x86_64-arm-none-eabi.tar.xz" \
    -O /tmp/arm-toolchain.tar.xz && \
    tar -xf /tmp/arm-toolchain.tar.xz -C /opt/arm-toolchain --strip-components=1 && \
    rm /tmp/arm-toolchain.tar.xz

ENV PATH="/opt/arm-toolchain/bin:${PATH}"

# Allow git to work for any user in any directory
RUN git config --global --add safe.directory '*' && \
    cp /root/.gitconfig /etc/gitconfig

ENV CI_BUILD_ROOT=/build
ENV CI_PROJECT_ROOT=/project
RUN mkdir -p $CI_BUILD_ROOT $CI_PROJECT_ROOT

WORKDIR /project

ENTRYPOINT ["/project/docker-build.sh"]
