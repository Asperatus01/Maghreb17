#include "panels/spells.hpp"

const SpellInfo& SpellRegistry::get(SpellId id)
{
    static const SpellInfo kUnknown{};   // валидный "пустой" спелл

    static const SpellInfo kCatalog[] = {
        { SpellId::Firebolt, "Огненная стрела",
          "Стрела\nживого огня",
          "res/spell/small/firebolt.png",
          "res/spell/selected/firebolt.png",
          "res/spell/iconlarge/firebolt.png", 3 },
        { SpellId::HolyBolt, "Священный удар",
          "Луч\nнебесного света",
          "res/spell/small/holy_bolt.png",
          "res/spell/selected/holy_bolt.png",
          "res/spell/iconlarge/holy_bolt.png", 3 },
        { SpellId::Healing, "Исцеление",
          "Восстанавливает\nздоровье",
          "res/spell/small/healing.png",
          "res/spell/selected/healing.png",
          "res/spell/iconlarge/healing.png", 8 },
    };

    for (const auto& spell : kCatalog)
        if (spell.id == id)
            return spell;

    return kUnknown;
}
