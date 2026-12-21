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

	// Get localized string, falls back to English then to the provided default
	static std::wstring Get(const std::wstring& key, const std::wstring& fallback = L"");

	// Extract language code from locale string (e.g., "de-DE" -> "de")
	static std::wstring ExtractLanguageFromLocale(const std::wstring& locale);

private:
	static std::unordered_map<std::wstring, std::unordered_map<std::wstring, std::wstring>> s_Translations;
	static bool s_Initialized;

	// Map of supported language codes to their display names
	static const std::unordered_map<std::wstring, std::wstring> s_SupportedLanguages;
};
