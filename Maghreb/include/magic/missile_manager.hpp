#pragma once
#include <functional>
#include <vector>
#include <SFML/Graphics.hpp>
#include "registry/spell_registry.hpp"
#include "registry/missile_registry.hpp"
#include "magic/missile.hpp"

class Player;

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
	// Разрез update(): такт по шагам
	void updateAll(float dt, const std::vector<ICombatTarget*>& targets);   // полёт/урон/анимация каждого снаряда
	void checkPortals();                                                    // портал: игрок вошёл — закрыть
	void fireGuards(const std::vector<ICombatTarget*>& targets,
		std::vector<Missile>& out);                                         // залпы драконов
	void resolveDeaths(const std::vector<ICombatTarget*>& targets,
		std::vector<Missile>& out);                                         // умершие: цепочка или взрыв
	void resolveChain(const Missile& bolt,
		const std::vector<ICombatTarget*>& targets, std::vector<Missile>& out);
	void resolveExplosion(const Missile& m,
		const std::vector<ICombatTarget*>& targets, std::vector<Missile>& out);
	void commitSpawned(std::vector<Missile>& spawned);                      // новорождённые — в общий список
	void reap();                                                            // подчистка мёртвых



	int rollDamage(int min, int max) const;
	void playSound(const std::string& name);

	std::vector<Missile> m_missiles;
	std::vector<ICombatTarget*>* m_targets = nullptr;
	std::function<void(const std::string&)> m_playSound;

	ICombatTarget* m_player = nullptr;
};

