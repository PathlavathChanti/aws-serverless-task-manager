FROM amazonlinux:2023

RUN dnf install -y \
    gcc \
    gcc-c++ \
    cmake \
    make \
    ninja-build \
    git \
    curl-minimal \
    unzip \
    zip \
    openssl-devel \
    libcurl-devel \
    zlib-devel \
    libuuid-devel \
    pkgconf-pkg-config \
    tar \
    gzip \
    && dnf clean all

WORKDIR /workspace

CMD ["/bin/bash"]
