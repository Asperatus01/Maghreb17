#include "registry/missile_registry.hpp"
#include "utils/csv.hpp"
#include <unordered_map>

namespace {
	int toInt(const std::string& s, int def = 0) {
		try { return std::stoi(s); }
		catch (...) { return def; }
	}

	// Минимальный разбор {"x":0,"y":0,"width":96,"height":16}
	sf::IntRect parseHitbox(const std::string& json) {
		auto num = [&json](const std::string& key) {
			const size_t k = json.find("\"" + key + "\"");
			if (k == std::string::npos) return 0;
			return toInt(json.substr(json.find(':', k) + 1));
		};
		return sf::IntRect(num("x"), num("y"), num("width"), num("height"));
	}

	MissileType parseType(const std::string& s) {
		if (s == "projectile") return MissileType::Projectile;
		if (s == "chargedbolt")return MissileType::ChargedBolt;
		if (s == "cone")       return MissileType::Cone;
		if (s == "wall")       return MissileType::Wall;
		if (s == "flash")      return MissileType::Flash;
		if (s == "aura")       return MissileType::Aura;
		if (s == "turret")     return MissileType::Turret;
		if (s == "ring")       return MissileType::Ring;
		if (s == "summon")     return MissileType::Summon;
		if (s == "flamewave")  return MissileType::FlameWave;
		return MissileType::Effect;   // effect и всё неизвестное
	}

	MagicElement parseElement(const std::string& s) {
		if (s == "Physical")  return MagicElement::Physical;
		if (s == "Fire")      return MagicElement::Fire;
		if (s == "Lightning") return MagicElement::Lightning;
		return MagicElement::Magic;
	}

	// "fireba;fireplar" + "16;1" + "14;17" -> два фрагмента графики
	std::vector<MissileGfxPart> parseGfx(const std::string& names,
		const std::string& lines, const std::string& frames)
	{
		auto split = [](const std::string& s) {
			std::vector<std::string> out; std::string cur;
			for (char c : s) {
				if (c == ';') { if (!cur.empty()) out.push_back(cur); cur.clear(); }
				else cur += c;
			}
			if (!cur.empty()) out.push_back(cur);
			return out;
		};

		const auto n = split(names);
		const auto l = split(lines);
		const auto f = split(frames);

		std::vector<MissileGfxPart> parts;
		for (size_t i = 0; i < n.size(); ++i) {
			MissileGfxPart p;
			std::string name = n[i];
			if (name.size() > 5 && name.compare(name.size() - 5, 5, ":loop") == 0) {
				name.erase(name.size() - 5);
				p.loop = true;
			}
			p.basePath = "res/missiles/" + name;
			p.lines = (i < l.size()) ? toInt(l[i], 1) : 1;
			p.frames = (i < f.size()) ? toInt(f[i], 1) : 1;
			parts.push_back(std::move(p));
		}
		return parts;
	}

	// Звуки: "wallstrt;wallloop:loop" -> первый звук каст, второй — попадание
	void parseSounds(const std::string& column, std::string& cast, std::string& hit) {
		const size_t sep = column.find(';');
		if (sep == std::string::npos) { cast = column; return; }
		cast = column.substr(0, sep);
		hit = column.substr(sep + 1);
		const size_t loop = hit.find(':');
		if (loop != std::string::npos) hit.erase(loop);   // зацикленный звук — TODO
	}

	const std::unordered_map<std::string, MissileId>& idMap() {
		static const std::unordered_map<std::string, MissileId> m = {
			{"Arrows", MissileId::Arrows},                   {"Firebolt", MissileId::Firebolt},
			{"ChargedBolt", MissileId::ChargedBolt},         {"HolyBolt", MissileId::HolyBolt},
			{"Lightning", MissileId::Lightning},             {"Inferno", MissileId::Inferno},
			{"FireWall", MissileId::FireWall},               {"LightningWall", MissileId::LightningWall},
			{"TownPortal", MissileId::TownPortal},           {"FlashBottom", MissileId::FlashBottom},
			{"FlashTop", MissileId::FlashTop},               {"ManaShield", MissileId::ManaShield},
			{"FireBall", MissileId::FireBall},               {"Elemental", MissileId::Elemental},
			{"ChainLightning", MissileId::ChainLightning},   {"FlameWave", MissileId::FlameWave},
			{"Guarding", MissileId::Guarding},               {"BoneSpirit", MissileId::BoneSpirit},
			{"Nova", MissileId::Nova},                       {"Apocalypse", MissileId::Apocalypse},
			{"BloodStar", MissileId::BloodStar},             {"Golem", MissileId::Golem}
		};
		return m;
	}

	std::vector<MissileInfo>& storage() {
		static std::vector<MissileInfo> data;
		return data;
	}

	const MissileInfo kUnknown{};
}

void MissileRegistry::loadFromCSV(const std::string& path) {
	const auto rows = csv::read(path);
	if (rows.empty()) return;

	const auto& header = rows.front();
	auto col = [&header](const std::string& name) {
		for (size_t i = 0; i < header.size(); ++i)
			if (header[i] == name) return static_cast<int>(i);
		return -1;
	};

	const int cId = col("id"), cDesc = col("desc"), cGfx = col("missileGfx"), cLines = col("gfxLines"),
		cFrames = col("gfxFrames"), cHitbox = col("hitbox"), cCast = col("castSound"),
		cHit = col("hitSound"), cType = col("type"), cElement = col("element"),
		cFlags = col("flags"), cDmgMin = col("dmgMin"), cDmgMax = col("dmgMax");

	auto& data = storage();
	data.clear();

	for (size_t r = 1; r < rows.size(); ++r) {
		const auto& row = rows[r];
		auto cell = [&](int c) -> const std::string& {
			static const std::string empty;
			return (c >= 0 && c < static_cast<int>(row.size())) ? row[c] : empty;
		};

		const auto it = idMap().find(cell(cId));
		if (it == idMap().end()) continue;

		MissileInfo m;
		m.id = it->second;
		m.idName = cell(cId);
		m.desc = cell(cDesc);
		m.gfx = parseGfx(cell(cGfx), cell(cLines), cell(cFrames));
		m.hitbox = parseHitbox(cell(cHitbox));
		parseSounds(cell(cCast), m.castSound, m.hitSound);
		m.type = parseType(cell(cType));
		m.element = parseElement(cell(cElement));
		m.homing = cell(cFlags).find("Homing") != std::string::npos;
		m.directional = cell(cFlags).find("DirFrame") != std::string::npos;
		m.dmgMin = toInt(cell(cDmgMin));
		m.dmgMax = toInt(cell(cDmgMax));
		data.push_back(std::move(m));
	}
}

const MissileInfo& MissileRegistry::get(const std::string& idName) {
	for (const auto& m : storage())
		if (m.idName == idName) return m;
	return kUnknown;
}

const MissileInfo& MissileRegistry::get(MissileId id) {
	for (const auto& m : storage())
		if (m.id == id) return m;
	return kUnknown;
}

