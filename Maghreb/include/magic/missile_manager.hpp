#pragma once
#include <functional>
#include <vector>
#include <SFML/Graphics.hpp>
#include "panels/spells.hpp"
#include "panels/missiles.hpp"
#include "magic/missile.hpp"

class Player;

namespace {
	sf::Vector2f normalized(const sf::Vector2f& v) {
		const float len = std::sqrt(v.x * v.x + v.y * v.y);
		return len > 0.0001f ? v / len : sf::Vector2f(0.f, 0.f);
	}

	// Радиус поиска следующей цели цепной молнии, ~5 клеток
	constexpr float kChainRadius = 160.f;

	// Стрельба дракона (guarding)
	constexpr float kPi = 3.14159265f;
	constexpr float kGuardAimRange = 640.f;               // дракон не видит дальше этого
	constexpr float kGuardFireDrift = 8.f * kPi / 180.f;  // разброс плевка в пустоту
	constexpr float kGuardDuration = 10.f;   // сек: время жизни дракона, как у Guardian в Diablo
	constexpr float kGuardSector = 120.f * kPi / 180.f;   // сектор обзора одной головы
	constexpr float kGuardMuzzleOffset = 40.f;   // вылет болта: 2 клетки от центра дракона




}


class MissileManager {
public:
	// --- m_missiles ---
	// Полная замена списка снарядов: используется при загрузке состояния,
	// отладочных сценариях и тестах
	void setMissiles(std::vector<Missile> missiles) { m_missiles = std::move(missiles); }

	// Прямой доступ к списку: перебор в update столкновений, отладочный вывод,
	// сериализация. Неконстантная версия — чтобы внешний код мог удалять
	// умершие снаряды, если такая логика появится вне менеджера
	std::vector<Missile>& getMissiles() { return m_missiles; }
	const std::vector<Missile>& getMissiles() const { return m_missiles; }

	// --- m_targets ---
	// Список живых целей: монстры (и при необходимости игрок)
	void setTargets(std::vector<ICombatTarget*>* targets) { m_targets = targets; }
	std::vector<ICombatTarget*>* getTargets() { return m_targets; }
	const std::vector<ICombatTarget*>* getTargets() const { return m_targets; }


	// Звук: колбэк отдраивает воспроизведение res/sound/misc/<имя>.wav.
	// TODO: подключить к вашему аудио-движку
	void setSoundPlayer(std::function<void(const std::string&)> f) { m_playSound = std::move(f); }

	void update(float dt);
	void draw(sf::RenderTarget& target, bool debug) const;
	void clear() { m_missiles.clear(); }


	// Каст: спавнит снаряды заклинания, играет звук. Ману списывает вызывающий
	void castSpell(const SpellInfo& spell, const sf::Vector2f& from,
		const sf::Vector2f& to, int slvl, int clvl);
	void castSpellAt(Player* player, const sf::Vector2f& worldPos);
	// Игрок не в общем списке целей: снаряды не должны по нему бить,
	// а портал должен его видеть
	void setPlayer(ICombatTarget* player) { m_player = player; }



	// Атака оружием: стрела из missiles.csv (id Arrows)
	void shootArrow(Player* player, const sf::Vector2f& to, int dmgMin, int dmgMax);

private:
	void spawnProjectile(const MissileInfo& m, const sf::Vector2f& from, const sf::Vector2f& dir, int dmgMin, int dmgMax, float speed, float range);
	void spawnEffect(const MissileInfo& m, int gfxPart, const sf::Vector2f& pos,
		const sf::Vector2f& dir, int dmgMin = 0, int dmgMax = 0, float lifeTime = 0.f);
	void spawnWall(const MissileInfo& info, const sf::Vector2f& center);
	void spawnPortal(const MissileInfo& m, const sf::Vector2f& center);
	// Заготовка снаряда с совмещением зон: центр зоны — в точке вылета
	Missile makeProjectile(const MissileInfo& m, const sf::Vector2f& from,
		const sf::Vector2f& dir, int dmgMin, int dmgMax, float speed, float range);
	// Guard: один залп дракона в три стороны
	void guardFire(const Missile& dragon, const std::vector<ICombatTarget*>& targets,
		std::vector<Missile>& out);


	int rollDamage(int min, int max) const;
	void playSound(const std::string& name);

	std::vector<Missile> m_missiles;
	std::vector<ICombatTarget*>* m_targets = nullptr;
	std::function<void(const std::string&)> m_playSound;

	ICombatTarget* m_player = nullptr;
};

