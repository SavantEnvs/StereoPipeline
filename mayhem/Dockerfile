# syntax=docker/dockerfile:1.7
#
# Commit image for NASA Ames Stereo Pipeline (ASP). ASP builds against VisionWorkbench (a separate
# upstream repo) and a prebuilt conda-pack dependency env (GDAL, xerces-c, boost, PROJ, PDAL, PCL,
# ISIS, usgscsm, Ceres, OpenCV, ...) that upstream publishes as its official build dependency set.
# Both are fetched ONCE here from pinned sources (sha256) into /opt/toolchains/deps; build.sh then
# builds ASP's own libraries (sanitized) and the harnesses offline.
FROM ghcr.io/savantenvs/base:20261023

USER root
# ASP's official prebuilt dependency env (BinaryBuilder release asp_deps_linux_v2). It is a
# relocatable conda-pack of shared libraries (hundreds of packages incl. ISIS); rebuilding it from
# source as static archives is not feasible, so it stays a prebuilt .so prefix (no src/).
ARG ASP_DEPS_URL=https://github.com/NeoGeographyToolkit/BinaryBuilder/releases/download/asp_deps_linux_v2
ARG ASP_DEPS_P1_SHA256=9cbb551c765828db8dac729624a0f0da48aab0b3db64650a28b5132f8eec7a92
ARG ASP_DEPS_P2_SHA256=ca78c0637235bdf16280638a517cbd6d740034377551e984d08962659ce40505
RUN d=/opt/toolchains/deps/asp_deps-linux_v2 && mkdir -p "$d" /tmp/aspdl && cd /tmp/aspdl \
 && curl -fsSL --retry 3 -o p1.tgz "$ASP_DEPS_URL/asp_deps_p1.tar.gz" \
 && curl -fsSL --retry 3 -o p2.tgz "$ASP_DEPS_URL/asp_deps_p2.tar.gz" \
 && echo "${ASP_DEPS_P1_SHA256}  p1.tgz" | sha256sum -c - \
 && echo "${ASP_DEPS_P2_SHA256}  p2.tgz" | sha256sum -c - \
 && cat p1.tgz p2.tgz | tar xzf - -C "$d" && cd / && rm -rf /tmp/aspdl \
 && "$d/bin/conda-unpack" && chmod -R a+rX "$d"

# VisionWorkbench, pinned to the commit ASP master is developed against. Uninstrumented dependency,
# built out of tree with the env's own gcc (the toolchain the deps were built with).
ARG VW_COMMIT=8c8b2f65f5be447746909a5d5542ef3ba794c3cf
ARG VW_SHA256=19a4f7b246db9a20790df56ffb03fcbf3806b462e156b3c7b887e9e310968a2b
RUN E=/opt/toolchains/deps/asp_deps-linux_v2 && d=/opt/toolchains/deps/visionworkbench-8c8b2f6 \
 && mkdir -p "$d/src" /tmp/vwb \
 && curl -fsSL --retry 3 -o /tmp/vw.tgz "https://github.com/visionworkbench/visionworkbench/archive/${VW_COMMIT}.tar.gz" \
 && echo "${VW_SHA256}  /tmp/vw.tgz" | sha256sum -c - \
 && tar -xzf /tmp/vw.tgz --strip-components=1 -C "$d/src" && cd /tmp/vwb \
 && PATH="$E/bin:$PATH" cmake "$d/src" -DASP_DEPS_DIR="$E" -DCMAKE_INSTALL_PREFIX="$d" \
      -DCMAKE_C_COMPILER="$E/bin/x86_64-conda-linux-gnu-gcc" \
      -DCMAKE_CXX_COMPILER="$E/bin/x86_64-conda-linux-gnu-g++" \
      -DCMAKE_CXX_FLAGS="-g -gdwarf-3" -DCMAKE_C_FLAGS="-g -gdwarf-3" \
 && PATH="$E/bin:$PATH" make -j"$(nproc)" install \
 && cd / && rm -rf /tmp/vwb /tmp/vw.tgz && chmod -R a+rX "$d"

# PROJ/GDAL data for datum / georeference handling.
ENV PROJ_DATA=/opt/toolchains/deps/asp_deps-linux_v2/share/proj \
    GDAL_DATA=/opt/toolchains/deps/asp_deps-linux_v2/share/gdal

# Build args are declared after the (large, slow) dependency layers so they don't invalidate them.
ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
