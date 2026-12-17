# Swampface face toolchain: the UNA SDK's una-setup Dockerfile plus what the
# TouchGFX Linux simulator needs (SDL2_image, libjpeg, ruby + nokogiri for the
# TouchGFX text converter). The same image runs the host unit tests.
#
# Build it with tools/face image, or by hand (the context is the SDK's
# app_packer folder, for its requirements.txt):
#   docker build -t swampface-face-build -f tools/docker/face.Dockerfile \
#     <una-sdk>/Utilities/Scripts/app_packer
FROM ubuntu:26.04

ARG ARM_GNU_VERSION=14.3.rel1

RUN apt-get update \
 && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
      ca-certificates curl xz-utils git cmake ninja-build make zip \
      python3 python3-pip python3-venv build-essential libsdl2-dev \
      libsdl2-image-dev libjpeg-dev ruby ruby-nokogiri \
 && rm -rf /var/lib/apt/lists/*

RUN case "$(uname -m)" in \
      x86_64)  host=x86_64 ;; \
      aarch64) host=aarch64 ;; \
      *) echo "unsupported host $(uname -m)"; exit 1 ;; \
    esac \
 && curl -fsSL -o /tmp/arm.tar.xz \
      "https://developer.arm.com/-/media/Files/downloads/gnu/${ARM_GNU_VERSION}/binrel/arm-gnu-toolchain-${ARM_GNU_VERSION}-${host}-arm-none-eabi.tar.xz" \
 && mkdir -p /opt/arm-gnu \
 && tar xf /tmp/arm.tar.xz -C /opt/arm-gnu --strip-components=1 \
 && rm /tmp/arm.tar.xz

COPY requirements.txt /tmp/requirements.txt
RUN python3 -m venv /opt/venv \
 && /opt/venv/bin/pip install --no-cache-dir -r /tmp/requirements.txt

ENV PATH=/opt/arm-gnu/bin:/opt/venv/bin:$PATH \
    UNA_SDK=/sdk \
    SDL_AUDIODRIVER=dummy

RUN git config --system --add safe.directory '*'

WORKDIR /app
CMD ["bash"]
