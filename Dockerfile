FROM ubuntu:22.04

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config libpqxx-dev && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY tests ./tests
RUN cmake -S . -B build && cmake --build build

# "docker run IMAGE"            -> sis init
# "docker run IMAGE list" etc.  -> runs that sis command
ENTRYPOINT ["./build/sis"]
CMD ["init"]
