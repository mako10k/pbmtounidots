ARG VARIANT
FROM mcr.microsoft.com/devcontainers/base:${VARIANT}
ARG DEBAIAN_FRONTEND=noninteractive
RUN apt-get update && export DEBIAN_FRONTEND=noninteractive \
    && apt-get -y install --no-install-recommends automake autoconf libtool clang make pkg-config libnetpbm-dev clangd-19 netpbm \
    && apt-get clean && rm -rf /var/lib/apt/lists/*