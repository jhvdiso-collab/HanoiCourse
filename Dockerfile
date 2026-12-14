FROM debian:trixie-slim AS build

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        cmake g++ make pkg-config qt6-base-dev libsodium-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt *.cpp *.h ./
COPY ui/ ui/
RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release \
        -DHANOI_BUILD_GUI=ON \
    && cmake --build /build --parallel 2

FROM debian:trixie-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        libqt6widgets6 libsodium23 fonts-dejavu-core \
    && rm -rf /var/lib/apt/lists/* \
    && groupadd --gid 10001 hanoi \
    && useradd --uid 10001 --gid hanoi --home-dir /data --no-create-home --shell /usr/sbin/nologin hanoi \
    && install -d -o hanoi -g hanoi -m 0700 /data

COPY --from=build /build/hanoi /build/hanoi_gui /usr/local/bin/

ENV QT_QPA_PLATFORM=xcb QT_X11_NO_MITSHM=1
WORKDIR /data
USER hanoi
CMD ["hanoi_gui"]
