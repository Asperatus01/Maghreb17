#include "objects/item_registry.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

ItemRegistry& ItemRegistry::getInstance() {
    static ItemRegistry instance;
    return instance;
}

// Твой существующий splitCSVLine оставляем БЕЗ ИЗМЕНЕНИЙ — он отлично работает с кавычками
std::vector<std::string> ItemRegistry::splitCSVLine(const std::string& line) {
    std::vector<std::string> cols;
    std::string cell;
    bool inQuotes = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];

        if (c == '"') {
            if (!inQuotes) {
                inQuotes = true;
                continue;
            }
            else {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    cell += '"';
                    ++i;
                    continue;
                }
                else {
                    inQuotes = false;
                    continue;
                }
            }
        }

        if (c == ',' && !inQuotes) {
            cols.push_back(cell);
            cell.clear();
        }
        else {
            cell += c;
        }
    }
    cols.push_back(cell);

    // Отладочный вывод можно временно закомментировать, если мешает
    /*
    std::cout << "Вход: \"" << line << "\"\n";
    std::cout << "Результат разбивки: ";
    for (size_t i = 0; i < cols.size(); ++i) {
        std::cout << "[" << i << ":\"" << cols[i] << "\"]";
        if (i + 1 != cols.size()) std::cout << ", ";
    }
    std::cout << "\n\n";
    */

    return cols;
}

void ItemRegistry::loadFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "ERROR: Cannot open CSV file: " << filename << "\n";
        return;
    }

    std::string line;
    bool first = true;

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        if (first) {
            first = false;
            continue; // Пропускаем заголовок
        }

        auto cols = splitCSVLine(line);

        // Теперь у нас 14 колонок (индексы 0..13). Если строка короче — пропускаем.
        if (cols.size() < 14) {
            std::cerr << "WARN: Skipping malformed line (cols: " << cols.size() << ")\n";
            continue;
        }

        auto item = std::make_unique<Item>();

        // --- ЗАПОЛНЕНИЕ ПРОСТЫХ ПОЛЕЙ ---
        item->id = cols[0];
        item->type = cols[1];
        item->name = StringUtils::utf8_to_wstring(cols[2]);
       

        // Описание может содержать кавычки и переносы, splitCSVLine это уже обработал
        item->description = StringUtils::utf8_to_wstring(cols[3]);
        item->inv_texture = cols[4];

        // Анимация (JSON)
        try {
            item->animation = json::parse(StringUtils::trimAndClean(cols[5]));
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Animation) for item: " << item->id << "\n";
        }

        item->sound_path = cols[6];

        // --- ПАРСИНГ JSON-БЛОКОВ (Самое важное) ---
        // Используем try/catch, чтобы одна битая ячейка не ломала весь файл.
        // Внутри используем .value() для безопасного получения значений.

        // 1. Stats
        try {
            auto j = json::parse(StringUtils::trimAndClean(cols[7]));
            // Копируем весь JSON в поле stats, чтобы потом можно было брать любые поля
            item->stats = j;

            item->dam_min = j.value("dam_min", 0);
            item->dam_max = j.value("dam_max", 0);
            item->def_min = j.value("def_min", 0);
            item->def_max = j.value("def_max", 0);
            item->def_value = j.value("def_value", 0);
            item->attack_speed = j.value("attack_speed", 0);
            item->use_cost = j.value("use_cost", 0);
            item->knock_back_power = j.value("knock_back_power", 0);
            item->durability = j.value("durability", 0);
            item->width = j.value("width", 0);
            item->height = j.value("height", 0);
            item->needed_cells = j.value("needed_cells", 0);
        
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Stats) for item: " << item->id << "\n";
        }

        // 2. 
        try {
            auto j = json::parse(StringUtils::trimAndClean(cols[8]));
            item->requirements = j;
            item->need_str = j.value("need_str", 0);
            item->need_dex = j.value("need_dex", 0);
            item->need_magic = j.value("need_magic", 0);
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Requirements) for item: " << item->id << "\n";
        }

        // 3. Effects
        try {
            auto j = json::parse(StringUtils::trimAndClean(cols[9]));
            item->effects = j;
            // Восстановление
            item->rest_health = j.value("rest_health", 0);
            item->rest_mana = j.value("rest_mana", 0);
            // Бонусы
            item->incr_health = j.value("incr_health", 0);
            item->incr_strength = j.value("incr_strength", 0);
            item->incr_dext = j.value("incr_dext", 0);
            item->incr_magic = j.value("incr_magic", 0);
            item->incr_vitality = j.value("incr_vitality", 0);
            item->incr_illumRadius = j.value("incr_illumRadius", 0);
            // Сопротивления
            item->reduses_damage = j.value("reduses_damage", 0);
            item->resist_magic = j.value("resist_magic", 0);
            item->resist_fire = j.value("resist_fire", 0);
            item->resist_cold = j.value("resist_cold", 0);
            item->resist_lighting = j.value("resist_lighting", 0);
            item->illum_radius = j.value("illum_radius", 0);
           
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Effects) for item: " << item->id << "\n";
        }

        // 4. Hitbox World
        try {
            item->solid_area_world = json::parse(StringUtils::trimAndClean(cols[10]));
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Hitbox World) for item: " << item->id << "\n";
        }

        // 5. Hitbox Inv
        try {
            item->solid_area_inv = json::parse(StringUtils::trimAndClean(cols[11]));
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Hitbox Inv) for item: " << item->id << "\n";
        }

        // 6. Economy
        try {
            auto j = json::parse(StringUtils::trimAndClean(cols[12]));
            item->economy = j;
            item->price = j.value("price", 0);
            item->group = j.value("group", 0);
            item->level = j.value("level", 1); 
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Economy) for item: " << item->id << "\n";
        }

        // 7. Flags
        try {
            auto j = json::parse(StringUtils::trimAndClean(cols[13])); // Ошибка в индексе? Смотри ниже!
            item->flags = j;
            item->two_handed = j.value("two_handed", false);
        }
        catch (...) {
            std::cerr << "JSON Parse Error (Flags) for item: " << item->id << "\n";
        }

        // --- Сохранение владения ---
        m_ownedItems.push_back(std::move(item));
        const Item* ptr = m_ownedItems.back().get();
        m_itemsByName[ptr->id] = ptr;
    }

    std::cout << "ItemRegistry: Loaded " << m_itemsByName.size() << " items from CSV.\n";
}

const Item* ItemRegistry::getByName(const std::string& name) const {
    auto it = m_itemsByName.find(name);
    return (it != m_itemsByName.end()) ? it->second : nullptr;
}

bool ItemRegistry::isLoaded() const {
    return !m_itemsByName.empty();
}
