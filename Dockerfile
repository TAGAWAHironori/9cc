# 教材と同じx86-64のLinux環境（arm64のMacではエミュレーションで動く）
FROM --platform=linux/amd64 ubuntu:22.04
RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev make gdb binutils && rm -rf /var/lib/apt/lists/*
WORKDIR /9cc
