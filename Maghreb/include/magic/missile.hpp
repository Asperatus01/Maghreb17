#pragma once
#include <functional>
#include <SFML/Graphics.hpp>
#include "registry/missile_registry.hpp"

// Радиус поражения всех взрывов: 4 клетки = 128 пикселей.
// Читают и менеджер (урон AoE), и снаряд (отладочный круг)
inline constexpr float kExplosionRadius = 128.f;


// Всё, что может получить урон от снаряда. Монстры и игрок реализуют это
struct ICombatTarget {
	virtual ~ICombatTarget() = default;
	virtual sf::FloatRect getBounds() const = 0;
	virtual void takeDamage(int amount, MagicElement element) = 0;
	virtual bool isUndead() const { return false; }   // для HolyBolt
	virtual bool isAlive() const { return true; }
	virtual bool isPlayer() const { return false; }   // только Player переопределяет

};

class Missile {
public:
	Missile(const MissileInfo& info, int gfxPart, const sf::Vector2f& origin,
		const sf::Vector2f& direction, float speed,
		int dmgMin, int dmgMax, float maxDistance, float lifeTime,
		std::function<void(const std::string&)> playSound);

	void update(float dt, const std::vector<ICombatTarget*>& targets);
	void draw(sf::RenderTarget& target) const;

	bool dead() const { return m_dead; }
	void kill() { m_dead = true; }
	// Снаряд-снаряд погиб и просит взрыв (второй фрагмент графики)
	bool wantsExplosion() const { return m_explosionPending; }

	// Guard: дракон дошёл до кадра залпа и просит выпустить огонь
	bool wantsGuardFire() const { return m_guardFirePending; }
	void guardFireDone() { m_guardFirePending = false; }

	sf::Vector2f position() const { return m_pos; }
	// Центр сплошной зоны — точка спавна взрыва и центр радиуса поражения
	sf::Vector2f solidCenter() const {
		return { m_solidAreaWorld.left + m_solidAreaWorld.width / 2.f,
				 m_solidAreaWorld.top + m_solidAreaWorld.height / 2.f };
	}
	const sf::FloatRect& getSolidArea() const { return m_solidAreaWorld; }

	sf::Vector2f direction() const { return m_dir; }
	const MissileInfo& info() const { return *m_info; }
	void drawHitbox(sf::RenderTarget& target) const;

	int dmgMin() const { return m_dmgMin; }
	int dmgMax() const { return m_dmgMax; }
	// Кого снаряд задел прямым попаданием — AoE его не дублирует
	ICombatTarget* hitTarget() const { return m_hitTarget; }

	// Цепная молния: цель, в которую попал этот болт, и остаток звеньев
	int chains() const { return m_chains; }
	std::pair<int, int> damageRange() const { return { m_dmgMin, m_dmgMax }; }
	void setChains(int n) { m_chains = n; }
	void setImmune(ICombatTarget* t) { m_immune = t; }

	float speed() const { return m_speed; }
	float maxDistance() const { return m_maxDistance; }





private:
	void steer(float dt, const std::vector<ICombatTarget*>& targets); // Homing
	void updateSolidArea();
	sf::FloatRect bounds() const;
	int currentFrame() const;

	// Разрез update(): каждый метод делает одно дело
	bool advanceFlight(float dt, const std::vector<ICombatTarget*>& targets);  // полёт и расход дальности; true — погибли
	bool checkLifeTime();                                                      // смерть по таймеру; true — погибли
	bool checkDirectHits(const std::vector<ICombatTarget*>& targets);          // прямые попадания; true — попали и погибли
	void checkPortalEntry(const std::vector<ICombatTarget*>& targets);         // портал закрывается при входе игрока
	void applyTickDamage(float dt, const std::vector<ICombatTarget*>& targets);// тиковый урон стационарных эффектов
	void updateGfx();                                                          // кадры и смена фрагментов анимации
	void updateGuardFireFrame();


	const MissileInfo* m_info;
	int m_part = 0;
	bool m_loop = false;

	sf::Vector2f m_pos;
	sf::Vector2f m_dir;      // нормализованное направление (0,0 у эффектов и стен)
	float m_speed = 0.f;
	float m_travelled = 0.f;
	float m_maxDistance = 0.f;
	float m_lifeTime = 0.f;  // 0 — живёт до конца анимации
	float m_age = 0.f;
	float m_frameTime = 0.f;
	int m_row = 0;           // номер файла-линейки: направление полёта

	int m_dmgMin = 0, m_dmgMax = 0;
	bool m_dead = false;
	bool m_explosionPending = false;
	bool m_effect = false;               // заспавнен сразу как эффект (gfxPart > 0): спрайт и зона центрируются на m_pos
	int m_chains = 0;                    // сколько звеньев осталось для цепной молнии
	ICombatTarget* m_immune = nullptr;   // кого этот болт не бьёт (тот, от кого прилетел)



	ICombatTarget* m_hitTarget = nullptr;

	// ChargedBolt: рыскание вокруг курса
	sf::Vector2f m_baseDir{ 0.f, 0.f };   // курс болта, не меняется до самой смерти
	sf::Vector2f m_perp{ 0.f, 0.f };      // поперечная ось рыскания
	float m_phase = 0.f;                  // фаза синуса этого болта
	float m_ampScale = 1.f;               // личный масштаб амплитуды, ~0.8–1.2
	float m_lateral = 0.f;                // текущее поперечное смещение
	float m_tickTimer = 0.f;              // накопитель между тиками стационарного урона

	bool m_guardFirePending = false;   // Guard: пора выпустить залп
	int  m_lastFrame = -1;             // кадр на прошлом update — для отслеживания перехода


		
	sf::FloatRect m_solidAreaWorld{ 0, 0, 0, 0 }; // абсолютные мировые координаты зоны

	std::function<void(const std::string&)> m_playSound;
};
