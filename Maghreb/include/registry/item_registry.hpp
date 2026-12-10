#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include "nlohmann/json.hpp"
#include "utils/string_utils.hpp"
#include <SFML/Graphics.hpp>

using json = nlohmann::json;

struct Item {
    // --- Существующие поля (оставляем как есть) ---
    std::string id;
    std::string type;
    std::wstring name;
    std::wstring description;

    // Статы  
    int dam_min = 0;
    int dam_max = 0;
    int def_min = 0;
    int def_max = 0;
    int def_value = 0;
    int attack_speed = 0;
    int use_cost = 0;
    int knock_back_power = 0;
    int durability = 0;
    int width = 0;
    int height = 0;
    int needed_cells = 0;

     // Требования
     int need_str = 0;
     int need_dex = 0;
     int need_magic = 0;

     /// Эффекты зелий и предметов: восстановления, бонусы и сопротивления
     // Восстановление
     int rest_health = 0;
     int rest_mana = 0;
     // Бонусы
     int incr_health = 0;
     int incr_strength = 0;
     int incr_dext = 0;
     int incr_magic = 0;
     int incr_vitality = 0;
     int incr_illumRadius = 0;
      //Сопротивления 
     int reduses_damage = 0;
     int resist_magic = 0;
     int resist_fire = 0;
     int resist_cold = 0;
     int resist_lighting = 0;
     int illum_radius = 0;

     // Сплошные зоны в мире и в инвентаре
 /*    sf::FloatRect solid_area_world{};
     sf::FloatRect solid_area_world{};*/

     // Экономика
     int price = 0;
     int group = 0;
     int level = 0;

     // Флаги
     bool two_handed = false;

   
    // Путь к аудиофайлу и текстуре в инвентаре
    std::string flip_sound_path;
    std::string inv_sound_path;
    std::string inv_texture;

    json animation;             // { "anim_name": "bow", "path": "res/items/bow.png",..... "is_loop": false }
    json stats;                 // {"dam_min":..., "attack_speed":...}
    json requirements;          // {"need_str":..., "need_magic":...}
    json effects;               // {"rest_health":..., "resist_fire":...}
    json solid_area_world;      // {"left":..., "width":...} (раньше solid_area_world)
    json solid_area_inv;        // {"left":..., "width":...} (раньше solid_area_inv)
    json economy;               // {"price":..., "group":..., "level":...}
    json flags;                 // {"two_handed":...}
};

class ItemRegistry {
public:
    static ItemRegistry& getInstance();
    void loadFromCSV(const std::string& filename);
    const Item* getByName(const std::string& name) const;
    bool isLoaded() const;

private:
    ItemRegistry() = default;
    static std::vector<std::string> splitCSVLine(const std::string& line);

    std::vector<std::unique_ptr<Item>> m_ownedItems;
    std::unordered_map<std::string, const Item*> m_itemsByName;
};

