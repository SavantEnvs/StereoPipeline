// Point-cloud CSV loading as pc_align does it: asp::CsvConv::parse_csv_format then asp::load_csv
// (Core/EigenUtils.cc load_csv_aux: line tokenizer, LOLA RDR detection, sub-sampling).
// Input layout: byte 0 picks the --csv-format string (or, when >= 4, the first line of the input
// is the format string); byte 1 sets num_points_to_load; the rest is the .csv file.
#include "fuzz_common.h"
#include <asp/Core/CsvPointReader.h>
#include <asp/Core/EigenUtils.h>
#include <vw/Cartography/GeoReference.h>
#include <vw/Cartography/Datum.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  if (size < 2) return -1;
  static const char* kFormats[] = {"", "1:lon 2:lat 3:height_above_datum",
                                   "1:x 2:y 3:z", "2:lat 1:lon 3:radius_m"};
  const uint8_t sel = data[0];
  const int64_t num_points = 1 + data[1];
  data += 2; size -= 2;
  std::string fmt;
  if (sel < 4) {
    fmt = kFormats[sel];
  } else {
    size_t n = 0;
    while (n < size && data[n] != '\n') n++;
    fmt.assign((const char*)data, n);
    if (n < size) n++;
    data += n; size -= n;
  }
  fuzz::TempFile f(data, size, ".csv");
  try {
    asp::CsvConv conv;
    conv.parse_csv_format(fmt, "");
    vw::GeoReference geo;
    geo.set_datum(vw::Datum("WGS84"));
    vw::Vector3 shift;
    bool is_lola = false;
    double median_lon = 0.0;
    Eigen::MatrixXd pts;
    asp::load_csv(f.path, num_points, vw::BBox2(), true, shift, geo, conv,
                  is_lola, median_lon, false, pts);
  } catch (...) {}
  return 0;
}
