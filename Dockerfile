FROM debian:trixie-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      build-essential clang-format valgrind procps util-linux \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /lem-ipc
