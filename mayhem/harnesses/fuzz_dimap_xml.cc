// DIMAP-family sensor metadata. Byte 0 picks the parser:
//   0 Pleiades (Camera/PleiadesXML.cc), 1 PeruSat (PeruSatXML.cc), 2 ASTER (ASTER_XML.cc),
//   3 ALOS PRISM (PRISM_XML.cc parsePrismXml).
#include "fuzz_common.h"
#include <asp/Camera/PleiadesXML.h>
#include <asp/Camera/PeruSatXML.h>
#include <asp/Camera/ASTER_XML.h>
#include <asp/Camera/PRISM_XML.h>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::init_xerces(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const int which = data[0] % 4;
  fuzz::TempFile f(data + 1, size - 1, which == 3 ? ".DIMA" : ".xml");
  try {
    if (which == 0) { asp::PleiadesXML x; x.read_xml(f.path); }
    else if (which == 1) { asp::PeruSatXML x; x.read_xml(f.path); }
    else if (which == 2) { asp::ASTERXML x; x.read_xml(f.path); }
    else {
      int ncols = 0, nrows = 0; std::string view; double t0 = 0, t1 = 0;
      std::vector<vw::Vector3> pos, vel, rpy; std::vector<double> pt, rt;
      asp::parsePrismXml(f.path, ncols, nrows, view, t0, t1, pos, vel, pt, rpy, rt);
    }
  } catch (...) {}
  return 0;
}
