FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive

# gtk/qt stay: collector uses highgui (webcam preview window)
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    ninja-build \
    gdb \
    pkg-config \
    curl \
    ca-certificates \
    libgtk-3-dev \
    qtbase5-dev \
    libdlib-dev \
    libopenblas-dev \
    liblapack-dev \
    && rm -rf /var/lib/apt/lists/*

ARG OPENCV_VERSION=5.0.0
RUN mkdir -p /tmp/opencv \
    && curl -fsSL "https://github.com/opencv/opencv/archive/refs/tags/${OPENCV_VERSION}.tar.gz" \
       | tar xz --strip-components=1 -C /tmp/opencv \
    && cmake -S /tmp/opencv -B /tmp/opencv/build \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/opt/opencv \
        -DBUILD_LIST=core,imgproc,imgcodecs,videoio,highgui,dnn \
        -DBUILD_SHARED_LIBS=OFF \
        -DBUILD_TESTS=OFF \
        -DBUILD_PERF_TESTS=OFF \
        -DBUILD_EXAMPLES=OFF \
        -DBUILD_opencv_apps=OFF \
    && cmake --build /tmp/opencv/build --target install --parallel "$(nproc)" \
    && rm -rf /tmp/opencv

WORKDIR /app

# Copy after the OpenCV layer so source edits don't rebuild OpenCV
COPY . .

RUN mkdir -p /app/data
VOLUME ["/app/data"]

RUN cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build

# Binaries live in /app/build, but the code uses relative paths (model/, data/),
# so the working directory stays /app
CMD ["./build/collector"]

# docker run --rm -it --device /dev/video0:/dev/video0 --group-add video \
#   -e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix \
#   -v "$(pwd)/data:/app/data" --user $(id -u):$(id -g) hand-sign

# docker run -it --rm   --network host   --device /dev/video0:/dev/video0   --group-add video   -e DISPLAY=$DISPLAY   -e XAUTHORITY=/tmp/.docker.xauth   -v /tmp/.X11-unix:/tmp/.X11-unix   -v $XAUTHORITY:/tmp/.docker.xauth:ro   handpose ./build/main
# docker run --rm -it   --device /dev/video0:/dev/video0 --group-add video  -e DISPLAY=$DISPLAY   -v /tmp/.X11-unix:/tmp/.X11-unix   -v "$(pwd)/data:/app/data"   --user $(id -u):$(id -g)   hand-sign ./build/collector