#include "registry/spell_registry.hpp"
#include "utils/csv.hpp"
#include <algorithm>
#include <cctype>
#include <unordered_map>
#include <iostream>

namespace {
	std::vector<std::string> splitList(const std::string& s) {
		std::vector<std::string> out;
		std::string cur;
		for (char c : s) {
			if (c == ';') { if (!cur.empty()) out.push_back(cur); cur.clear(); }
			else cur += c;
		}
		if (!cur.empty()) out.push_back(cur);
		return out;
	}

	int toInt(const std::string& s, int def = 0) {
		try { return std::stoi(s); }
		catch (...) { return def; }
	}

	float toFloat(const std::string& s, float def = 0.f) {
		try { return std::stof(s); }
		catch (...) { return def; }
	}


	const std::unordered_map<std::string, SpellId>& idMap() {
		static const std::unordered_map<std::string, SpellId> m = {
			{"Firebolt", SpellId::Firebolt},         {"ChargedBolt", SpellId::ChargedBolt},
			{"HolyBolt", SpellId::HolyBolt},         {"Search", SpellId::Search},
			{"Lightning", SpellId::Lightning},       {"Healing", SpellId::Healing},
			{"Inferno", SpellId::Inferno},           {"Identify", SpellId::Identify},
			{"FireWall", SpellId::FireWall},         {"LightningWall", SpellId::LightningWall},
			{"TownPortal", SpellId::TownPortal},     {"Flash", SpellId::Flash},
			{"ManaShield", SpellId::ManaShield},     {"Reflect", SpellId::Reflect},
			{"FireBall", SpellId::FireBall},         {"Elemental", SpellId::Elemental},
			{"ChainLightning", SpellId::ChainLightning}, {"FlameWave", SpellId::FlameWave},
			{"Guarding", SpellId::Guarding},         {"BoneSpirit", SpellId::BoneSpirit},
			{"Nova", SpellId::Nova},                 {"Apocalypse", SpellId::Apocalypse},
			{"BloodStar", SpellId::BloodStar},       {"Golem", SpellId::Golem},
			{"Berserk", SpellId::Berserk},           {"ItemRepair", SpellId::ItemRepair},
			{"StaffRecharge", SpellId::StaffRecharge}
		};

		return m;
	}


	std::vector<SpellInfo>& storage() {
		static std::vector<SpellInfo> data;
		return data;
	}

	const SpellInfo kUnknown{};
}

// В anonymous namespace рядом с splitList
// "\n" в тексте CSV — это два символа, а не перенос; превращаем в настоящий \n
std::string SpellRegistry::unescapeNewlines(const std::string& s) {
	std::string out;
	out.reserve(s.size());
	for (size_t i = 0; i < s.size(); ++i) {
		if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') {
			out += '\n';
			++i;   // пропустить 'n'
		}
		else {
			out += s[i];
		}
	}
	return out;
}


void SpellRegistry::loadFromCSV(const std::string& path) {
	const auto rows = csv::read(path);
	if (rows.empty()) return;

	const auto& header = rows.front();
	auto col = [&header](const std::string& name) {
		for (size_t i = 0; i < header.size(); ++i)
			if (header[i] == name) return static_cast<int>(i);
		return -1;
	};

	const int cId = col("id"), cDesc = col("desc"), cGroup = col("group"),
		cIcon = col("icon"), cMissiles = col("missiles"), cSound = col("sound"),
		cMana = col("manaCost"), cFlags = col("flags"), cBook = col("bookLevel"),
		cStaffLevel = col("staffLevel"), cMinMagic = col("minMagic"),
		cManaMul = col("manaMultiplier"), cMinMana = col("minMana"),
		cStaffMin = col("staffMin"), cStaffMax = col("staffMax"),
		cDmgClvl = col("dmgPerClvl"), cDmgSlvl = col("dmgPerSlvl"),
		cBookCost = col("bookCost"), cStaffCost = col("staffCost"),
		cCooldown = col("cooldown"); 

	auto& data = storage();
	data.clear();

	for (size_t r = 1; r < rows.size(); ++r) {
		const auto& row = rows[r];
		auto cell = [&](int c) -> const std::string& {
			static const std::string empty;
			return (c >= 0 && c < static_cast<int>(row.size())) ? row[c] : empty;
		};

		const auto it = idMap().find(cell(cId));
		if (it == idMap().end()) {
			std::cerr << "[missiles.csv] unknown id: " << cell(cId) << "\n";
			continue;
		}


		SpellInfo s;
		s.id = it->second;
		s.idName = cell(cId);
		s.desc = unescapeNewlines(cell(cDesc));
		s.group = toInt(cell(cGroup));
		s.icon = cell(cIcon);
		s.missiles = splitList(cell(cMissiles));
		s.castSound = cell(cSound);
		s.manaCost = toInt(cell(cMana));
		s.flags.targeted = cell(cFlags).find("Targeted") != std::string::npos;
		s.flags.allowedInTown = cell(cFlags).find("AllowedInTown") != std::string::npos;
		s.bookLevel = toInt(cell(cBook));
		s.staffLevel = toInt(cell(cStaffLevel));
		s.minMagic = toInt(cell(cMinMagic));
		s.manaMultiplier = toInt(cell(cManaMul), 1);
		s.minMana = toInt(cell(cMinMana));
		s.staffMin = toInt(cell(cStaffMin));
		s.staffMax = toInt(cell(cStaffMax));
		s.dmgPerClvl = toInt(cell(cDmgClvl));
		s.dmgPerSlvl = toInt(cell(cDmgSlvl));
		s.bookCost = toInt(cell(cBookCost));
		s.staffCost = toInt(cell(cStaffCost));
		s.cooldown = toFloat(cell(cCooldown));


		// Иконки: имена файлов совпадают с id заклинания, как в таблице
        // (ChainLightning.png, HolyBolt.png и т.д.)
		if (!s.icon.empty()) {
			s.smallIconPath = "res/spell/iconsmall/" + s.icon + ".png";
			s.largeIconPath = "res/spell/iconlarge/" + s.icon + ".png";
		}
		data.push_back(std::move(s));
	}
}

const SpellInfo& SpellRegistry::get(SpellId id) {
	for (const auto& s : storage())
		if (s.id == id) return s;
	return kUnknown;
}

const SpellInfo& SpellRegistry::getByName(const std::string& idName) {
	for (const auto& s : storage())
		if (s.idName == idName) return s;
	return kUnknown;
}

const std::vector<SpellId> SpellRegistry::all() {
	std::vector<SpellId> ids;
	ids.reserve(storage().size());
	for (const auto& s : storage())
		ids.push_back(s.id);
	return ids;
}
