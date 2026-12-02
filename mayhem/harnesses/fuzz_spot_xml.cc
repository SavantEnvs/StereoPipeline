// SPOT5 DIMAP metadata: asp::SpotXML::read_xml (Camera/SPOT_XML.cc).
#include "fuzz_common.h"
#include <asp/Camera/SPOT_XML.h>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::init_xerces(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  fuzz::TempFile f(data, size, ".xml");
  try {
    asp::SpotXML x;
    x.read_xml(f.path);
  } catch (...) {}
  return 0;
}
