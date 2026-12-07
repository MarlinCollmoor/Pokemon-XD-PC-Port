#ifndef XD_MOVE_TARGETS_H
#define XD_MOVE_TARGETS_H

#include <string>
#include <vector>

namespace xd::movetargets {

int PatchPackMoves(std::string& text, bool gen57);

int SetField(std::string& text, const std::string& move, const std::string& field, int value);

int PatchPackAnimations(std::string& text);

// A Gen 4 pack made from Ultra Sun / Ultra Moon before its moves had targets: the targets the maker gives now.
int PatchUsumGen4Targets(std::string& text);

// Moves of a Gen 5-7 pack that copy the plain hit (Pound) and need another XD effect: accuracy 0 ("never misses") gets
// Swift's, rangeId 6 ("everyone next to the user") Earthquake's. Only rows without a seqId of their own; names: the moves changed.
int PatchPackEffects(std::string& text, std::vector<std::string>* names = nullptr);

}

#endif
