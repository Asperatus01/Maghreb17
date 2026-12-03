#pragma once

#include <string>

// Идентификаторы заклинаний. Пока — только список; наполним при работе над магией.
enum class SpellId : int {
    None = 0,
    Apocalypse,
    ChainLightning,
    ChargedBolt,
    FireWall,
    Fireball,
    Firebolt,
    FlameWave,
    Flash,
    Golem,
    Guardian,
    Healing,
    HolyBolt,
    Inferno,
    Lightning,
    ManaShield,
    Nova,
    Phasing
};

// Описание заклинания: данные, по которым оно отображается и кастуется.
struct SpellInfo {
    SpellId     id = SpellId::None;
    std::string name;                 // отображаемое имя
    std::string description;          // справка в панели, переносы строк через \n
    std::string smallIconPath;        // иконка в списке панели
    std::string selectedIconPath;     // иконка с жёлтой рамкой (выбранная)
    std::string largeIconPath;        // иконка для контрольной панели
    int         manaCost = 0;
};

// Реестр заклинаний. Пока — заглушка с константным каталогом;
// позже сюда добавится loadFromCSV по образцу реестра предметов.
class SpellRegistry {
public:
    static const SpellInfo& get(SpellId id);
};
