#include "objects/item_entity.hpp"
#include "main/shared_context.hpp"
#include "main/asset_setter.hpp"
#include <iostream>

ItemEntity::ItemEntity(SharedContext& context, const Item* templateData)
    : Entity(context), m_animator(m_sprite), m_context(context)
{
    if (!templateData) {
        std::cerr << "CRITICAL: Null template data!\n";
        return;
    }

    m_templateData = templateData;  // <-- Сохраняем указатель

    // 1. Имя
    m_name = templateData->name;

    // 2. Тип (конвертация строки в enum)
    m_type = stringToEntityType(templateData->type);

    m_description = templateData->description;

    // 3. Статистика (копируем в ItemStats, если есть)
    auto* stats = getItemStats();
    if (stats) {
        // Боевые
        stats->m_minDamage = templateData->dam_min;
        stats->m_maxDamage = templateData->dam_max;
        stats->m_minDefense = templateData->def_min;
        stats->m_maxDefense = templateData->def_max;
        stats->m_defenseValue = templateData->def_value;
        stats->m_attackSpeed = templateData->attack_speed;
        stats->m_useCost = templateData->use_cost;
        stats->m_knockBackPower = templateData->knock_back_power;
        // Прочность
        stats->m_maxDurability = templateData->durability;
        // Габариты в инвентаре
        stats->m_width = templateData->width;
        stats->m_height = templateData->height;
        stats->m_neededCells = templateData->needed_cells;
        // Требования
        stats->m_needStrength = templateData->need_str;
        stats->m_needDexterity = templateData->need_dex;
        stats->m_needMagic = templateData->need_magic;
        // Восстановление
        stats->m_restoresHealth = templateData->rest_health;
        stats->m_restoresMana = templateData->rest_mana;
        // Бонусы
        stats->m_increaseHealth = templateData->incr_health;
        stats->m_increaseStrength = templateData->incr_strength;
        stats->m_increaseDexterity = templateData->incr_dext;
        stats->m_increaseMagic = templateData->incr_magic;
        stats->m_increaseVitality = templateData->incr_vitality;
        stats->m_increaseIllumRadius = templateData->incr_illumRadius;
        // Сопротивления
        stats->m_reducesDamage = templateData->reduses_damage;
        stats->m_resistMagic = templateData->resist_magic;
        stats->m_resistFire = templateData->resist_fire;
        stats->m_resistCold = templateData->resist_cold;
        stats->m_resistLighting = templateData->resist_lighting;
        stats->m_illuminationRadius = templateData->illum_radius;
        // Экономика
        stats->m_price = m_templateData->price;
        stats->m_group = m_templateData->group;
        stats->m_level = m_templateData->level;

    }

    // --- ВРЕМЕННЫЙ ЛОГ: проверить, что размеры доехали до конструктора ---
    std::cerr << "[ITEM] '" << templateData->id << "'"
        << " tpl: w=" << templateData->width
        << " h=" << templateData->height
        << " cells=" << templateData->needed_cells
        << " | stats: w=" << stats->m_width
        << " h=" << stats->m_height
        << " cells=" << stats->m_neededCells << "\n";
    // --- конец временного лога ---
    // --- Сплошная зона в мире: из JSON в sf::FloatRect ---
    const auto& areaJson = m_templateData->solid_area_world;

    if (!areaJson.is_null()) {
        const float left = areaJson.value("left", 0.f);
        const float top = areaJson.value("top", 0.f);
        const float width = areaJson.value("width", 0.f);
        const float height = areaJson.value("height", 0.f);

        m_solidAreaWorld = sf::FloatRect(left, top, width, height);

        std::cerr << "[ItemEntity] solid_area_world for '"
            << StringUtils::wstring_to_utf8(m_templateData->name) << "': ("
            << left << ", " << top << ", " << width << ", " << height << ")\n";
    }
    else {
        std::cerr << "[ItemEntity] WARNING: solid_area_world is null for '"
            << StringUtils::wstring_to_utf8(m_templateData->name) << "'\n";
    }

    // --- Сплошная зона в инвентаре: из JSON в sf::FloatRect ---
    const auto& invJson = m_templateData->solid_area_inv;
    if (!invJson.is_null()) {
        const float left = invJson.value("left", 0.f);
        const float top = invJson.value("top", 0.f);
        const float width = invJson.value("width", 0.f);
        const float height = invJson.value("height", 0.f);
        
        m_solidAreaInv = sf::FloatRect(left, top, width, height);

        std::cerr << "[ItemEntity] solid_area_inv for '"
            << StringUtils::wstring_to_utf8(m_templateData->name) << "': ("
            << left << ", " << top << ", " << width << ", " << height << ")\n";
      }
    else {
        std::cerr << "[ItemEntity] WARNING: solid_area_inv is null for '"
            << StringUtils::wstring_to_utf8(m_templateData->name) << "'\n";
    }

    // Пути
    m_flipSoundPath = templateData->flip_sound_path;
    m_invSoundPath = templateData->inv_sound_path;

    m_invTexturePath = templateData->inv_texture;

    // Загрузка текстуры инвентаря
    if (!m_invTexturePath.empty()) {
        if (m_invTexture.loadFromFile(m_invTexturePath)) {
            m_primarySprite.setTexture(m_invTexture);
        }
        else {
            std::cerr << "[ERROR] Failed to load inventory texture: " << m_invTexturePath << "\n";
        }
    }

    // Парсинг и загрузка анимации
    const auto& animJson = templateData->animation;

    if (!animJson.is_null()) {
        std::string animName = animJson.value("anim_name", "");
        std::string path = animJson.value("path", "");
        int cols = animJson.value("anim_cols", 1);
        float speed = animJson.value("anim_speed", 12.0f);
        bool loop = animJson.value("is_loop", false);

        std::cerr << "[ItemEntity] Parsed animation for '"
            << StringUtils::wstring_to_utf8(templateData->name)
            << "': anim_name='" << animName << "', path='" << path << "'\n";

        if (path.empty()) {
            std::cerr << "[ItemEntity] WARNING: Animation defined, but 'path' is empty. Skipping load.\n";
            // Не делаем return, чтобы код дальше мог работать без анимации
        }
        else {
            if (cols <= 0) {
                std::cerr << "[ItemEntity] ERROR: 'anim_cols' must be > 0. Fix JSON. Using 1.\n";
                cols = 1;
            }
            if (speed <= 0.0f) {
                std::cerr << "[ItemEntity] ERROR: 'anim_speed' must be > 0. Using 12.0f.\n";
                speed = 12.0f;
            }

            m_animator.loadItemAnimation(animName, path, cols, speed, loop);
            m_lastFrame = SpriteEffect::makeLastFrameSprite(path, cols);
        }
    }
    else {
        std::cerr << "[ItemEntity] No animation data for '"
            << StringUtils::wstring_to_utf8(templateData->name)
            << "'\n";
    }

    // Флаги, пока один
    m_twoHandedWeapon = templateData->two_handed;

    // Эффекты (обводка, красный цвет) — оставляем как у тебя, но с проверкой
    if (m_invTexture.getSize() != sf::Vector2u(0, 0)) {
        SpriteEffect::createStrokedSprite(m_strokeSprite, m_strokeTexture, m_lastFrame);
        SpriteEffect::createRedSprite(m_redSprite, m_redTexture, m_invTexture);
    }
}

ItemEntity::~ItemEntity() = default;

bool ItemEntity::contains(const sf::Vector2f& pos) const {
    const auto hitbox = getWorldCoordSolid();
    // Защита от некорректного прямоугольника (если спрайт не задан или зона нулевая)
    if (hitbox.width <= 0.f || hitbox.height <= 0.f) {
        return false;
    }
    std::cerr << "Я ПОПАЛ В ПРЕДМЕТ" << std::endl;
    std::cerr << "[HITBOX] SolidAreaDefault = {"
        << m_solidAreaWorldDefault.left << ", "
        << m_solidAreaWorldDefault.top << ", "
        << m_solidAreaWorldDefault.width << "x"
        << m_solidAreaWorldDefault.height << "}\n";

    std::cerr << "[HITBOX] m_solidAreaWorld (actual) = {"
        << hitbox.left << ", "
        << hitbox.top << ", "
        << hitbox.width << "x"
        << hitbox.height << "}\n";

    std::cerr << "[HITBOX] Mouse world pos = ("
        << pos.x << ", " << pos.y << ")\n";

    bool result = hitbox.contains(pos);
    std::cerr << "[HITBOX] Contains? " << (result ? "YES" : "NO") << "\n\n";
    return result;
}



void ItemEntity::update(sf::Time const dt) {
    // Обновляем анимацию — она сама управляет m_sprite
    m_animator.update(dt);

    // Физика (движение)
    m_position += m_velocity * dt.asSeconds();

    // Логика звука
    // Проверяем текущий кадр анимации. Если нумерация с 0, то 2 — это третий кадр.
    int currentFrame = m_animator.getCurrentFrame();
    if (currentFrame == 2 && !m_hasPlayedSound) {
        if (!m_context.m_soundPlayerPtr)
            return;
        const std::string& path = this->getFlipSoundPath();
        if (!path.empty())
            m_context.m_soundPlayerPtr->play(path);
        m_hasPlayedSound = true;
    }
    // Сброс флага при завершении анимации
    if (m_animator.getEndAnim()) {
        m_hasPlayedSound = false;
        m_velocity = { 0.f, 0.f };
    }
}

// Приводим анимацию к исходному состоянию
void ItemEntity::launch(const sf::Vector2f& velocity) {
    m_velocity = velocity;

    // Сбрасываем анимацию к началу — чтобы цикл проигрался с первого кадра
    m_animator.m_elapsedTime = 0.0f;
    m_animator.m_currentFrame = 0;
    m_animator.m_endAnim = false;
    m_hasPlayedSound = false;   // иначе звук за прошлый показ мог «сгореть»
}

void ItemEntity::draw(sf::RenderTarget& target) const {
    Entity::draw(target);
    sf::Sprite drawSprite = m_sprite;          // копия, чтобы не ломать оригинал
    drawSprite.setPosition(m_position);        // позиция из Entity
    target.draw(drawSprite);

    // Рисуем обводку, если нужно
    if (m_outline) {
        // Важно: Обводку тоже нужно сдвигать вместе с позицией
        sf::Sprite outlineSprite = m_strokeSprite;
        outlineSprite.setPosition(m_position);
        target.draw(outlineSprite);
    }
}

