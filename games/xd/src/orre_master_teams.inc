// The Orre Colosseum's Master rank: the 28 trainers, in the order of the Colosseum's own (O11 to O74: challenge 1 to 7,
// four battles each). Each copies the trainer of the same place (name, look, words) and gets the Colosseum's strongest
// AI. Six Pokemon each; the trainer brings four, always those marked kKey (a Mega or a Primal boss). Every Pokemon has
// all individual values 31 (Speed 0 for kSlow, the Trick Room team), effort values by the preset, the level of the
// Master rank (80, or your highest level). Names are the game's (spaces, case and dashes do not matter); the Pokemon,
// moves and items of the Gen 4 and Gen 5-7 packs are named by the pack's names.
//
// Challenges 1 to 3: one Mega each. 4 to 6: two Megas each. 7: legends; Primal Groudon, Xerneas and Yveltal, Mega
// Mewtwo X with a Mega Gyarados, and last Mega Mewtwo Y, Mega Rayquaza and Primal Kyogre together.
// Left out on purpose: moves the port only knows by name (Wide Guard, Quick Guard, Ally Switch...) and the five spread
// moves that still hit one target (Sludge Wave, Bulldoze, Searing Shot, Parabolic Charge, Mind Blown).

// clang-format off
const MasterTrainer kMasterTrainers[] = {
  // ---- Challenge 1 -------------------------------------------------------------------------------------------------
  {"O11", {  // grass and bugs: Mega Venusaur
    {"Venusaur", "Venusaurite", "Modest", 0, {"Giga Drain", "Sludge Bomb", "Earth Power", "Protect"}, kBulkSpa, kKey},
    {"Breloom", "Focus Sash", "Jolly", 0, {"Spore", "Mach Punch", "Seed Bomb", "Rock Slide"}, kAtk, 0},
    {"Amoonguss", "Sitrus Berry", "Relaxed", 0, {"Rage Powder", "Spore", "Giga Drain", "Protect"}, kPhysWall, 0},
    {"Volcarona", "Charcoal", "Modest", 0, {"Quiver Dance", "Fiery Dance", "Bug Buzz", "Protect"}, kSpa, 0},
    {"Ferrothorn", "Leftovers", "Relaxed", 0, {"Gyro Ball", "Power Whip", "Leech Seed", "Protect"}, kPhysWall, kSlow},
    {"Yanmega", "Choice Specs", "Modest", 0, {"Bug Buzz", "Air Slash", "Giga Drain", "Ancient Power"}, kSpa, 0},
  }},
  {"O12", {  // Trick Room: Mega Mawile
    {"Mawile", "Mawilite", "Brave", 0, {"Iron Head", "Play Rough", "Sucker Punch", "Protect"}, kBulkAtk, kKey | kSlow},
    {"Porygon2", "Leftovers", "Sassy", 0, {"Trick Room", "Ice Beam", "Thunderbolt", "Recover"}, kSpecWall, kSlow},
    {"Reuniclus", "Sitrus Berry", "Quiet", 1, {"Trick Room", "Psychic", "Focus Blast", "Protect"}, kBulkSpa, kSlow},
    {"Conkeldurr", "Lum Berry", "Brave", 0, {"Drain Punch", "Mach Punch", "Ice Punch", "Protect"}, kBulkAtk, kSlow},
    {"Rhyperior", "Weakness Policy", "Brave", 1, {"Rock Slide", "High Horsepower", "Ice Punch", "Protect"}, kBulkAtk, kSlow},
    {"Snorlax", "Chesto Berry", "Brave", 1, {"Body Slam", "High Horsepower", "Crunch", "Rest"}, kBulkAtk, kSlow},
  }},
  {"O13", {  // Tailwind and fliers: Mega Pidgeot
    {"Pidgeot", "Pidgeotite", "Timid", 0, {"Hurricane", "Heat Wave", "Tailwind", "Protect"}, kSpa, kKey},
    {"Togekiss", "Leftovers", "Modest", 1, {"Air Slash", "Dazzling Gleam", "Follow Me", "Protect"}, kBulkSpa, 0},
    {"Staraptor", "Choice Band", "Jolly", 0, {"Brave Bird", "Close Combat", "U-turn", "Quick Attack"}, kAtk, 0},
    {"Porygon-Z", "Choice Specs", "Modest", 0, {"Tri Attack", "Ice Beam", "Thunderbolt", "Shadow Ball"}, kSpa, 0},
    {"Braviary", "Life Orb", "Adamant", 1, {"Brave Bird", "Close Combat", "Rock Slide", "Protect"}, kAtk, 0},
    {"Cinccino", "King's Rock", "Jolly", 1, {"Tail Slap", "Rock Blast", "Bullet Seed", "U-turn"}, kAtk, 0},
  }},
  {"O14", {  // walls: Mega Sableye
    {"Sableye", "Sablenite", "Calm", 0, {"Foul Play", "Will-O-Wisp", "Fake Out", "Recover"}, kSpecWall, kKey},
    {"Blissey", "Leftovers", "Bold", 0, {"Seismic Toss", "Soft-Boiled", "Toxic", "Protect"}, kPhysWall, 0},
    {"Toxapex", "Black Sludge", "Bold", 0, {"Scald", "Toxic", "Baneful Bunker", "Recover"}, kPhysWall, 0},
    {"Skarmory", "Rocky Helmet", "Impish", 0, {"Brave Bird", "Iron Head", "Roost", "Protect"}, kPhysWall, 0},
    {"Milotic", "Mystic Water", "Bold", 0, {"Scald", "Ice Beam", "Recover", "Protect"}, kPhysWall, 0},
    {"Gastrodon", "Shell Bell", "Calm", 1, {"Earth Power", "Scald", "Recover", "Protect"}, kSpecWall, 0},
  }},
  // ---- Challenge 2 -------------------------------------------------------------------------------------------------
  {"O21", {  // sand: Mega Steelix
    {"Steelix", "Steelixite", "Adamant", 0, {"Heavy Slam", "High Horsepower", "Rock Slide", "Protect"}, kBulkAtk, kKey},
    {"Tyranitar", "Leftovers", "Adamant", 0, {"Rock Slide", "Crunch", "Low Kick", "Protect"}, kBulkAtk, 0},
    {"Excadrill", "Soft Sand", "Jolly", 0, {"Drill Run", "Iron Head", "Rock Slide", "Protect"}, kAtk, 0},
    {"Garchomp", "Choice Scarf", "Jolly", 0, {"Dragon Claw", "Earthquake", "Stone Edge", "Fire Fang"}, kAtk, 0},
    {"Hippowdon", "Sitrus Berry", "Impish", 0, {"High Horsepower", "Slack Off", "Yawn", "Protect"}, kPhysWall, 0},
    {"Krookodile", "Black Glasses", "Jolly", 0, {"High Horsepower", "Crunch", "Rock Slide", "Protect"}, kAtk, 0},
  }},
  {"O22", {  // rain: Mega Blastoise
    {"Blastoise", "Blastoisinite", "Modest", 0, {"Water Pulse", "Dark Pulse", "Aura Sphere", "Protect"}, kBulkSpa, kKey},
    {"Ludicolo", "Leftovers", "Modest", 0, {"Fake Out", "Rain Dance", "Muddy Water", "Energy Ball"}, kSpa, 0},
    {"Kingdra", "Dragon Fang", "Modest", 0, {"Muddy Water", "Draco Meteor", "Ice Beam", "Protect"}, kSpa, 0},
    {"Greninja", "Life Orb", "Timid", 0, {"Hydro Pump", "Dark Pulse", "Ice Beam", "Protect"}, kSpa, 0},
    {"Magnezone", "Magnet", "Modest", 1, {"Thunder", "Flash Cannon", "Volt Switch", "Protect"}, kBulkSpa, 0},
    {"Empoleon", "Mystic Water", "Modest", 0, {"Scald", "Flash Cannon", "Ice Beam", "Protect"}, kBulkSpa, 0},
  }},
  {"O23", {  // tricks: Mega Gengar
    {"Gengar", "Gengarite", "Timid", 0, {"Shadow Ball", "Sludge Bomb", "Dazzling Gleam", "Protect"}, kSpa, kKey},
    {"Shedinja", "Lum Berry", "Adamant", 0, {"Shadow Sneak", "X-Scissor", "Will-O-Wisp", "Protect"}, kAtk, 0},
    {"Mimikyu", "Sitrus Berry", "Jolly", 0, {"Play Rough", "Shadow Claw", "Shadow Sneak", "Protect"}, kAtk, 0},
    {"Zoroark", "Life Orb", "Timid", 0, {"Night Daze", "Focus Blast", "Flamethrower", "Protect"}, kSpa, 0},
    {"Whimsicott", "Leftovers", "Timid", 0, {"Tailwind", "Moonblast", "Encore", "Protect"}, kSpa, 0},
    {"Aegislash", "Weakness Policy", "Quiet", 0, {"Shadow Ball", "Flash Cannon", "King's Shield", "Sacred Sword"}, kBulkSpa, 0},
  }},
  {"O24", {  // steel: Mega Metagross
    {"Metagross", "Metagrossite", "Jolly", 0, {"Meteor Mash", "Zen Headbutt", "Bullet Punch", "Protect"}, kAtk, kKey},
    {"Magearna", "Leftovers", "Modest", 0, {"Fleur Cannon", "Flash Cannon", "Volt Switch", "Protect"}, kBulkSpa, 0},
    {"Celesteela", "Sitrus Berry", "Adamant", 0, {"Heavy Slam", "Flame Charge", "Leech Seed", "Protect"}, kBulkAtk, 0},
    {"Heatran", "Air Balloon", "Modest", 0, {"Heat Wave", "Earth Power", "Flash Cannon", "Protect"}, kSpa, 0},
    {"Bisharp", "Black Glasses", "Adamant", 0, {"Sucker Punch", "Iron Head", "Night Slash", "Protect"}, kBulkAtk, 0},
    {"Kartana", "Choice Scarf", "Jolly", 0, {"Leaf Blade", "Sacred Sword", "Smart Strike", "Night Slash"}, kAtk, 0},
  }},
  // ---- Challenge 3 -------------------------------------------------------------------------------------------------
  {"O31", {  // fast attackers: Mega Garchomp
    {"Garchomp", "Garchompite", "Jolly", 0, {"Dragon Claw", "Earthquake", "Rock Slide", "Protect"}, kAtk, kKey},
    {"Latios", "Soul Dew", "Timid", 0, {"Draco Meteor", "Psychic", "Surf", "Protect"}, kSpa, 0},
    {"Zapdos", "Magnet", "Timid", 0, {"Thunderbolt", "Heat Wave", "Tailwind", "Protect"}, kSpa, 0},
    {"Weavile", "Never-Melt Ice", "Jolly", 0, {"Icicle Crash", "Night Slash", "Fake Out", "Ice Shard"}, kAtk, 0},
    {"Infernape", "Life Orb", "Naive", 0, {"Fake Out", "Close Combat", "Flare Blitz", "Protect"}, kAtk, 0},
    {"Hydreigon", "Choice Specs", "Timid", 0, {"Dark Pulse", "Draco Meteor", "Flamethrower", "Earth Power"}, kSpa, 0},
  }},
  {"O32", {  // Mega Lucario and friends
    {"Lucario", "Lucarionite", "Timid", 0, {"Aura Sphere", "Flash Cannon", "Dark Pulse", "Protect"}, kSpa, kKey},
    {"Tapu Koko", "Life Orb", "Timid", 0, {"Thunderbolt", "Dazzling Gleam", "Volt Switch", "Protect"}, kSpa, 0},
    {"Terrakion", "Choice Scarf", "Jolly", 0, {"Rock Slide", "Close Combat", "Stone Edge", "Quick Attack"}, kAtk, 0},
    {"Mamoswine", "Never-Melt Ice", "Adamant", 0, {"Icicle Crash", "Earthquake", "Ice Shard", "Protect"}, kAtk, 0},
    {"Cobalion", "Metal Coat", "Jolly", 0, {"Iron Head", "Sacred Sword", "Thunder Wave", "Protect"}, kAtk, 0},
    {"Tornadus", "Sharp Beak", "Timid", 0, {"Hurricane", "Heat Wave", "Tailwind", "Protect"}, kSpa, 0},
  }},
  {"O33", {  // fire and steel: Mega Scizor
    {"Scizor", "Scizorite", "Adamant", 0, {"Bullet Punch", "U-turn", "Superpower", "Protect"}, kBulkAtk, kKey},
    {"Arcanine", "Charcoal", "Adamant", 0, {"Flare Blitz", "Extreme Speed", "Wild Charge", "Protect"}, kAtk, 0},
    {"Chandelure", "Choice Specs", "Modest", 0, {"Heat Wave", "Shadow Ball", "Energy Ball", "Overheat"}, kSpa, 0},
    {"Genesect", "Lum Berry", "Hasty", 0, {"Iron Head", "U-turn", "Flamethrower", "Ice Beam"}, kMixed, 0},
    {"Tapu Bulu", "Miracle Seed", "Adamant", 0, {"Wood Hammer", "Horn Leech", "Superpower", "Protect"}, kBulkAtk, 0},
    {"Victini", "Choice Band", "Adamant", 0, {"V-create", "Zen Headbutt", "U-turn", "Bolt Strike"}, kAtk, 0},
  }},
  {"O34", {  // dragons: Mega Salamence
    {"Salamence", "Salamencite", "Modest", 0, {"Hyper Voice", "Draco Meteor", "Flamethrower", "Protect"}, kSpa, kKey},
    {"Dragonite", "Weakness Policy", "Adamant", 0, {"Extreme Speed", "Dragon Claw", "Fire Punch", "Protect"}, kBulkAtk, 0},
    {"Haxorus", "Dragon Fang", "Jolly", 1, {"Dragon Claw", "Earthquake", "Rock Slide", "Protect"}, kAtk, 0},
    {"Kommo-o", "Life Orb", "Modest", 0, {"Clanging Scales", "Focus Blast", "Flamethrower", "Protect"}, kSpa, 0},
    {"Goodra", "Leftovers", "Modest", 0, {"Draco Meteor", "Muddy Water", "Sludge Bomb", "Protect"}, kBulkSpa, 0},
    {"Noivern", "Sharp Beak", "Timid", 1, {"Boomburst", "Draco Meteor", "Hurricane", "Tailwind"}, kSpa, 0},
  }},
  // ---- Challenge 4: two Megas each ---------------------------------------------------------------------------------
  {"O41", {  // fairies: Mega Gardevoir and Mega Latias
    {"Gardevoir", "Gardevoirite", "Modest", 0, {"Hyper Voice", "Psychic", "Shadow Ball", "Protect"}, kSpa, kKey},
    {"Latias", "Latiasite", "Timid", 0, {"Draco Meteor", "Psychic", "Tailwind", "Protect"}, kSpa, kKey},
    {"Tapu Lele", "Choice Specs", "Timid", 0, {"Psychic", "Moonblast", "Dazzling Gleam", "Focus Blast"}, kSpa, 0},
    {"Azumarill", "Sitrus Berry", "Adamant", 1, {"Play Rough", "Waterfall", "Aqua Jet", "Protect"}, kBulkAtk, 0},
    {"Primarina", "Mystic Water", "Modest", 0, {"Moonblast", "Hydro Pump", "Ice Beam", "Protect"}, kBulkSpa, 0},
    {"Clefable", "Leftovers", "Bold", 0, {"Moonblast", "Follow Me", "Moonlight", "Protect"}, kPhysWall, 0},
  }},
  {"O42", {  // psychics: Mega Alakazam and Mega Kangaskhan
    {"Alakazam", "Alakazite", "Timid", 0, {"Psychic", "Shadow Ball", "Focus Blast", "Protect"}, kSpa, kKey},
    {"Kangaskhan", "Kangaskhanite", "Adamant", 0, {"Fake Out", "Double-Edge", "Sucker Punch", "Power-Up Punch"}, kAtk, kKey},
    {"Cresselia", "Leftovers", "Bold", 0, {"Psychic", "Ice Beam", "Helping Hand", "Protect"}, kPhysWall, 0},
    {"Hoopa", "Choice Specs", "Modest", 0, {"Psyshock", "Shadow Ball", "Focus Blast", "Psychic"}, kSpa, 0},
    {"Toxicroak", "Life Orb", "Adamant", 0, {"Fake Out", "Drain Punch", "Sucker Punch", "Poison Jab"}, kAtk, 0},
    {"Bronzong", "Lum Berry", "Relaxed", 0, {"Gyro Ball", "Trick Room", "Psychic", "Protect"}, kPhysWall, kSlow},
  }},
  {"O43", {  // fighters: Mega Blaziken and Mega Lopunny
    {"Blaziken", "Blazikenite", "Adamant", 0, {"Flare Blitz", "Hi Jump Kick", "Rock Slide", "Protect"}, kAtk, kKey},
    {"Lopunny", "Lopunnite", "Jolly", 0, {"Fake Out", "Double-Edge", "Hi Jump Kick", "Protect"}, kAtk, kKey},
    {"Pheromosa", "Life Orb", "Jolly", 0, {"Close Combat", "U-turn", "Poison Jab", "Protect"}, kAtk, 0},
    {"Buzzwole", "Lum Berry", "Adamant", 0, {"Drain Punch", "Hammer Arm", "Ice Punch", "Protect"}, kBulkAtk, 0},
    {"Crobat", "Sharp Beak", "Jolly", 0, {"Brave Bird", "Cross Poison", "Tailwind", "Protect"}, kAtk, 0},
    {"Machamp", "Sitrus Berry", "Adamant", 0, {"Close Combat", "Rock Slide", "Bullet Punch", "Protect"}, kBulkAtk, 0},
  }},
  {"O44", {  // Mega Aerodactyl and Mega Charizard X
    {"Aerodactyl", "Aerodactylite", "Jolly", 0, {"Rock Slide", "Ice Fang", "Tailwind", "Protect"}, kAtk, kKey},
    {"Charizard", "Charizardite X", "Adamant", 0, {"Flare Blitz", "Dragon Claw", "Thunder Punch", "Protect"}, kAtk, kKey},
    {"Marowak (Alola)", "Thick Club", "Adamant", 1, {"Flare Blitz", "Shadow Bone", "Bonemerang", "Protect"}, kBulkAtk, 0},
    {"Tapu Fini", "Leftovers", "Calm", 0, {"Muddy Water", "Moonblast", "Nature's Madness", "Protect"}, kSpecWall, 0},
    {"Zeraora", "Life Orb", "Jolly", 0, {"Plasma Fists", "Close Combat", "Volt Switch", "Protect"}, kAtk, 0},
    {"Landorus (Therian)", "Choice Scarf", "Jolly", 0, {"Earthquake", "Rock Slide", "U-turn", "Stone Edge"}, kAtk, 0},
  }},
  // ---- Challenge 5: two Megas each ---------------------------------------------------------------------------------
  {"O51", {  // lightning and fire: Mega Manectric and Mega Houndoom
    {"Manectric", "Manectite", "Timid", 0, {"Thunderbolt", "Overheat", "Volt Switch", "Protect"}, kSpa, kKey},
    {"Houndoom", "Houndoominite", "Timid", 0, {"Heat Wave", "Dark Pulse", "Nasty Plot", "Protect"}, kSpa, kKey},
    {"Zekrom", "Life Orb", "Adamant", 0, {"Bolt Strike", "Dragon Claw", "Rock Slide", "Protect"}, kAtk, 0},
    {"Reshiram", "Choice Specs", "Modest", 0, {"Blue Flare", "Draco Meteor", "Earth Power", "Heat Wave"}, kSpa, 0},
    {"Raikou", "Expert Belt", "Timid", 0, {"Thunderbolt", "Shadow Ball", "Extrasensory", "Protect"}, kSpa, 0},
    {"Hitmontop", "Lum Berry", "Adamant", 0, {"Fake Out", "Close Combat", "Sucker Punch", "Protect"}, kBulkAtk, 0},
  }},
  {"O52", {  // Johto: Mega Tyranitar and Mega Ampharos, Ho-Oh and Lugia
    {"Tyranitar", "Tyranitarite", "Adamant", 0, {"Rock Slide", "Crunch", "Superpower", "Protect"}, kBulkAtk, kKey},
    {"Ampharos", "Ampharosite", "Modest", 0, {"Thunderbolt", "Dragon Pulse", "Focus Blast", "Protect"}, kBulkSpa, kKey},
    {"Ho-Oh", "Charcoal", "Adamant", 0, {"Sacred Fire", "Brave Bird", "Recover", "Protect"}, kBulkAtk, 0},
    {"Lugia", "Leftovers", "Bold", 0, {"Aeroblast", "Ice Beam", "Roost", "Tailwind"}, kSpecWall, 0},
    {"Suicune", "Mystic Water", "Calm", 0, {"Scald", "Ice Beam", "Tailwind", "Protect"}, kSpecWall, 0},
    {"Celebi", "Miracle Seed", "Modest", 0, {"Giga Drain", "Psychic", "Earth Power", "Protect"}, kBulkSpa, 0},
  }},
  {"O53", {  // Hoenn: Mega Sceptile and Mega Swampert
    {"Sceptile", "Sceptilite", "Timid", 0, {"Leaf Storm", "Dragon Pulse", "Focus Blast", "Protect"}, kSpa, kKey},
    {"Swampert", "Swampertite", "Adamant", 0, {"Waterfall", "Earthquake", "Ice Punch", "Protect"}, kAtk, kKey},
    {"Jirachi", "Leftovers", "Adamant", 0, {"Iron Head", "Zen Headbutt", "Follow Me", "Protect"}, kBulkAtk, 0},
    {"Salamence", "Life Orb", "Naive", 0, {"Draco Meteor", "Flamethrower", "Rock Slide", "Protect"}, kMixed, 0},
    {"Hariyama", "Sitrus Berry", "Adamant", 0, {"Fake Out", "Close Combat", "Rock Slide", "Protect"}, kBulkAtk, 0},
    {"Deoxys", "Focus Sash", "Naive", 0, {"Psycho Boost", "Superpower", "Extreme Speed", "Protect"}, kMixed, 0},
  }},
  {"O54", {  // Kanto in the sun: Mega Charizard Y and Mega Pinsir
    {"Charizard", "Charizardite Y", "Timid", 0, {"Heat Wave", "Solar Beam", "Air Slash", "Protect"}, kSpa, kKey},
    {"Pinsir", "Pinsirite", "Jolly", 0, {"Double-Edge", "Quick Attack", "Close Combat", "Protect"}, kAtk, kKey},
    {"Moltres", "Life Orb", "Modest", 0, {"Heat Wave", "Air Slash", "Tailwind", "Protect"}, kSpa, 0},
    {"Mew", "Leftovers", "Bold", 0, {"Psychic", "Will-O-Wisp", "Tailwind", "Protect"}, kPhysWall, 0},
    {"Venusaur", "Miracle Seed", "Modest", 0, {"Giga Drain", "Sludge Bomb", "Earth Power", "Sleep Powder"}, kSpa, 0},
    {"Victreebel", "Lum Berry", "Modest", 0, {"Solar Beam", "Sludge Bomb", "Weather Ball", "Protect"}, kSpa, 0},
  }},
  // ---- Challenge 6: two Megas each ---------------------------------------------------------------------------------
  {"O61", {  // dragons of legend: Mega Latios and Mega Altaria, Dialga, Palkia, Giratina, Zygarde
    {"Latios", "Latiosite", "Timid", 0, {"Draco Meteor", "Psychic", "Surf", "Protect"}, kSpa, kKey},
    {"Altaria", "Altarianite", "Modest", 0, {"Hyper Voice", "Fire Blast", "Roost", "Protect"}, kBulkSpa, kKey},
    {"Dialga", "Life Orb", "Modest", 0, {"Draco Meteor", "Flash Cannon", "Earth Power", "Protect"}, kSpa, 0},
    {"Palkia", "Choice Specs", "Timid", 0, {"Spacial Rend", "Hydro Pump", "Thunderbolt", "Surf"}, kSpa, 0},
    {"Giratina", "Leftovers", "Bold", 0, {"Shadow Ball", "Dragon Pulse", "Will-O-Wisp", "Protect"}, kSpecWall, 0},
    {"Zygarde", "Weakness Policy", "Adamant", 0, {"Thousand Arrows", "Land's Wrath", "Stone Edge", "Protect"}, kBulkAtk, 0},
  }},
  {"O62", {  // fire and grass: Mega Camerupt and Mega Medicham
    {"Camerupt", "Cameruptite", "Modest", 0, {"Eruption", "Earth Power", "Heat Wave", "Protect"}, kBulkSpa, kKey},
    {"Medicham", "Medichamite", "Jolly", 0, {"Hi Jump Kick", "Zen Headbutt", "Bullet Punch", "Fake Out"}, kAtk, kKey},
    {"Entei", "Charcoal", "Adamant", 0, {"Sacred Fire", "Extreme Speed", "Stone Edge", "Protect"}, kAtk, 0},
    {"Volcanion", "Choice Specs", "Modest", 0, {"Steam Eruption", "Heat Wave", "Earth Power", "Sludge Bomb"}, kSpa, 0},
    {"Virizion", "Life Orb", "Jolly", 0, {"Leaf Blade", "Sacred Sword", "Stone Edge", "Protect"}, kAtk, 0},
    {"Blacephalon", "Focus Sash", "Timid", 0, {"Shadow Ball", "Fire Blast", "Psyshock", "Protect"}, kSpa, 0},
  }},
  {"O63", {  // water and ice: Mega Sharpedo and Mega Abomasnow
    {"Sharpedo", "Sharpedonite", "Adamant", 0, {"Liquidation", "Crunch", "Ice Fang", "Protect"}, kAtk, kKey},
    {"Abomasnow", "Abomasite", "Modest", 0, {"Blizzard", "Energy Ball", "Ice Shard", "Protect"}, kBulkSpa, kKey},
    {"Kyurem", "Life Orb", "Modest", 0, {"Glaciate", "Draco Meteor", "Earth Power", "Protect"}, kSpa, 0},
    {"Keldeo", "Choice Scarf", "Timid", 0, {"Secret Sword", "Hydro Pump", "Icy Wind", "Scald"}, kSpa, 0},
    {"Manaphy", "Leftovers", "Modest", 0, {"Tail Glow", "Scald", "Ice Beam", "Protect"}, kBulkSpa, 0},
    {"Froslass", "Focus Sash", "Timid", 0, {"Icy Wind", "Shadow Ball", "Will-O-Wisp", "Protect"}, kSpa, 0},
  }},
  {"O64", {  // Mega Gallade and Mega Diancie
    {"Gallade", "Galladite", "Jolly", 0, {"Close Combat", "Zen Headbutt", "Ice Punch", "Protect"}, kAtk, kKey},
    {"Diancie", "Diancite", "Hasty", 0, {"Diamond Storm", "Moonblast", "Earth Power", "Protect"}, kMixed, kKey},
    {"Mienshao", "Life Orb", "Jolly", 1, {"Fake Out", "Hi Jump Kick", "U-turn", "Protect"}, kAtk, 0},
    {"Nihilego", "Choice Specs", "Timid", 0, {"Power Gem", "Sludge Bomb", "Thunderbolt", "Dazzling Gleam"}, kSpa, 0},
    {"Xurkitree", "Expert Belt", "Modest", 0, {"Thunderbolt", "Energy Ball", "Dazzling Gleam", "Protect"}, kSpa, 0},
    {"Guzzlord", "Leftovers", "Brave", 0, {"Crunch", "Heavy Slam", "Dragon Tail", "Protect"}, kBulkAtk, 0},
  }},
  // ---- Challenge 7: legends ----------------------------------------------------------------------------------------
  {"O71", {  // Primal Groudon and Mega Heracross in the sun
    {"Groudon", "Red Orb", "Adamant", 0, {"Precipice Blades", "Fire Punch", "Rock Slide", "Protect"}, kBulkAtk, kKey},
    {"Heracross", "Heracronite", "Jolly", 0, {"Rock Blast", "Pin Missile", "Close Combat", "Protect"}, kAtk, kKey},
    {"Solgaleo", "Weakness Policy", "Adamant", 0, {"Sunsteel Strike", "Flare Blitz", "Zen Headbutt", "Protect"}, kBulkAtk, 0},
    {"Lunala", "Life Orb", "Timid", 0, {"Moongeist Beam", "Psyshock", "Moonblast", "Protect"}, kSpa, 0},
    {"Incineroar", "Sitrus Berry", "Adamant", 0, {"Fake Out", "Flare Blitz", "Darkest Lariat", "Protect"}, kBulkAtk, 0},
    {"Darkrai", "Focus Sash", "Timid", 0, {"Dark Pulse", "Sludge Bomb", "Dark Void", "Protect"}, kSpa, 0},
  }},
  {"O72", {  // Xerneas and Yveltal, Mega Absol
    {"Xerneas", "Pixie Plate", "Modest", 0, {"Moonblast", "Dazzling Gleam", "Focus Blast", "Protect"}, kSpa, kKey},
    {"Yveltal", "Dread Plate", "Modest", 0, {"Dark Pulse", "Oblivion Wing", "Tailwind", "Protect"}, kSpa, kKey},
    {"Absol", "Absolite", "Jolly", 0, {"Sucker Punch", "Night Slash", "Play Rough", "Protect"}, kAtk, kKey},
    {"Tapu Lele", "Life Orb", "Modest", 0, {"Psychic", "Moonblast", "Focus Blast", "Protect"}, kSpa, 0},
    {"Thundurus", "Magnet", "Timid", 0, {"Thunderbolt", "Thunder Wave", "Dark Pulse", "Protect"}, kSpa, 0},
    {"Kyurem (Black)", "Choice Band", "Adamant", 0, {"Fusion Bolt", "Dragon Claw", "Icicle Spear", "Stone Edge"}, kAtk, 0},
  }},
  {"O73", {  // Mega Mewtwo X, Necrozma and Mega Gyarados
    {"Mewtwo", "Mewtwonite X", "Jolly", 0, {"Zen Headbutt", "Drain Punch", "Ice Punch", "Protect"}, kAtk, kKey},
    {"Necrozma (Dusk Mane)", "Life Orb", "Adamant", 0, {"Sunsteel Strike", "Photon Geyser", "Earthquake", "Protect"}, kBulkAtk, kKey},
    {"Gyarados", "Gyaradosite", "Adamant", 0, {"Waterfall", "Crunch", "Ice Fang", "Protect"}, kBulkAtk, 0},
    {"Volcarona", "Silver Powder", "Modest", 0, {"Quiver Dance", "Heat Wave", "Bug Buzz", "Protect"}, kSpa, 0},
    {"Tapu Koko", "Choice Specs", "Timid", 0, {"Thunderbolt", "Dazzling Gleam", "Volt Switch", "Discharge"}, kSpa, 0},
    {"Celesteela", "Leftovers", "Quiet", 0, {"Heavy Slam", "Flamethrower", "Leech Seed", "Protect"}, kMixed, 0},
  }},
  {"O74", {  // the last battle: Mega Mewtwo Y, Mega Rayquaza (Dragon Ascent) and Primal Kyogre
    {"Mewtwo", "Mewtwonite Y", "Timid", 0, {"Psystrike", "Ice Beam", "Aura Sphere", "Protect"}, kSpa, kKey},
    {"Rayquaza", "Life Orb", "Jolly", 0, {"Dragon Ascent", "Extreme Speed", "Dragon Claw", "Protect"}, kAtk, kKey},
    {"Kyogre", "Blue Orb", "Modest", 0, {"Origin Pulse", "Water Spout", "Ice Beam", "Protect"}, kSpa, kKey},
    {"Arceus", "Pixie Plate", "Timid", 0, {"Judgment", "Earth Power", "Recover", "Protect"}, kSpa, 0},
    {"Marshadow", "Life Orb", "Jolly", 0, {"Spectral Thief", "Close Combat", "Shadow Sneak", "Protect"}, kAtk, 0},
    {"Kartana", "Choice Scarf", "Jolly", 0, {"Leaf Blade", "Sacred Sword", "Smart Strike", "Night Slash"}, kAtk, 0},
  }},
};
// clang-format on
