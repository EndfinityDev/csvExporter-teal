#pragma once

#include <string>
#include <unordered_map>

#include "nlohmann/json.hpp"
using json = nlohmann::ordered_json;

class UiTranslations
{
public:
	// Load translations from embedded resource (called once)
	static void Initialize();

	// Get localized string: requested language, then English, then the provided default, then the key
	static std::wstring Get(const std::wstring& key, const std::wstring& fallback, const std::wstring& lang = L"");

	// Extract language code from locale string (e.g., "de-DE" -> "de")
	static std::wstring ExtractLanguageFromLocale(const std::wstring& locale);

private:
	static std::unordered_map<std::wstring, std::unordered_map<std::wstring, std::wstring>> s_Translations;
	static bool s_Initialized;
};
