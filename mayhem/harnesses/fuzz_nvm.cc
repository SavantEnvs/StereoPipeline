// NVM structure-from-motion files: asp::readNvm (Core/Nvm.cc), then the conversion to a control
// network that bundle_adjust / rig_calibrator perform on it. Byte 0 picks nvm_no_shift.
#include "fuzz_common.h"
#include <asp/Core/Nvm.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const bool no_shift = data[0] & 1;
  fuzz::TempFile f(data + 1, size - 1, ".nvm");
  try {
    asp::nvmData nvm;
    asp::readNvm(f.path, no_shift, nvm);
  } catch (...) {}
  return 0;
}
