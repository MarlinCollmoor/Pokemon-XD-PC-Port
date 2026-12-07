#include "../src/xd_move_targets.h"

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {
int sFailed = 0;
void Check(bool ok, const char* what) {
  if (!ok) {
    std::fprintf(stderr, "FAILED: %s\n", what);
    sFailed++;
  }
}
std::string Read(const char* path) {
  std::ifstream in(path, std::ios::binary);
  return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
}

int main(int argc, char** argv) {
  using namespace xd::movetargets;
  if (argc >= 4 && std::string(argv[1]) == "--patch") {
    std::string text = Read(argv[2]);
    const bool g57 = argc >= 5 && std::string(argv[4]) == "--gen57";
    const int n = PatchPackMoves(text, g57);
    std::ofstream(argv[3], std::ios::binary) << text;
    std::printf("%d field(s) changed\n", n);
    return 0;
  }
  {
    std::string t = "{\n \"add\": {\"moves\": {\n  \"Aura Sphere\": {\n   \"copy\": \"SWIFT\",\n   \"rangeId\": 4,\n   \"text\": {\"name\": \"AURA SPHERE\", \"rangeId\": 9}\n  },\n"
                    "  \"Mud Bomb\": {\n   \"copy\": \"MUDDY WATER\",\n   \"pp\": 10\n  }\n }}}";
    Check(SetField(t, "Aura Sphere", "rangeId", 0) == 1, "replace reports a change");
    Check(t.find("\"rangeId\": 0,") != std::string::npos, "replaced value");
    Check(t.find("\"rangeId\": 9") != std::string::npos, "the nested rangeId is not touched");
    Check(SetField(t, "Aura Sphere", "rangeId", 0) == 0, "second time: nothing to change");
    Check(SetField(t, "Mud Bomb", "rangeId", 0) == 1, "insert reports a change");
    const size_t mud = t.find("\"Mud Bomb\"");
    Check(mud != std::string::npos && t.find("\"rangeId\": 0,", mud) != std::string::npos, "inserted into the right entry");
    Check(SetField(t, "Nothing", "rangeId", 0) == 0, "no such entry");
    Check(SetField(t, "SWIFT", "rangeId", 3) == 0, "a name that is only a value is no entry");
  }
  {
    std::string t = "{\"Sticky Web\": {\"copy\": \"Splash\", \"rangeId\": 5}}";
    Check(SetField(t, "Sticky Web", "rangeId", 7) == 1 && t == "{\"Sticky Web\": {\"copy\": \"Splash\", \"rangeId\": 7}}", "last field replaced");
    std::string u = "{\"Chatter\": {\"copy\": \"Psybeam\", \"bouon\": 0, \"avg\": 100}}";
    Check(SetField(u, "Chatter", "bouon", 1) == 1 && u == "{\"Chatter\": {\"copy\": \"Psybeam\", \"bouon\": 1, \"avg\": 100}}", "middle field replaced");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\"Aura Sphere\": {\"copy\": \"SWIFT\"}, \"Dark Void\": {\"copy\": \"SING\", \"bouon\": 1}, \"Pound2\": {}}}}";
    Check(PatchPackMoves(t, false) == 3, "Aura Sphere range, Dark Void range and sound");
    Check(t.find("\"rangeId\": 0") != std::string::npos && t.find("\"rangeId\": 4") != std::string::npos, "Aura Sphere 0, Dark Void 4");
    Check(PatchPackMoves(t, false) == 0, "idempotent");
    Check(PatchPackMoves(t, true) == 0, "the Gen 5-7 table does not know these");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\n \"Play Nice\": {\"copy\": \"Splash\", \"animation\": \"Screech\", \"text\": {\"name\": \"PLAY NICE\"}},\n"
                    " \"Baby-Doll Eyes\": {\"copy\": \"Splash\", \"animation\": \"Screech\"},\n \"Noble Roar\": {\"copy\": \"Splash\", \"animation\": \"Screech\"},\n"
                    " \"Confide\": {\"copy\": \"Splash\", \"animation\": \"Growl\"},\n \"Tearful Look\": {\"copy\": \"Splash\"}}}}";
    const std::string before = t;
    Check(PatchPackAnimations(t) == 2, "Play Nice and Baby-Doll Eyes changed");
    Check(t.find("\"Play Nice\": {\"copy\": \"Splash\", \"animation\": \"Charm\"") != std::string::npos, "Play Nice plays Charm");
    Check(t.find("\"Baby-Doll Eyes\": {\"copy\": \"Splash\", \"animation\": \"Charm\"}") != std::string::npos, "Baby-Doll Eyes plays Charm");
    Check(t.find("\"Noble Roar\": {\"copy\": \"Splash\", \"animation\": \"Screech\"}") != std::string::npos, "another move keeps Screech");
    Check(t.find("\"Confide\": {\"copy\": \"Splash\", \"animation\": \"Growl\"}") != std::string::npos, "a row that chose otherwise is left alone");
    Check(t.find("\"Tearful Look\": {\"copy\": \"Splash\"}") != std::string::npos, "a row without the field gets none");
    Check(t.size() == before.size() - 2 * (sizeof("Screech") - sizeof("Charm")), "only the two values changed");
    Check(PatchPackAnimations(t) == 0, "idempotent");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\n"
                    " \"Disarming Voice\": {\"copy\": \"Pound\", \"iryoku\": 40, \"avg\": 0, \"rangeId\": 4},\n"
                    " \"Brutal Swing\": {\"copy\": \"Pound\", \"iryoku\": 60, \"avg\": 100, \"rangeId\": 6},\n"
                    " \"Snarl\": {\"copy\": \"Pound\", \"iryoku\": 55, \"avg\": 95, \"rangeId\": 4},\n"
                    " \"Smart Strike\": {\"copy\": \"SHADOW PUNCH\", \"iryoku\": 70, \"avg\": 0, \"rangeId\": 0},\n"
                    " \"Dazzling Gleam\": {\"copy\": \"HYPER VOICE\", \"iryoku\": 80, \"avg\": 100, \"rangeId\": 6},\n"
                    " \"Hone Claws\": {\"copy\": \"Splash\", \"iryoku\": 0, \"avg\": 0, \"rangeId\": 5},\n"
                    " \"Mind Blown\": {\"seqId\": 7, \"copy\": \"Pound\", \"iryoku\": 150, \"avg\": 100, \"rangeId\": 6}\n"
                    "}}}";
    std::vector<std::string> names;
    Check(PatchPackEffects(t, &names) == 2, "Disarming Voice and Brutal Swing changed");
    Check(names.size() == 2 && names[0] == "Disarming Voice" && names[1] == "Brutal Swing", "the changed moves are named in file order");
    Check(t.find("\"Disarming Voice\": { \"seqId\": 17,") != std::string::npos, "never misses: Swift's effect");
    Check(t.find("\"Brutal Swing\": { \"seqId\": 147,") != std::string::npos, "everyone next to the user: Earthquake's effect");
    Check(t.find("\"Snarl\": {\"copy\"") != std::string::npos, "both foes on the plain hit already works");
    Check(t.find("\"Smart Strike\": {\"copy\"") != std::string::npos && t.find("\"Dazzling Gleam\": {\"copy\"") != std::string::npos,
          "another donor is left alone");
    Check(t.find("\"Hone Claws\": {\"copy\"") != std::string::npos, "a status move is left alone");
    Check(t.find("\"Mind Blown\": {\"seqId\": 7,") != std::string::npos, "a row with its own seqId is left alone");
    Check(PatchPackEffects(t) == 0, "idempotent");
    std::string broken = "{\"add\": {\"moves\": {\"Brutal Swing\": {\"copy\": \"Pound\", \"iryoku\": 60, \"rangeId\": 6";
    Check(PatchPackEffects(broken) == 0, "text that does not parse is left alone");
  }
  {
    std::string t = "{\"add\": {\"moves\": {\"Tailwind\": {\"copy\": \"SAFEGUARD\", \"rangeId\": 0, \"seqId\": 56}, \"Stealth Rock\": {\"copy\": \"SPIKES\", \"rangeId\": 0},"
                    " \"Heal Block\": {\"copy\": \"LEER\", \"rangeId\": 0}, \"Metal Burst\": {\"copy\": \"COUNTER\"}, \"Discharge\": {\"copy\": \"DRAGONBREATH\", \"rangeId\": 0}}}}";
    Check(PatchUsumGen4Targets(t) == 4, "Tailwind, Stealth Rock, Heal Block and Metal Burst");
    Check(t.find("\"Tailwind\": {\"copy\": \"SAFEGUARD\", \"rangeId\": 5,") != std::string::npos, "Tailwind: the user's side");
    Check(t.find("\"Stealth Rock\": {\"copy\": \"SPIKES\", \"rangeId\": 7}") != std::string::npos, "Stealth Rock: the foes' side");
    Check(t.find("\"Heal Block\": {\"copy\": \"LEER\", \"rangeId\": 4}") != std::string::npos, "Heal Block: both foes");
    Check(t.find("\"Metal Burst\": { \"rangeId\": 1,") != std::string::npos, "Metal Burst: whoever hit the user (inserted)");
    Check(t.find("\"Discharge\": {\"copy\": \"DRAGONBREATH\", \"rangeId\": 0}") != std::string::npos, "Discharge keeps one target, as from Battle Revolution");
    Check(PatchUsumGen4Targets(t) == 0, "idempotent");
  }
  std::printf(sFailed == 0 ? "move_targets_test: all passed\n" : "move_targets_test: %d failed\n", sFailed);
  return sFailed == 0 ? 0 : 1;
}
