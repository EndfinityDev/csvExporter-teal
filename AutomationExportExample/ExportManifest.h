#pragma once

#include "stdafx.h"
#include <vector>
#include <string>

#include "nlohmann/json.hpp"
using json = nlohmann::ordered_json;

struct ExportManifestEntry {
	std::wstring CarName;
	std::wstring FilePath;
	std::wstring Timestamp; // ISO 8601
	std::wstring ExporterVersion;
	std::wstring Locale;
	std::wstring LuaFile;
	std::wstring OutputFormat;
};

class ExportManifest {
public:
	static void AddEntry(const ExportManifestEntry& entry);
	static std::vector<ExportManifestEntry> LoadAll();
	static void Clear();

private:
	static std::wstring GetManifestPath();
	static bool SaveManifest(const std::vector<ExportManifestEntry>& entries);
	static bool LoadManifest(std::vector<ExportManifestEntry>& entries);
};
