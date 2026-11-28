FROM debian:bookworm AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential pkg-config libsdl2-dev libsdl2-ttf-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY Makefile ./
COPY src/ src/
COPY assets/device-diagnostics.png device-diagnostics.puppy LICENSE NOTICE.md ./
RUN make CFLAGS=-O2 \
    && install -Dm755 build/device-diagnostics /payload/ports/device-diagnostics/device-diagnostics \
    && install -Dm644 device-diagnostics.png /payload/ports/device-diagnostics/icon.png \
    && install -Dm644 device-diagnostics.puppy /payload/.local/share/applications/device-diagnostics.puppy \
    && install -m644 LICENSE NOTICE.md /payload/ports/device-diagnostics/

FROM scratch AS out
COPY --from=build /payload/ /
