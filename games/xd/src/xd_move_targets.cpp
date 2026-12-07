#include "xd_move_targets.h"

#include "../../../engine/mods/json.h"

#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstring>

namespace {

struct Fix {
  const char* move;
  const char* field;
  int value;
};

const Fix kGen4[] = {
    {"Miracle Eye", "rangeId", 0}, {"Embargo", "rangeId", 0}, {"Psycho Shift", "rangeId", 0}, {"Gastro Acid", "rangeId", 0},
    {"Power Swap", "rangeId", 0}, {"Guard Swap", "rangeId", 0}, {"Worry Seed", "rangeId", 0}, {"Heart Swap", "rangeId", 0},
    {"Defog", "rangeId", 0}, {"Aura Sphere", "rangeId", 0}, {"Magnet Bomb", "rangeId", 0}, {"Air Slash", "rangeId", 0},
    {"Mud Bomb", "rangeId", 0}, {"Mirror Shot", "rangeId", 0}, {"Psycho Cut", "rangeId", 0}, {"Stone Edge", "rangeId", 0},
    {"Attack Order", "rangeId", 0},
    {"Dark Void", "rangeId", 4}, {"Toxic Spikes", "rangeId", 7},
    {"Bug Buzz", "bouon", 1}, {"Chatter", "bouon", 1}, {"Dark Void", "bouon", 0},
    {"Chatter", "yubiwohuru", 0}, {"Chatter", "monomane", 0}, {"Chatter", "nekonote", 0}, {"Chatter", "negoto", 0},
    {"Metal Burst", "yubiwohuru", 1}, {"Metal Burst", "nekonote", 1}, {"Me First", "monomane", 1}, {"Copycat", "monomane", 1},
    {"Shadow Force", "hidenFlag", 0},
};

const Fix kGen57[] = {
    {"Sticky Web", "rangeId", 7},
};

// A Gen 4 pack made from Ultra Sun / Ultra Moon wrote no targets, so every move was "one chosen target" (Tailwind asked for a
// foe in doubles). These are the values the maker gives now (Dark Void and Toxic Spikes are in kGen4 already); a pack made from
// Battle Revolution reads its own targets and never gets these.
const Fix kUsumGen4[] = {
    {"Roost", "rangeId", 5}, {"Gravity", "rangeId", 5}, {"Healing Wish", "rangeId", 5}, {"Tailwind", "rangeId", 5},
    {"Acupressure", "rangeId", 5}, {"Metal Burst", "rangeId", 1}, {"Heal Block", "rangeId", 4}, {"Power Trick", "rangeId", 5},
    {"Lucky Chant", "rangeId", 5}, {"Copycat", "rangeId", 5}, {"Aqua Ring", "rangeId", 5}, {"Magnet Rise", "rangeId", 5},
    {"Rock Polish", "rangeId", 5}, {"Nasty Plot", "rangeId", 5}, {"Trick Room", "rangeId", 5}, {"Captivate", "rangeId", 4},
    {"Stealth Rock", "rangeId", 7}, {"Defend Order", "rangeId", 5}, {"Heal Order", "rangeId", 5}, {"Lunar Dance", "rangeId", 5},
};

// XD's effect numbers (seqId) that PatchPackEffects gives: Swift's skips the accuracy roll, Earthquake's goes on from the first
// target to the other foe and the ally.
constexpr int kSeqNeverMisses = 17, kSeqHitsAllNextToUser = 147;
constexpr int kRangeAllNextToUser = 6;

bool IsSpace(char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }

size_t StringEnd(const std::string& t, size_t i) {
  for (size_t p = i + 1; p < t.size(); p++) {
    if (t[p] == '\\') p++;
    else if (t[p] == '"') return p;
  }
  return std::string::npos;
}

}

namespace xd::movetargets {

namespace {
int SetFieldText(std::string& text, const std::string& move, const std::string& field, const std::string& number, const std::string& onlyIf) {
  const std::string quoted = "\"" + move + "\"";
  for (size_t at = text.find(quoted); at != std::string::npos; at = text.find(quoted, at + 1)) {
    size_t p = at + quoted.size();
    while (p < text.size() && IsSpace(text[p])) p++;
    if (p >= text.size() || text[p] != ':') continue;
    p++;
    while (p < text.size() && IsSpace(text[p])) p++;
    if (p >= text.size() || text[p] != '{') continue;
    const size_t open = p;
    int depth = 0;
    size_t close = std::string::npos;
    size_t valueAt = std::string::npos, valueEnd = std::string::npos;
    for (size_t i = open; i < text.size(); i++) {
      const char c = text[i];
      if (c == '"') {
        const size_t e = StringEnd(text, i);
        if (e == std::string::npos) return 0;
        if (depth == 1 && valueAt == std::string::npos && text.compare(i + 1, e - i - 1, field) == 0 && e - i - 1 == field.size()) {
          size_t q = e + 1;
          while (q < text.size() && IsSpace(text[q])) q++;
          if (q < text.size() && text[q] == ':') {
            q++;
            while (q < text.size() && IsSpace(text[q])) q++;
            size_t r = q;
            while (r < text.size() && text[r] != ',' && text[r] != '}' && !IsSpace(text[r])) r++;
            valueAt = q;
            valueEnd = r;
          }
        }
        i = e;
      } else if (c == '{' || c == '[') {
        depth++;
      } else if (c == '}' || c == ']') {
        depth--;
        if (depth == 0) {
          close = i;
          break;
        }
      }
    }
    if (close == std::string::npos) return 0;
    if (valueAt != std::string::npos) {
      if (text.compare(valueAt, valueEnd - valueAt, number) == 0) return 0;
      if (!onlyIf.empty() && text.compare(valueAt, valueEnd - valueAt, onlyIf) != 0) return 0;
      text.replace(valueAt, valueEnd - valueAt, number);
      return 1;
    }
    if (!onlyIf.empty()) return 0;
    text.insert(open + 1, " \"" + field + "\": " + number + ",");
    return 1;
  }
  return 0;
}
}

int SetField(std::string& text, const std::string& move, const std::string& field, int value) {
  return SetFieldText(text, move, field, std::to_string(value), "");
}

int PatchPackAnimations(std::string& text) {
  static const char* const kCharm[] = {"Play Nice", "Baby-Doll Eyes", "Tearful Look", "Confide"};
  int changed = 0;
  for (const char* m : kCharm) changed += SetFieldText(text, m, "animation", "\"Charm\"", "\"Screech\"");
  return changed;
}

int PatchPackMoves(std::string& text, bool gen57) {
  int changed = 0;
  if (gen57) {
    for (const Fix& f : kGen57) changed += SetField(text, f.move, f.field, f.value);
  } else {
    for (const Fix& f : kGen4) changed += SetField(text, f.move, f.field, f.value);
  }
  return changed;
}

int PatchUsumGen4Targets(std::string& text) {
  int changed = 0;
  for (const Fix& f : kUsumGen4) changed += SetField(text, f.move, f.field, f.value);
  return changed;
}

int PatchPackEffects(std::string& text, std::vector<std::string>* names) {
  namespace J = engine::mods::json;
  J::Value root;
  J::Reader reader(text);
  if (!reader.Document(root) || root.kind != J::Value::Kind::Object) return 0;
  const auto add = root.fields.find("add");
  if (add == root.fields.end() || add->second.kind != J::Value::Kind::Object) return 0;
  const auto moves = add->second.fields.find("moves");
  if (moves == add->second.fields.end() || moves->second.kind != J::Value::Kind::Object) return 0;
  auto number = [](const J::Value& m, const char* field, double otherwise) {
    const auto it = m.fields.find(field);
    return it != m.fields.end() && it->second.kind == J::Value::Kind::Number ? it->second.number : otherwise;
  };
  int changed = 0;
  for (const std::string& name : moves->second.order) {
    const J::Value& m = moves->second.fields.at(name);
    if (m.kind != J::Value::Kind::Object || m.fields.count("seqId") != 0) continue;
    // Only the maker's plain-hit donor: XD's effect 0, which rolls the accuracy and hits one target.
    const auto copy = m.fields.find("copy");
    if (copy == m.fields.end() || copy->second.kind != J::Value::Kind::String) continue;
    std::string donor = copy->second.text;
    for (char& c : donor) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (donor != "POUND" || number(m, "iryoku", 0) <= 0) continue;
    int seq = 0;
    if (number(m, "avg", 100) == 0) seq = kSeqNeverMisses;
    else if (number(m, "rangeId", 0) == kRangeAllNextToUser) seq = kSeqHitsAllNextToUser;
    if (seq == 0 || SetField(text, name, "seqId", seq) == 0) continue;
    changed++;
    if (names != nullptr) names->push_back(name);
  }
  return changed;
}

}
