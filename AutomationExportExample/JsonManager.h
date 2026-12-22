#pragma once

#include <vector>
#include <string>
#include "LuaDataHeader.h"
#include "DataType.h"
#include "StringConverter.h"
#include "BuildDate.h"
#include "ExportManager.h"

#include "nlohmann/json.hpp"
using json = nlohmann::ordered_json;

class AuExpManager;

// Serialize a single Lua data entry to a JSON object.
// Shared by JsonManager and JsonLinesManager.
json SerializeLuaDataEntry(AuExpManager* exportManager, const LuaDataHeader& data);

class JsonManager
{
public:
	JsonManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader);
	~JsonManager() {}

	void Save(const std::vector<LuaDataHeader>& luaDataHeaders) const;

private:
	json SerializeHeader(const LuaDataHeader& data) const { return SerializeLuaDataEntry(m_ExportManager, data); }
	std::wstring BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const;
	bool CheckSameHeader(const std::wstring& headerKeyString) const;

	std::wstring m_FilePath;
	bool m_PrettyPrint;
	bool m_RequireSameHeader;
	AuExpManager* m_ExportManager;
};
