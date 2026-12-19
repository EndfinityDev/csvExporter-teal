#pragma once
#include <string>
#include <windows.h>

class StringConverter 
{
public:
	static inline std::wstring to_wstring(const std::string& utf8_str) {
		if (utf8_str.empty()) return std::wstring();
		int size = MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), (int)utf8_str.size(), nullptr, 0);
		std::wstring result(size, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, utf8_str.c_str(), (int)utf8_str.size(), &result[0], size);
		return result;
	}

	static inline std::string to_utf8string(const std::wstring& wstr) {
		if (wstr.empty()) return std::string();
		int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
		std::string result(size, '\0');
		WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), (int)wstr.size(), &result[0], size, nullptr, nullptr);
		return result;
	}
};