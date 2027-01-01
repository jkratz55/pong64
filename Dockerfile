# The N64brew image contains the cross-compiler. Build the matching SDK once.
FROM ghcr.io/n64brew/realitydevkit@sha256:3f31f92dbb81c77cfbf91c65c35e3c84f3760235b6110935d54d89d79842644c

ARG RDK_REV=d9db60802f2cc22b00f6dbb0231e59898a147011
RUN git init /tmp/rdk && cd /tmp/rdk && \
    git fetch --depth=1 https://github.com/n64brew/realitydevkit.git "$RDK_REV" && \
    git checkout --detach FETCH_HEAD && \
    ./build.sh --no-examples && \
    cd / && rm -rf /tmp/rdk

WORKDIR /project
