FROM debian:bookworm-slim AS build

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ make libssl-dev nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY Makefile ./
COPY Exchange/Server/ Exchange/Server/
COPY DBMS/struct DBMS/struct/
COPY NetworkModule/Client NetworkModule/Client
COPY NetworkModule/HTTP NetworkModule/HTTP

RUN make ExchangeServer

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    libssl3 libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /src/ExchangeServer ./ExchangeServer
CMD ["./ExchangeServer"]
