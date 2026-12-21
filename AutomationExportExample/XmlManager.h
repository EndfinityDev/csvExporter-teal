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
	XmlManager(std::wstring filepath, bool prettyPrint);
	~XmlManager() {}

	void Save(const std::vector<LuaDataHeader>& luaDataHeaders) const;

private:
	std::wstring m_FilePath;
	bool m_PrettyPrint;
	AuExpManager* m_ExportManager;

	std::wstring EscapeXml(const std::wstring& value) const;
};
