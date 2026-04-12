FROM ubuntu:24.04 AS base

ARG DEBIAN_FRONTEND=noninteractive

WORKDIR /workspace 

RUN apt-get update && apt-get install -y \
    git git-lfs \
    nodejs npm \
    curl \
    build-essential

RUN npm install -g pnpm

CMD ["tail", "-f", "/dev/null"]
