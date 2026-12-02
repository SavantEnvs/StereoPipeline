// Known-answer driver over the same ASP parsers the harnesses fuzz, run on the sample files ASP
// ships in src/asp/*/tests. Prints one "<check> <values>" line per check; mayhem/test.sh diffs each
// line against mayhem/oracle/expected.txt.
#include <asp/Camera/RPC_XML.h>
#include <asp/Camera/RPCModel.h>
#include <asp/Camera/SPOT_XML.h>
#include <asp/Core/Nvm.h>
#include <asp/Core/PointUtils.h>
#include <asp/Core/CsvPointReader.h>
#include <asp/Core/EigenUtils.h>
#include <vw/Cartography/GeoReference.h>
#include <vw/Cartography/Datum.h>
#include <xercesc/util/PlatformUtils.hpp>
#include <cstdio>
#include <fstream>
#include <functional>
#include <memory>
#include <string>

static void run(const char* name, std::function<void()> f) {
  try { f(); } catch (std::exception const& e) { printf("%s EXCEPTION %s\n", name, e.what()); }
  catch (...) { printf("%s EXCEPTION unknown\n", name); }
}

int main(int argc, char** argv) {
  std::string src = argc > 1 ? argv[1] : "/mayhem";
  std::string ct = src + "/src/asp/Camera/tests/", cr = src + "/src/asp/Core/tests/";
  std::string tmp = argc > 2 ? argv[2] : "/tmp";
  xercesc::XMLPlatformUtils::Initialize();

  run("dg_xml", [&] {
    asp::GeometricXML geo; asp::AttitudeXML att; asp::EphemerisXML eph; asp::ImageXML img; asp::RPCXML rpc;
    asp::read_xml(ct + "dg_example1.xml", geo, att, eph, img, rpc);
    printf("dg_xml size=%d,%d tlc=%zu eph=%zu att=%zu pos0=%.3f,%.3f,%.3f\n", img.image_size[0],
           img.image_size[1], img.tlc_vec.size(), eph.satellite_position_vec.size(),
           att.satellite_quat_vec.size(), eph.satellite_position_vec.at(0)[0],
           eph.satellite_position_vec.at(0)[1], eph.satellite_position_vec.at(0)[2]);
  });
  run("rpc_xml", [&] {
    asp::RPCXML x; x.read_from_file(ct + "wv_test1.xml");
    asp::RPCModel* m = x.rpc_ptr();  // owned by x
    printf("rpc_xml xyoff=%.4f,%.4f lonlath=%.6f,%.6f,%.3f\n", m->xy_offset()[0], m->xy_offset()[1],
           m->lonlatheight_offset()[0], m->lonlatheight_offset()[1], m->lonlatheight_offset()[2]);
  });
  run("rpb", [&] {
    asp::RPCModel m(ct + "sample.RPB");
    printf("rpb xyoff=%.4f,%.4f xyscale=%.4f,%.4f lonlath=%.6f,%.6f,%.3f\n", m.xy_offset()[0],
           m.xy_offset()[1], m.xy_scale()[0], m.xy_scale()[1], m.lonlatheight_offset()[0],
           m.lonlatheight_offset()[1], m.lonlatheight_offset()[2]);
  });
  run("spot_xml", [&] {
    asp::SpotXML x; x.read_xml(ct + "spot_example1.xml");
    printf("spot_xml size=%d,%d\n", x.image_size[0], x.image_size[1]);
  });
  run("pcd", [&] {
    asp::PcdReader r(cr + "sample_ascii.pcd");
    double s[3] = {0, 0, 0}; int n = 0;
    while (n < 1000 && r.ReadNextPoint()) { vw::Vector3 p = r.GetPoint(); for (int i = 0; i < 3; i++) s[i] += p[i]; n++; }
    printf("pcd n=%d sum=%.2f,%.2f,%.2f\n", n, s[0], s[1], s[2]);
  });
  run("csv", [&] {
    std::string p = tmp + "/asp_oracle.csv";
    { std::ofstream o(p); o << "# lon lat h\n10 20 100\n11 21 200\n12 22 300\n"; }
    asp::CsvConv conv; conv.parse_csv_format("1:lon 2:lat 3:height_above_datum", "");
    vw::GeoReference geo; geo.set_datum(vw::Datum("WGS84"));
    vw::Vector3 shift; bool lola = false; double med = 0; Eigen::MatrixXd d;
    asp::load_csv(p, 100, vw::BBox2(), false, shift, geo, conv, lola, med, false, d);
    printf("csv cols=%ld x0=%.3f y0=%.3f z0=%.3f\n", (long)d.cols(), d(0, 0), d(1, 0), d(2, 0));
    std::remove(p.c_str());
  });
  run("nvm", [&] {
    std::string p = tmp + "/asp_oracle.nvm";
    { std::ofstream o(p);
      o << "NVM_V3\n\n2\na.jpg 500 1 0 0 0 0 0 0 0 0\nb.jpg 500 1 0 0 0 1 0 0 0 0\n\n"
           "1\n1 2 3 255 0 0 2 0 0 10 20 1 0 11 21\n"; }
    asp::nvmData nvm; asp::readNvm(p, true, nvm);
    printf("nvm cams=%zu pts=%zu cid=%zu\n", nvm.cid_to_filename.size(), nvm.pid_to_xyz.size(),
           nvm.cid_to_keypoint_map.size());
    std::remove(p.c_str());
  });
  return 0;
}
