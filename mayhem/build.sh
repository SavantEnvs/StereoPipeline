#!/usr/bin/env bash
# mayhem/build.sh — build ASP's libraries (sanitized) and the fuzz harnesses.
# Runs in the commit image as `mayhem` in /mayhem, offline: VisionWorkbench and ASP's prebuilt
# dependency env are already under /opt/toolchains/deps (see mayhem/Dockerfile).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

E=/opt/toolchains/deps/asp_deps-linux_v2
VW=/opt/toolchains/deps/visionworkbench-8c8b2f6
B="$SRC/mayhem/build"       # gitignored (mayhem/.gitignore)
OUT="$SRC/mayhem/out"       # gitignored; harness + standalone binaries
mkdir -p "$B" "$OUT"
# The env's tools (cmake, pkg-config, protoc, ...) are found AFTER the system ones, so the
# compiler still resolves by name to the base image's clang.
export PATH="$PATH:$E/bin"

# 1) ASP's own libraries, instrumented. ISIS support is off: it only serves ISIS cube cameras (not
#    fuzzed), and ISIS's static initializers trip UBSan inside Qt headers before main.
# vptr is relaxed: ASP classes derive from VisionWorkbench and
#    dependency types compiled by gcc without UBSan type info, which vptr reports on every call.
#    Coverage (SanCov) instrumentation goes into the libraries too, so the fuzzer sees ASP's edges.
COV_FLAGS="${LIB_FUZZING_ENGINE/-fsanitize=fuzzer/-fsanitize=fuzzer-no-link}"
FLAGS="$SANITIZER_FLAGS -fno-sanitize=vptr $COV_FLAGS $DEBUG_FLAGS"
cmake -S "$SRC" -B "$B" -DASP_DEPS_DIR="$E" -DVISIONWORKBENCH_INSTALL_DIR="$VW" \
  -DCMAKE_INSTALL_PREFIX="$B/install" -DCMAKE_BUILD_TYPE=None -DUSE_ISIS=OFF \
  -DCMAKE_C_FLAGS="$FLAGS" -DCMAKE_CXX_FLAGS="$FLAGS" \
  -DOpenMP_C_FLAGS=-fopenmp -DOpenMP_CXX_FLAGS=-fopenmp \
  -DOpenMP_C_LIB_NAMES=omp -DOpenMP_CXX_LIB_NAMES=omp -DOpenMP_omp_LIBRARY="$E/lib/libomp.so" \
  -DCMAKE_SHARED_LINKER_FLAGS="-L$E/lib -Wl,-rpath,$E/lib" -DCMAKE_EXE_LINKER_FLAGS="-L$E/lib -Wl,-rpath,$E/lib"
cmake --build "$B" -j"$MAYHEM_JOBS" --target AspCore AspCamera AspRig

# 2) Harnesses: each links the fuzzing engine, and the run-once driver for a -standalone reproducer.
LIBDIRS="$B/src/asp/Core:$B/src/asp/Camera:$B/src/asp/Rig:$B/src/asp/IsisIO:$B/src/asp/OpenMVG:$B/src/asp/PclIO:$VW/lib:$E/lib:$E/lib/csmplugins"
INC=(-I"$SRC/src" -I"$B/src" -I"$VW/include" -I"$E/include" -I"$E/include/eigen3" -I"$E/include/opencv4")
LIBS=(-L"$B/src/asp/Camera" -L"$B/src/asp/Core" -L"$B/src/asp/Rig" -L"$VW/lib" -L"$E/lib"
      -lAspCamera -lAspRig -lAspCore -lVwCamera -lVwCartography -lVwCore -lVwMath -lVwFileIO -lVwImage
      -lxerces-c -lgdal -lboost_filesystem -lboost_system
      -Wl,--allow-shlib-undefined -Wl,-rpath,"$LIBDIRS" -fopenmp -L"$E/lib" -lomp)
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/lsan_off.o"
for h in "$SRC"/mayhem/harnesses/fuzz_*.cc; do
  n=$(basename "$h" .cc)
  $CXX -std=c++17 $FLAGS "${INC[@]}" -c "$h" -o "$B/$n.o"
  $CXX $FLAGS $LIB_FUZZING_ENGINE "$B/$n.o" "$B/lsan_off.o" "${LIBS[@]}" -o "$OUT/$n"
  $CXX $FLAGS "$B/$n.o" "$B/standalone_main.o" "$B/lsan_off.o" "${LIBS[@]}" -o "$OUT/$n-standalone"
done

# 3) Functional oracle: a known-answer driver over ASP's own parsers and its shipped sample files
#    (src/asp/*/tests), run by mayhem/test.sh.
$CXX -std=c++17 $FLAGS "${INC[@]}" "$SRC/mayhem/oracle/asp_oracle.cc" "$B/lsan_off.o" "${LIBS[@]}" -o "$OUT/asp_oracle"
