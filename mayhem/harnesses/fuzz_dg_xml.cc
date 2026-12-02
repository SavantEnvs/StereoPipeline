// DigitalGlobe / WorldView camera metadata XML: asp::read_xml (Camera/RPC_XML.cc, XMLBase.cc)
// parses the geometric, attitude, ephemeris, image and RPC sections, as dg camera loading does.
#include "fuzz_common.h"
#include <asp/Camera/RPC_XML.h>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::init_xerces(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  fuzz::TempFile f(data, size, ".xml");
  try {
    asp::GeometricXML geo; asp::AttitudeXML att; asp::EphemerisXML eph;
    asp::ImageXML img; asp::RPCXML rpc;
    asp::read_xml(f.path, geo, att, eph, img, rpc);
  } catch (...) {}  // xerces exceptions are not std::exception; rejected input is not a bug
  return 0;
}
