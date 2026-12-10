#include "utils/csv.hpp"
#include <fstream>

namespace csv {
	namespace {
		// Функция определяет каким символом разделяются колонки в этом конкретном файле
		char detectDelimiter(const std::string& header) {
			return header.find('\t') != std::string::npos ? '\t' : ',';
		}
		
		// Парсер одной строки CSV: она режет строку на ячейки по разделителю, используя правила CSV
		std::vector<std::string> splitLine(const std::string& line, char d) {
			std::vector<std::string> out;
			std::string cur;
			bool inQuotes = false;

			for (size_t i = 0; i < line.size(); ++i) {
				const char c = line[i];
				if (inQuotes) {
					if (c == '"') {
						if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
						else inQuotes = false;
					}
					else cur += c;
				}
				else if (c == '"') inQuotes = true;
				else if (c == d) { out.push_back(cur); cur.clear(); }
				else cur += c;
			}
			out.push_back(cur);
			return out;
		}
	}

	// Входная точка всего CSV-парсера: она берёт файл с диска и превращает его в 
	// двумерную таблицу vector<vector<string>> — строки, внутри которых ячейки
	std::vector<std::vector<std::string>> read(const std::string& path) {
		std::ifstream file(path);
		std::vector<std::vector<std::string>> rows;
		std::string line;
		char delim = '\t';

		while (std::getline(file, line)) {
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (line.find_first_not_of(" \t") == std::string::npos) continue;
			if (rows.empty()) delim = detectDelimiter(line);
			rows.push_back(splitLine(line, delim));
		}
		return rows;
	}
}
