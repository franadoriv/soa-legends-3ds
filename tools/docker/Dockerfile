# The tools that turn the user's disc image into the installable title for the New 3DS: make-cia.sh and
# make-cia.cmd build this image and run tools/3ds/make_cia.sh in it, on the repository and the disc image they
# mount. The image holds no part of the game.
#
# The same tools as the build in WSL that README.md describes: Ubuntu 24.04 with clang, lld and llvm 18, Python 3,
# the 32-bit C library's headers (the game's code goes through i386 IR on its way to ARM), and devkitARM with libctru and citro3d from devkitPro's image at the version tools/3ds/README.md names. makerom,
# bannertool and pycgfx are fetched by tools/3ds/cia.py at its first run, each checked against its digest.
FROM devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5 AS devkitpro

FROM ubuntu:24.04
RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      clang-18 lld-18 llvm-18 libclang-rt-18-dev binutils libc6-dev-i386 python3 python3-venv python3-pip \
      ca-certificates curl rsync \
 && rm -rf /var/lib/apt/lists/*
COPY --from=devkitpro /opt/devkitpro /opt/devkitpro
ENV DEVKITPRO_DIR=/opt/devkitpro

# decomp-toolkit: reads the disc image (ISO, RVZ, GCM, CISO, WIA...) and splits its executable.
RUN curl -fsSL -o /usr/local/bin/dtk \
      https://github.com/encounter/decomp-toolkit/releases/download/v1.8.4/dtk-linux-x86_64 \
 && echo "7c86b1994401bde0cad1d308e6c04cccb65e85453ccc5062ac12baab3b03d320  /usr/local/bin/dtk" | sha256sum -c - \
 && chmod +x /usr/local/bin/dtk

CMD ["bash", "/repo/tools/3ds/make_cia.sh", "/disc/image"]
