#pragma once

#include "stdafx.h"
#include <sstream>
#include <fstream>
#include "LuaDataHeader.h"

class AuExpManager;

class CSVManager
{
public:
	CSVManager(std::wstring filepath, std::wstring delimiter, bool requireSameHeader);
	~CSVManager() { }

	void Save(std::vector<LuaDataHeader>& luaDataHeaders) const;


private:
	inline void WriteHeader(std::wofstream& outputFile, std::wstring headerText) const { outputFile << headerText; }
	void WriteData(std::wofstream& outputFile, std::vector<LuaDataHeader>& luaDataHeaders) const;
	void WriteQuotedValue(std::wofstream& outputFile, const std::wstring& value) const;

	std::wstring BuildCSVHeaderString(std::vector<LuaDataHeader>& luaDataHeaders, const std::locale& locale) const;
	bool CheckSameHeader(const std::wstring& headerString) const;

	std::wstring m_FilePath;
	std::wstring m_Delimiter;
	bool m_RequireSameHeader;

	AuExpManager* m_ExportManager;

};