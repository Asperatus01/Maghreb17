#pragma once
#include <string>
#include <vector>

namespace csv {
	// Читает таблицу: разделитель определяется сам (таб или запятая),
	// поля в кавычках могут содержать разделители и спецсимволы —
	// это важно для колонки hitbox с JSON внутри
	std::vector<std::vector<std::string>> read(const std::string& path);
}

