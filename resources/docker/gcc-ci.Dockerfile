FROM gcc:9.4.0

LABEL version="1.0"
LABEL description="A gcc 9.4.0 image for gitlab ci"

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y git git-lfs openssh-client clang-format-11
RUN ln -sf /usr/bin/clang-format-11 /usr/bin/clang-format

RUN wget https://cmake.org/files/v3.26/cmake-3.26.6-linux-x86_64.sh && \
    chmod +x cmake-3.26.6-linux-x86_64.sh && \
    ./cmake-3.26.6-linux-x86_64.sh --skip-license --prefix=/usr/local && \
    rm -rf cmake-3.26.6-linux-x86_64.sh

RUN git lfs install
RUN mkdir -p ~/.ssh
