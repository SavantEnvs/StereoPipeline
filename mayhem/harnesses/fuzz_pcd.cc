// PCD point clouds via ASP's own reader: asp::PcdReader (Core/PointCloudProcessing.cc): header
// parse (FIELDS/SIZE/TYPE/COUNT/DATA) then ASCII or binary point reads.
#include "fuzz_common.h"
#include <asp/Core/PointUtils.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  fuzz::TempFile f(data, size, ".pcd");
  try {
    asp::PcdReader r(f.path);
    int n = 0;
    while (n++ < 100000 && r.ReadNextPoint()) (void)r.GetPoint();
  } catch (...) {}
  return 0;
}
