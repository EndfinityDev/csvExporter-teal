#include "ExportManifest.h"

#include "stdafx.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include "ExportManager.h"
#include "StringConverter.h"
#include "BuildDate.h"
#include "DirectoryManager.h"
#include "JSONFileManager.h"

std::wstring ExportManifest::GetManifestPath()
{
	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring manifestDir = path + AuExpManager::APPDATA_EXPORTER_DIR + L"\\Exports";
		if (!DirectoryManager::CheckPathIsDirectory(manifestDir))
		{
			DirectoryManager::TryCreateDirectoryRecursive(manifestDir);
		}
		return manifestDir + L"\\manifest.json";
	}
	return L"";
}

void ExportManifest::AddEntry(const ExportManifestEntry& entry)
{
	std::wstring manifestPath = GetManifestPath();
	if (manifestPath.empty()) return;

	std::vector<ExportManifestEntry> entries;
	LoadManifest(entries);

	// Add new entry at the beginning (most recent first)
	entries.insert(entries.begin(), entry);

	// Keep only the last 100 entries to prevent unbounded growth
	if (entries.size() > 100)
	{
		entries.resize(100);
	}

	SaveManifest(entries);
}

std::vector<ExportManifestEntry> ExportManifest::LoadAll()
{
	std::vector<ExportManifestEntry> entries;
	std::wstring manifestPath = GetManifestPath();
	if (manifestPath.empty()) return entries;

	LoadManifest(entries);
	return entries;
}

void ExportManifest::Clear()
{
	std::wstring manifestPath = GetManifestPath();
	if (manifestPath.empty()) return;

	DeleteFileW(manifestPath.c_str());
}

bool ExportManifest::SaveManifest(const std::vector<ExportManifestEntry>& entries)
{
	std::wstring manifestPath = GetManifestPath();
	if (manifestPath.empty()) return false;

	json j = json::array();
	for (const auto& entry : entries)
	{
		json entryJson;
		entryJson["car_name"] = StringConverter::to_utf8string(entry.CarName);
		entryJson["file_path"] = StringConverter::to_utf8string(entry.FilePath);
		entryJson["timestamp"] = StringConverter::to_utf8string(entry.Timestamp);
		entryJson["exporter_version"] = StringConverter::to_utf8string(entry.ExporterVersion);
		entryJson["locale"] = StringConverter::to_utf8string(entry.Locale);
		entryJson["lua_file"] = StringConverter::to_utf8string(entry.LuaFile);
		entryJson["output_format"] = StringConverter::to_utf8string(entry.OutputFormat);
		j.push_back(entryJson);
	}

	std::ofstream file(manifestPath.c_str(), std::ios::out | std::ios::binary);
	if (file.is_open())
	{
		file << j.dump(2);
		file.close();
		return true;
	}

	Logger::GetLogger()->Log(L"[ExportManifest] Failed to write manifest: " + manifestPath);
	return false;
}

bool ExportManifest::LoadManifest(std::vector<ExportManifestEntry>& entries)
{
	std::wstring manifestPath = GetManifestPath();
	if (manifestPath.empty()) return false;

	json jsonData;
	if (!JSONFileManager::TryParseJSONFile(manifestPath.substr(manifestPath.find_last_of(L'\\') + 1),
		manifestPath.substr(0, manifestPath.find_last_of(L'\\')), &jsonData, true, JSONDataType::ARRAY))
	{
		return false;
	}

	for (const auto& item : jsonData)
	{
		ExportManifestEntry entry;
		if (item.contains("car_name") && item["car_name"].is_string())
			entry.CarName = StringConverter::to_wstring(item["car_name"].get<std::string>());
		if (item.contains("file_path") && item["file_path"].is_string())
			entry.FilePath = StringConverter::to_wstring(item["file_path"].get<std::string>());
		if (item.contains("timestamp") && item["timestamp"].is_string())
			entry.Timestamp = StringConverter::to_wstring(item["timestamp"].get<std::string>());
		if (item.contains("exporter_version") && item["exporter_version"].is_string())
			entry.ExporterVersion = StringConverter::to_wstring(item["exporter_version"].get<std::string>());
		if (item.contains("locale") && item["locale"].is_string())
			entry.Locale = StringConverter::to_wstring(item["locale"].get<std::string>());
		if (item.contains("lua_file") && item["lua_file"].is_string())
			entry.LuaFile = StringConverter::to_wstring(item["lua_file"].get<std::string>());
		if (item.contains("output_format") && item["output_format"].is_string())
			entry.OutputFormat = StringConverter::to_wstring(item["output_format"].get<std::string>());

		entries.push_back(entry);
	}

	return true;
}
