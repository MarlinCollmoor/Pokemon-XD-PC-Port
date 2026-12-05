#ifndef XD_SPOT_ROTATION_H
#define XD_SPOT_ROTATION_H

// Poke Spot rotation and Poke Spot speed (settings gameplay.spot_rotation, gameplay.spot_speed): src/spot_rotation.cpp.
namespace xd::spots {

// The save extension section "spot_rotation" (the list each spot deals from and where the deck stands).
void RegisterSaveExt();
// A new game: the rotation starts from the top of the deck.
void NewPlaythrough();

}

#endif
