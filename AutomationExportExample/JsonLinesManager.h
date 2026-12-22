#pragma once

#include <vector>
#include <string>
#include "LuaDataHeader.h"
#include "DataType.h"
#include "StringConverter.h"
#include "BuildDate.h"
#include "ExportManager.h"

class JsonLinesManager
{
public:
	JsonLinesManager(std::wstring filepath, bool requireSameHeader);
	~JsonLinesManager() {}

	void Save(const std::vector<LuaDataHeader>& luaDataHeaders) const;

private:
	std::wstring BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const;
	bool CheckSameHeader(const std::wstring& headerKeyString) const;

	std::wstring m_FilePath;
	bool m_RequireSameHeader;
	AuExpManager* m_ExportManager;
};