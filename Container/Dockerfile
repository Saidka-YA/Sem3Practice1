FROM debian:bookworm-slim AS build

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ make libssl-dev nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY Makefile ./
COPY Configure/ Configure/
COPY SQL/ SQL/
COPY parsing/ parsing/
COPY struct/ struct/
COPY NetworkModule/ NetworkModule/
RUN make server

FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    libssl3 libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /src/server ./server
CMD ["./server"]
