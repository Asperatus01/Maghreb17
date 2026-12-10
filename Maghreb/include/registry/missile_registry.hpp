#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>

enum class MissileId : int {
	None = 0, Arrows, Firebolt, ChargedBolt, HolyBolt, Lightning, Inferno,
	FireWall, LightningWall, TownPortal, FlashBottom, FlashTop, ManaShield,
	FireBall, Elemental, ChainLightning, FlameWave, Guarding, BoneSpirit,
	Nova, Apocalypse, BloodStar, Golem
};

enum class MissileType { Projectile, ChargedBolt, Beam, Cone, Wall, Effect, Flash, Aura, Turret, Ring, Summon, FlameWave };
enum class MagicElement { Physical, Fire, Lightning, Magic };

// Фрагмент графики: колонка missileGfx может держать несколько картинок
// через ';'. Суффикс ":loop" — анимация зациклена (стены огня/молний)
struct MissileGfxPart {
	std::string basePath;   // "res/missiles/fireba" — без номера и .png
	int lines = 1;          // 16 / 8 / 1 — число файлов-направлений
	int frames = 1;         // кадров в линейке
	bool loop = false;

	// Полный путь: 16|8 -> "fireba03.png", 1 -> "firewal01.png" как есть
	std::string filePath(int dirIndex) const {
		if (lines <= 1) return basePath + ".png";
		std::string n = std::to_string(dirIndex % lines + 1);
		if (n.size() < 2) n = "0" + n;
		return basePath + n + ".png";
	}
};

// Данные снаряда — покрывают все колонки missiles.csv
struct MissileInfo {
	MissileId id = MissileId::None;
	std::string idName;
	std::string desc;
	std::vector<MissileGfxPart> gfx;
	sf::IntRect hitbox{ 0, 0, 0, 0 };        // из JSON-колонки hitbox
	std::string castSound;     // res/sound/misc/<имя>.wav
	std::string hitSound;
	MissileType type = MissileType::Projectile;
	MagicElement element = MagicElement::Magic;
	bool homing = false;       // флаг Homing (BoneSpirit, BloodStar)
	int dmgMin = 0, dmgMax = 0;
	bool directional = false;   // DirFrame: кадры = направления (стрела), не анимация

	bool isValid() const { return id != MissileId::None; }
	bool hasGfx() const { return !gfx.empty(); }
};

class MissileRegistry {
public:
	static void loadFromCSV(const std::string& path);
	static const MissileInfo& get(const std::string& idName);   // как в таблице
	static const MissileInfo& get(MissileId id);
};
