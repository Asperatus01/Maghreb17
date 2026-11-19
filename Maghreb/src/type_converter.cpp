#include "utils/type_converter.hpp"

#include <unordered_map>
#include <iostream>

// Статическая карта: создается один раз при первом вызове и живет до конца программы.
static const std::unordered_map<std::string, EntityType>& getTypeMap() {
    static const std::unordered_map<std::string, EntityType> typeMap = {
        { "type_sword",   EntityType::type_sword},
        { "type_axe",   EntityType::type_axe },
        { "type_shield",   EntityType::type_shield },
        { "type_helmet",   EntityType::type_helmet },
        { "type_bow",   EntityType::type_bow },
        { "type_gold",   EntityType::type_gold },
        { "type_potion",   EntityType::type_potion },
        { "type_scroll",   EntityType::type_scroll },
        { "type_lightArmor",   EntityType::type_lightArmor },
        { "type_middleArmor",   EntityType::type_middleArmor },
        { "type_heavyArmor",   EntityType::type_heavyArmor },
        { "type_staff",   EntityType::type_staff },
        { "type_mace",   EntityType::type_mace },
        { "type_amulet",   EntityType::type_amulet },
        { "type_ring",   EntityType::type_ring },
        { "type_book",   EntityType::type_book },
    };
    return typeMap;
}

// Статическая карта: создается один раз при первом вызове и живет до конца программы.
static const std::unordered_map<std::string, PotionEffect>& getPotionEffect() {
    static const std::unordered_map<std::string, PotionEffect> effectMap = {
        { "Health",   PotionEffect::Health},
        { "Mana",   PotionEffect::Mana},
        { "Rebirth",   PotionEffect::Rebirth},
        { "FullHealth",   PotionEffect::FullHealth},
        { "FullMana",   PotionEffect::FullMana},
        { "FullRebirth",   PotionEffect::FullRebirth},
    };
    return effectMap;
}

// Реализация функции конвертации
EntityType stringToEntityType(const std::string& str) {
    const auto& map = getTypeMap();

    // Ищем строку в карте
    auto it = map.find(str);

    if (it != map.end()) {
        return it->second;
    }

    // Если строка не найдена (например, опечатка в CSV или новый тип)
    std::cerr << "WARNING: Unknown entity type '" << str << "'. Falling back to type_item.\n";
    return EntityType::type_unknown;
}

// Реализация функции конвертации
PotionEffect stringToPotionEffect(const std::string& str) {
    const auto& map = getPotionEffect();

    // Ищем строку в карте
    auto it = map.find(str);

    if (it != map.end()) {
        return it->second;
    }

    // Если строка не найдена (например, опечатка в CSV или новый тип)
    std::cerr << "WARNING: Unknown potion effect '" << str << "'. Falling back to EffectUnknown.\n";
    return PotionEffect::EffectUnknown;
}