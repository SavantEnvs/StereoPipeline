// RPC camera models. First byte picks the loader:
//   even -> asp::RPCXML::read_from_file on a .xml (RPB / rational-function / PeruSat RPC XML)
//   odd  -> asp::RPCModel(filename) on a .RPB text file (RPCModel.cc RPB parser)
#include "fuzz_common.h"
#include <asp/Camera/RPC_XML.h>
#include <asp/Camera/RPCModel.h>
#include <memory>

extern "C" int LLVMFuzzerInitialize(int*, char***) { fuzz::init_xerces(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 1) return -1;
  const bool rpb = data[0] & 1;
  fuzz::TempFile f(data + 1, size - 1, rpb ? ".RPB" : ".xml");
  try {
    if (rpb) {
      asp::RPCModel m(f.path);
    } else {
      asp::RPCXML x;
      x.read_from_file(f.path);
      asp::RPCModel* m = x.rpc_ptr();  // owned by x
      if (m) (void)m->xy_offset();
    }
  } catch (...) {}
  return 0;
}
