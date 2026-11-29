FROM debian:bookworm AS build
RUN apt-get update && apt-get install -y --no-install-recommends \
      build-essential pkg-config libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev \
      libzip-dev libexpat1-dev libjansson-dev libssl-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY Makefile manga-reader.puppy LICENSE NOTICE.md ./
COPY src/ src/
COPY assets/manga-reader.png assets/
COPY scripts/package-manga.sh scripts/
RUN make CFLAGS=-O2 LDFLAGS='-Wl,--disable-new-dtags,-rpath,\$$ORIGIN/lib' \
    && sh scripts/package-manga.sh build/manga-reader /payload

FROM scratch AS out
COPY --from=build /payload/ /
