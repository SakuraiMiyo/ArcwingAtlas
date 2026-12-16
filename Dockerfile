FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
    cmake ninja-build g++ pkg-config python3 libcpp-httplib-dev libsqlite3-dev \
    libcurl4-openssl-dev nlohmann-json3-dev && rm -rf /var/lib/apt/lists/*
WORKDIR /project
COPY CMakeLists.txt ./
COPY src src
COPY include include
COPY tests tests
COPY data data
COPY db db
COPY tools/build_db.py tools/
RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DFLIGHT_BUILD_SERVER=ON \
    && cmake --build build --parallel 2 \
    && ctest --test-dir build --output-on-failure --no-tests=error \
    && python3 tools/build_db.py /tmp/flight.sqlite

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends \
    libcpp-httplib0.11 libcurl4 libsqlite3-0 ca-certificates curl && rm -rf /var/lib/apt/lists/*
WORKDIR /srv
COPY --from=build /project/build/src/service/flight_server ./flight_server
COPY web/dist/ ./www/
COPY data/world/SOURCES.md ./www/data/SOURCES.md
COPY --from=build /tmp/flight.sqlite ./www/data/flight.sqlite
USER 10001:10001
EXPOSE 8820
HEALTHCHECK --interval=30s --start-period=25s --timeout=6s --retries=3 CMD curl -fsS http://127.0.0.1:8820/api/health || exit 1
ENTRYPOINT ["./flight_server","www/data/flight.sqlite","www","8820","--container"]
