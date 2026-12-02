// Shared helpers for the ASP file-format harnesses. Every ASP loader takes a file PATH (and some
// dispatch on the extension), so each input is written to a fresh temp file under $TMPDIR and
// removed after the call. Nothing else is kept across inputs.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include <xercesc/util/PlatformUtils.hpp>

namespace fuzz {
struct TempFile {
  std::string path;
  TempFile(const uint8_t* data, size_t size, const char* ext) {
    const char* t = getenv("TMPDIR");
    std::string tmpl = std::string(t && *t ? t : "/tmp") + "/aspfuzz-XXXXXX" + ext;
    std::string buf = tmpl;
    int fd = mkstemps(&buf[0], (int)std::string(ext).size());
    if (fd < 0) abort();
    size_t off = 0;
    while (off < size) {
      ssize_t w = write(fd, data + off, size - off);
      if (w <= 0) abort();
      off += (size_t)w;
    }
    close(fd);
    path = buf;
  }
  ~TempFile() { unlink(path.c_str()); }
};
// xerces must be initialized once per process before any DOM parse (ASP's own tools do this in main).
inline void init_xerces() { xercesc::XMLPlatformUtils::Initialize(); }
}  // namespace fuzz
