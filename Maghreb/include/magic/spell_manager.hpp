#pragma once
#include <functional>
#include <unordered_map>
#include <SFML/Graphics.hpp>
#include "registry/spell_registry.hpp"

class Player;
class MissileManager;

// Интеллект каста: выбор заклинания, проверка и списание маны,
// маршрутизация «со снарядом / без снаряда».
// Спавн снарядов делегирует MissileManager — тот про ману и игрока не знает
class SpellManager {
public:
	using SoundFn = std::function<void(const std::string&)>;

	void setMissileManager(MissileManager* mm) { m_missiles = mm; }
	// Свой плеер звука: заклинания без снарядов (Search и прочие)
	// кастуют сами, менеджеру снарядов стучаться им не к чему
	void setSoundPlayer(SoundFn fn) { m_playSound = std::move(fn); }

	// Единая точка входа: валидация и списание маны, затем маршрутизация.
	// false — заклинание неизвестно или маны не хватило (заготовка под UI-отказ)
	bool castAt(Player* player, const sf::Vector2f& worldPos);

	// Тик перезарядки: игра вызывает каждый кадр
	void update(float dt);


private:
	// Маршрутизация: заклинание со снарядами / без снарядов
	bool castWithMissiles(const SpellInfo& spell, const sf::Vector2f& origin,
		const sf::Vector2f& target, int slvl, int clvl);
	bool castBare(const SpellInfo& spell, Player* player,
		const sf::Vector2f& origin, const sf::Vector2f& target,
		int slvl, int clvl);

	// Полка = заклинание без снаряда. Пока каждая играет только звук каста,
	// эффекты дописываем по мере наполнения таблиц
	void castSearch(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castHealing(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castIdentify(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castReflect(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castBerserk(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castItemRepair(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castStaffRecharge(const SpellInfo& spell, Player* player, int slvl, int clvl);
	void castGolem(const SpellInfo& spell, Player* player, int slvl, int clvl);

	MissileManager* m_missiles = nullptr;
	std::unordered_map<std::string, float> m_cooldowns;   // заклинание → остаток секунд
	SoundFn m_playSound;
};
