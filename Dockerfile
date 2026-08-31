FROM ubuntu:24.04 AS build

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    libasio-dev \
    libmariadb-dev \
    libssl-dev \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

RUN git config --global http.version HTTP/1.1

COPY . .

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"


FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV PORT=18080

RUN apt-get update && apt-get install -y \
    libmariadb3 \
    ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY --from=build /app /app

RUN chmod +x /app/start.sh

EXPOSE 18080

CMD ["/app/start.sh"]