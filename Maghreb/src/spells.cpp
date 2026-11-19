// Spells.cpp
#include "panels/spells.hpp"

const SpellInfo& SpellRegistry::get(SpellId id)
{
    static const SpellInfo kUnknown{};   // валидный "пустой" спелл

    static const SpellInfo kCatalog[] = {
        { SpellId::Firebolt,   "Огненная стрела",  "res/spell/iconlarge/firebolt.png",   3 },
        { SpellId::HolyBolt,   "Священный удар",   "res/spell/iconlarge/holy_bolt.png",   3 },
        { SpellId::Healing,    "Исцеление",   "res/spell/iconlarge/healing.png", 8 },
    };

    for (const auto& spell : kCatalog)
        if (spell.id == id)
            return spell;

    return kUnknown;
}
