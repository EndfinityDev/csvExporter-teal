#include "stdafx.h"
#include "PreviewSettings.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <fstream>
#include "ExportManager.h"
#include "StringConverter.h"
#include "DirectoryManager.h"
#include "JSONFileManager.h"
static PreviewSettings s_CachedSettings;
static bool s_SettingsLoaded = false;

PreviewSettings PreviewSettings::LoadFromFile()
{
	if (s_SettingsLoaded) return s_CachedSettings;

	PreviewSettings settings;

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring prefsDir = path + AuExpManager::APPDATA_EXPORTER_DIR;
		std::wstring settingsFile = prefsDir + L"\\.PreviewSettings.json";

		json jsonData;
		if (JSONFileManager::TryParseJSONFile(settingsFile.substr(settingsFile.find_last_of(L'\\') + 1),
			settingsFile.substr(0, settingsFile.find_last_of(L'\\')), &jsonData))
		{
			if (jsonData.contains("Width") && jsonData["Width"].is_number_integer())
				settings.Width = jsonData["Width"].get<unsigned int>();
			if (jsonData.contains("Height") && jsonData["Height"].is_number_integer())
				settings.Height = jsonData["Height"].get<unsigned int>();
			if (jsonData.contains("FOV") && jsonData["FOV"].is_number_float())
				settings.FOV = jsonData["FOV"].get<float>();
			if (jsonData.contains("CameraDistanceMultiplier") && jsonData["CameraDistanceMultiplier"].is_number_float())
				settings.CameraDistanceMultiplier = jsonData["CameraDistanceMultiplier"].get<float>();
			if (jsonData.contains("CameraHeightMultiplier") && jsonData["CameraHeightMultiplier"].is_number_float())
				settings.CameraHeightMultiplier = jsonData["CameraHeightMultiplier"].get<float>();
		}
		else
		{
			// File doesn't exist or failed to parse — write defaults so users can discover and edit it
			Logger::GetLogger()->Log(L"[PreviewSettings] Settings file not found or invalid, creating default: " + settingsFile);
			TryWriteToFile(settings);
		}
	}

	s_CachedSettings = settings;
	s_SettingsLoaded = true;
	return settings;
}

bool PreviewSettings::TryWriteToFile(const PreviewSettings& settings)
{
	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) != S_OK)
		return false;

	std::wstring prefsDir = path + AuExpManager::APPDATA_EXPORTER_DIR;
	if (!DirectoryManager::CheckPathIsDirectory(prefsDir))
	{
		DirectoryManager::TryCreateDirectoryRecursive(prefsDir);
	}

	std::wstring settingsFile = prefsDir + L".PreviewSettings.json";

	json j;
	j["Width"] = settings.Width;
	j["Height"] = settings.Height;
	j["FOV"] = settings.FOV;
	j["CameraDistanceMultiplier"] = settings.CameraDistanceMultiplier;
	j["CameraHeightMultiplier"] = settings.CameraHeightMultiplier;

	std::ofstream file(settingsFile.c_str(), std::ios::out | std::ios::binary);
	if (file.is_open())
	{
		file << j.dump(2);
		file.close();
		return true;
	}

	Logger::GetLogger()->Log(L"[PreviewSettings] Failed to write preview settings: " + settingsFile);
	return false;
}

