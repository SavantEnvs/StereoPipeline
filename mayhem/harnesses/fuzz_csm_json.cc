// CSM camera files (.json): asp::CsmModel::load_model (Camera/CsmModel.cc), what bundle_adjust,
// stereo and cam_test call on a user-supplied camera. It sniffs whether the file is a USGS model
// state or an ISD, reads the ellipsoid and model name, builds the usgscsm model, normalizes the
// linescan quaternions and fits the approximate camera.
// The CSM plugin list is loaded once per process (CsmModel::initialize_plugins) and only read
// afterwards, so no input changes state another input sees.
#include "fuzz_common.h"
#include <asp/Camera/CsmModel.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  fuzz::TempFile f(data, size, ".json");
  try {
    asp::CsmModel m;
    m.load_model(f.path);
  } catch (...) {}
  return 0;
}
