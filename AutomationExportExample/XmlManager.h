#pragma once

#include <vector>
#include <string>
#include "LuaDataHeader.h"
#include "DataType.h"
#include "StringConverter.h"
#include "BuildDate.h"
#include "ExportManager.h"

class XmlManager
{
public:
	XmlManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader);
	~XmlManager() {}

	void Save(const std::vector<LuaDataHeader>& luaDataHeaders) const;

private:
	std::wstring m_FilePath;
	bool m_PrettyPrint;
	bool m_RequireSameHeader;
	AuExpManager* m_ExportManager;

	std::wstring EscapeXml(const std::wstring& value) const;
	void WriteCarElement(std::wofstream& file, const std::vector<LuaDataHeader>& luaDataHeaders) const;
	std::wstring BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const;
	bool CheckSameHeader(const std::wstring& headerKeyString) const;
};
