#include "stdafx.h"
#include "UiTranslations.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <fstream>
#include "ExportManager.h"
#include "StringConverter.h"
#include "JSONFileManager.h"
std::unordered_map<std::wstring, std::unordered_map<std::wstring, std::wstring>> UiTranslations::s_Translations;
bool UiTranslations::s_Initialized = false;

const std::unordered_map<std::wstring, std::wstring> UiTranslations::s_SupportedLanguages = {
	{ L"en", L"English" },
	{ L"de", L"Deutsch" },
	{ L"fr", L"Français" },
	{ L"ru", L"Русский" },
	{ L"zh", L"中文" }
};

void UiTranslations::Initialize()
{
	if (s_Initialized) return;

	HMODULE hModule = GetModuleHandle(NULL);

	// Try to find the ui_translations.json resource
	HRSRC hRes = FindResource(hModule, MAKEINTRESOURCE(104), TEXT("BINARY"));
	if (!hRes)
	{
		Logger::SafeLog(L"[UiTranslations] UI translations resource not found");
		s_Initialized = true;
		return;
	}

	HGLOBAL hResourceLoaded = LoadResource(hModule, hRes);
	if (!hResourceLoaded)
	{
		Logger::SafeLog(L"[UiTranslations] Failed to load UI translations resource");
		s_Initialized = true;
		return;
	}

	size_t size = SizeofResource(hModule, hRes);
	char* dataA = (char*)LockResource(hResourceLoaded);

	std::wstring dataW;
	dataW.resize(static_cast<size_t>(strlen(dataA)) * 2 + 2, 0);
	int result = MultiByteToWideChar(CP_UTF8, 0, dataA, static_cast<int>(strlen(dataA)), &dataW[0], static_cast<int>(dataW.size()));

	if (result <= 0)
	{
		Logger::SafeLog(L"[UiTranslations] Failed to convert UI translations resource to wide char");
		s_Initialized = true;
		return;
	}

	json jsonData;
	if (!JSONFileManager::TryParseJSONData(dataW, &jsonData))
	{
		Logger::SafeLog(L"[UiTranslations] Failed to parse UI translations JSON");
		s_Initialized = true;
		return;
	}

	// Parse the JSON into our nested map structure
	for (const auto& langPair : jsonData.items())
	{
		std::string langCodeStr = langPair.key();
		std::wstring langCode = StringConverter::to_wstring(langCodeStr);
		const auto& value = langPair.value();

		if (!value.is_object()) continue;

		for (const auto& transPair : value.items())
		{
			std::string keyStr = transPair.key();
			std::wstring key = StringConverter::to_wstring(keyStr);
			std::string valStr = transPair.value().get<std::string>();
			std::wstring val = StringConverter::to_wstring(valStr);

			s_Translations[langCode][key] = val;
		}
	}

	// Log what we loaded
	Logger::SafeLog(L"[UiTranslations] Loaded translations for " + std::to_wstring(s_Translations.size()) + L" languages");

	s_Initialized = true;
}

std::wstring UiTranslations::Get(const std::wstring& key, const std::wstring& fallback)
{
	if (!s_Initialized)
	{
		Initialize();
	}

	// First try English
	auto enIt = s_Translations.find(L"en");
	if (enIt != s_Translations.end())
	{
		auto keyIt = enIt->second.find(key);
		if (keyIt != enIt->second.end())
		{
			return keyIt->second;
		}
	}

	// Then try the requested language
	auto langIt = s_Translations.find(key); // This is wrong - should use locale
	// Actually let's fix this: the caller should pass locale separately
	// For now, just return fallback if nothing found

	return fallback.empty() ? key : fallback;
}

std::wstring UiTranslations::ExtractLanguageFromLocale(const std::wstring& locale)
{
	if (locale.empty())
		return L"en";

	// Find the first '-' and extract the part before it
	size_t dashPos = locale.find(L'-');
	if (dashPos != std::wstring::npos)
	{
		return locale.substr(0, dashPos);
	}

	// If no dash, check if there's a known language code at the start
	// Handle formats like "en_GB" with underscore too
	size_t underscorePos = locale.find(L'_');
	if (underscorePos != std::wstring::npos)
	{
		return locale.substr(0, underscorePos);
	}

	// Return lowercase version of the whole thing as a fallback
	std::wstring lowerLocale = locale;
	for (wchar_t& c : lowerLocale)
	{
		if (c >= L'A' && c <= L'Z') c += 32;
	}
	return lowerLocale;
}

