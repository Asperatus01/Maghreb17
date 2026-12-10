#include "magic/spell_manager.hpp"
#include "magic/missile_manager.hpp"
#include "entities/player.hpp"
#include <iostream>

bool SpellManager::castAt(Player* player, const sf::Vector2f& worldPos) {
	if (!player || !m_missiles) return false;

	const SpellInfo& spell = SpellRegistry::get(player->getCurrentSpell());
	if (!spell.isValid()) {
		std::cerr << "[CAST] unknown spell: " << player->getCurrentSpell() << "\n";
		return false;
	}
	// Кулдаун: заклинание ещё перезаряжается — отказ          ← НОВОЕ
	auto it = m_cooldowns.find(spell.idName);                  // ← НОВОЕ
	if (it != m_cooldowns.end() && it->second > 0.f) return false;   // ← НОВОЕ

	// Мана: пока платим только manaCost.
	// TODO: manaMultiplier/minMana — когда появится формула стоимости
	if (player->getStats().m_mana < spell.manaCost) {
		std::cerr << "[CAST] not enough mana for " << spell.idName << "\n";
		return false;
	}
	player->spendMana(spell.manaCost);

	// Точка вылета — центр спрайта игрока; для нетаргетных заклинаний — сам игрок
	const sf::FloatRect pb = player->getBounds();
	const sf::Vector2f origin(pb.left + pb.width / 2.f, pb.top + pb.height / 2.f);
	const sf::Vector2f target = spell.flags.targeted ? worldPos : origin;

	const int slvl = player->getSpellLevel(spell.id);
	const int clvl = player->getStats().m_level;

	if (spell.missiles.empty())
		return castBare(spell, player, origin, target, slvl, clvl);

	// Каст прошёл — заводим таймер заново. Сорванный по мане каст
	// кулдаун не перезапускает                                   ← НОВОЕ
	if (spell.cooldown > 0.f) m_cooldowns[spell.idName] = spell.cooldown;   // ← НОВОЕ

	return castWithMissiles(spell, origin, target, slvl, clvl);
}

// Со снарядами: вся спавн-механика в MissileManager, здесь только решение
bool SpellManager::castWithMissiles(const SpellInfo& spell,
	const sf::Vector2f& origin, const sf::Vector2f& target,
	int slvl, int clvl)
{
	m_missiles->castSpell(spell, origin, target, slvl, clvl);
	return true;
}

// Без снарядов: звук каста играет менеджер заклинаний,
// дальше по имени — своя полка у каждого особого заклинания
bool SpellManager::castBare(const SpellInfo& spell, Player* player,
	const sf::Vector2f& origin, const sf::Vector2f& target,
	int slvl, int clvl)
{
	if (spell.idName == "Search") { castSearch(spell, player, slvl, clvl);        return true; }
	if (spell.idName == "Healing") { castHealing(spell, player, slvl, clvl);       return true; }
	if (spell.idName == "Identify") { castIdentify(spell, player, slvl, clvl);      return true; }
	if (spell.idName == "Reflect") { castReflect(spell, player, slvl, clvl);       return true; }
	if (spell.idName == "Berserk") { castBerserk(spell, player, slvl, clvl);       return true; }
	if (spell.idName == "ItemRepair") { castItemRepair(spell, player, slvl, clvl);    return true; }
	if (spell.idName == "StaffRecharge") { castStaffRecharge(spell, player, slvl, clvl); return true; }
	if (spell.idName == "Golem") { castGolem(spell, player, slvl, clvl);         return true; }

	// Неизвестное без снарядов: прежнее поведение — только звук
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	return true;
}

void SpellManager::update(float dt) {
	for (auto& [name, rest] : m_cooldowns) {
		rest -= dt;
		if (rest < 0.f) rest = 0.f;
	}
}


// --- Полки: пока пустые, с честными заглушками ---

void SpellManager::castSearch(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: подсветка предметов на полу (радиус/длительность — по slvl)
}

void SpellManager::castHealing(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: лечение по формуле от slvl/clvl, когда в игре появится урон игроку
}

void SpellManager::castIdentify(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: раскрытие предмета в инвентаре
}

void SpellManager::castReflect(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: аура-щит, поглощающая часть урона
}

void SpellManager::castBerserk(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: бафф урона/скорости на время
}

void SpellManager::castItemRepair(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: починка выбранного предмета инвентаря
}

void SpellManager::castStaffRecharge(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: перезарядка посоха
}

void SpellManager::castGolem(const SpellInfo& spell, Player* player, int slvl, int clvl) {
	if (m_playSound && !spell.castSound.empty()) m_playSound(spell.castSound);
	// TODO: спавн Голема как сущности — когда появятся союзные монстры
}
