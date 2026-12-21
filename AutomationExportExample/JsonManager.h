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

class JsonManager
{
public:
	JsonManager(std::wstring filepath, bool prettyPrint);
	~JsonManager() {}

	void Save(const std::vector<LuaDataHeader>& luaDataHeaders) const;

private:
	std::wstring m_FilePath;
	bool m_PrettyPrint;
	AuExpManager* m_ExportManager;

	json SerializeHeader(const LuaDataHeader& data) const;
};
