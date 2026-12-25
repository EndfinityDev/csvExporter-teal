#include "stdafx.h"
#include "PreviewSettings.h"

#include <fstream>
#include "ExportManager.h"
#include "StringConverter.h"
#include "DirectoryManager.h"
#include "JSONFileManager.h"
static PreviewSettings s_CachedSettings;
static bool s_SettingsLoaded = false;
static FILETIME s_CachedSettingsFileTime = { 0, 0 };

PreviewSettings PreviewSettings::LoadFromFile()
{
	std::wstring settingsFile;

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring prefsDir = path + AuExpManager::APPDATA_EXPORTER_DIR;
		settingsFile = prefsDir + L"\\PreviewSettings.json";
	}
	else
	{
		return s_CachedSettings;
	}

	// One-time migration: rename the legacy dot-prefixed file so existing user
	// customizations carry over instead of being reset to defaults
	WIN32_FILE_ATTRIBUTE_DATA attrData;
	if (!GetFileAttributesExW(settingsFile.c_str(), GetFileExInfoStandard, &attrData))
	{
		std::wstring legacyFile = std::wstring(path) + AuExpManager::APPDATA_EXPORTER_DIR + L"\\.PreviewSettings.json";
		DWORD legacyAttr = GetFileAttributesW(legacyFile.c_str());
		if (legacyAttr != INVALID_FILE_ATTRIBUTES && !(legacyAttr & FILE_ATTRIBUTE_DIRECTORY))
		{
			if (MoveFileW(legacyFile.c_str(), settingsFile.c_str()))
			{
				Logger::GetLogger()->Log(L"[PreviewSettings] Migrated legacy settings file: " + legacyFile);
			}
			else
			{
				Logger::GetLogger()->Log(L"[PreviewSettings] Failed to migrate legacy settings file: " + legacyFile
					+ L" (error " + std::to_wstring(GetLastError()) + L")");
			}
		}
	}

	if (GetFileAttributesExW(settingsFile.c_str(), GetFileExInfoStandard, &attrData))
	{
		//File exists: re-parse it when it has changed since the last load, so user
		//edits are picked up live instead of being cached for the process lifetime
		if (!s_SettingsLoaded || CompareFileTime(&attrData.ftLastWriteTime, &s_CachedSettingsFileTime) != 0)
		{
			PreviewSettings settings;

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
				//File exists but failed to parse — keep the in-memory defaults and write them out
				//so users can discover and edit the file
				Logger::GetLogger()->Log(L"[PreviewSettings] Settings file invalid, creating default: " + settingsFile);
				TryWriteToFile(settings);
			}

			s_CachedSettings = settings;
			s_CachedSettingsFileTime = attrData.ftLastWriteTime;
			s_SettingsLoaded = true;
		}

		return s_CachedSettings;
	}

	//File doesn't exist — write defaults once so users can discover and edit it
	if (!s_SettingsLoaded)
	{
		Logger::GetLogger()->Log(L"[PreviewSettings] Settings file not found, creating default: " + settingsFile);
		TryWriteToFile(s_CachedSettings);
		s_SettingsLoaded = true;
	}

	return s_CachedSettings;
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

	std::wstring settingsFile = prefsDir + L"\\PreviewSettings.json";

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

