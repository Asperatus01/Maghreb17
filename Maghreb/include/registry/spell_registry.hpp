#pragma once
#include <string>
#include <vector>
#include <iostream>



enum class SpellId : int {
	None = 0,
	Firebolt, ChargedBolt, HolyBolt, Search, Lightning, Healing, Inferno,
	Identify, FireWall, LightningWall, TownPortal, Flash, ManaShield, Reflect,
	FireBall, Elemental, ChainLightning, FlameWave, Guarding, BoneSpirit,
	Nova, Apocalypse, BloodStar, Golem, Berserk, ItemRepair, StaffRecharge
};

inline std::ostream& operator<<(std::ostream& os, SpellId id) {
	return os << static_cast<int>(id);
}

struct SpellFlags {
	bool targeted = false;       // заклинание требует точку на карте
	bool allowedInTown = false;  // разрешено в городе
};

// Данные заклинания — покрывают все колонки spells.csv
struct SpellInfo {
	SpellId id = SpellId::None;
	std::string idName;                  // "Firebolt" — как в таблице
	std::string desc;                    // справка в панели, переносы через \n
	int group = 0;                       // 1..4 — группа в панели заклинаний
	std::string icon;                    // имя иконки из таблицы
	std::vector<std::string> missiles;   // id снарядов из missiles.csv
	std::string castSound;               // колонка sound
	int manaCost = 0;
	SpellFlags flags;
	int bookLevel = 0, staffLevel = 0, minMagic = 0;
	int manaMultiplier = 1, minMana = 0;
	int staffMin = 0, staffMax = 0;
	int dmgPerClvl = 0, dmgPerSlvl = 0;
	int bookCost = 0, staffCost = 0;
	float cooldown = 0.f;   // сек перезарядки после каста; 0 — без кулдауна


	// Пути собираются при загрузке из префиксов
	std::string smallIconPath;   // res/spall/iconsmall/<icon>.png (38x38)
	std::string largeIconPath;   // res/spall/iconlarge/<icon>.png (56x56)

	bool isValid() const { return id != SpellId::None; }
};

class SpellRegistry {
public:
	static std::string unescapeNewlines(const std::string& s);
	static void loadFromCSV(const std::string& path);
	static const SpellInfo& get(SpellId id);
	static const SpellInfo& getByName(const std::string& idName);
	static const std::vector<SpellId> all();
};

