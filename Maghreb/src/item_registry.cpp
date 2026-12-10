#include "registry/item_registry.hpp"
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

// === FIX === Безопасный разбор JSON-колонки.
// ВАЖНО: всегда возвращаем ПУСТОЙ ОБЪЕКТ (json::object()), а не json() —
// json() конструирует null, а .value(key, def) на null бросает type_error.302.
static json safeParse(const std::string& raw, const char* blockName, const std::string& id) {
    if (raw.empty())
        return json::object();   // пустая колонка — норма, а не ошибка

    json parsed;
    try {
        parsed = json::parse(raw);
    }
    catch (const json::exception& e) {
        std::cerr << "JSON Parse Error (" << blockName << ") for item '"
            << id << "': " << e.what() << "\n";
        return json::object();
    }

    if (!parsed.is_object()) {
        // например, голое число "26" в requirements — это битые данные, а не объект
        std::cerr << "JSON Type Error (" << blockName << ") for item '"
            << id << "': not an object\n";
        return json::object();
    }

    return parsed;
}

void ItemRegistry::loadFromCSV(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "ERROR: Cannot open CSV file: " << filename << "\n";
        return;
    }

    // === FIX === видим, какой файл реально загружается
    std::cerr << "[REG] loading CSV from: " << filename << "\n";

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
        if (cols.size() < 15) {
            std::cerr << "WARN: Skipping malformed line (cols: " << cols.size() << ")\n";
            continue;
        }

        // === FIX === строки-разделители из одних запятых уходят мимо реестра
        if (cols[0].empty() || cols[1].empty()) {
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

        item->flip_sound_path = cols[6];
        item->inv_sound_path = cols[7];

        // --- ПАРСИНГ JSON-БЛОКОВ ---
        // === FIX === разбор через safeParse, присвоения — безусловно вне try:
        // safeParse всегда возвращает валидный объект, поэтому .value() безопасен.

        // Анимация (JSON)
        item->animation = safeParse(StringUtils::trimAndClean(cols[5]), "Animation", item->id);

        // 1. Stats
        item->stats = safeParse(StringUtils::trimAndClean(cols[8]), "Stats", item->id);

        const json& j = item->stats;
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

        // 2. Requirements
        item->requirements = safeParse(StringUtils::trimAndClean(cols[9]), "Requirements", item->id);

        const json& req = item->requirements;
        item->need_str = req.value("need_str", 0);
        item->need_dex = req.value("need_dex", 0);
        item->need_magic = req.value("need_magic", 0);

        // 3. Effects
        item->effects = safeParse(StringUtils::trimAndClean(cols[10]), "Effects", item->id);

        const json& eff = item->effects;
        // Восстановление
        item->rest_health = eff.value("rest_health", 0);
        item->rest_mana = eff.value("rest_mana", 0);
        // Бонусы
        item->incr_health = eff.value("incr_health", 0);
        item->incr_strength = eff.value("incr_strength", 0);
        item->incr_dext = eff.value("incr_dext", 0);
        item->incr_magic = eff.value("incr_magic", 0);
        item->incr_vitality = eff.value("incr_vitality", 0);
        item->incr_illumRadius = eff.value("incr_illumRadius", 0);
        // Сопротивления
        item->reduses_damage = eff.value("reduses_damage", 0);
        item->resist_magic = eff.value("resist_magic", 0);
        item->resist_fire = eff.value("resist_fire", 0);
        item->resist_cold = eff.value("resist_cold", 0);
        item->resist_lighting = eff.value("resist_lighting", 0);
        item->illum_radius = eff.value("illum_radius", 0);

        // 4. Hitbox World
        item->solid_area_world = safeParse(StringUtils::trimAndClean(cols[11]), "Hitbox World", item->id);

        // 5. Hitbox Inv
        item->solid_area_inv = safeParse(StringUtils::trimAndClean(cols[12]), "Hitbox Inv", item->id);

        // 6. Economy
        item->economy = safeParse(StringUtils::trimAndClean(cols[13]), "Economy", item->id);

        const json& eco = item->economy;
        item->price = eco.value("price", 0);
        item->group = eco.value("group", 0);
        item->level = eco.value("level", 1);

        // 7. Flags
        item->flags = safeParse(StringUtils::trimAndClean(cols[14]), "Flags", item->id);

        const json& flg = item->flags;
        item->two_handed = flg.value("two_handed", false);

        // === FIX === лог: что пришло из CSV и что осело в поля
        /*std::cerr << "[REG] id='" << item->id << "'"
            << " raw_stats='" << cols[7] << "'"
            << " -> w=" << item->width
            << " h=" << item->height
            << " cells=" << item->needed_cells << "\n";*/

        // === FIX === предмет без размеров — сразу видно при старте
        if (item->needed_cells == 0) {
            std::cerr << "[REG] WARNING: item '" << item->id << "' has needed_cells == 0\n";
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
