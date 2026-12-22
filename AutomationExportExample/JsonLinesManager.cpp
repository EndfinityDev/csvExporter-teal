#include "stdafx.h"
#include "JsonLinesManager.h"

#include <fstream>
#include <sstream>
#include "JsonManager.h" // for SerializeLuaDataEntry
#include "MessageBoxManager.h"

JsonLinesManager::JsonLinesManager(std::wstring filepath, bool requireSameHeader) :
	m_FilePath(filepath),
	m_RequireSameHeader(requireSameHeader),
	m_ExportManager(AuExpManager::GetInstance())
{
}

std::wstring JsonLinesManager::BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const
{
	// Build a key string from the sequence of HeaderName fields, used for header comparison
	std::wstring result;
	for (size_t i = 0; i < luaDataHeaders.size(); i++)
	{
		if (i > 0)
			result += L",";
		result += luaDataHeaders[i].HeaderName;
	}
	return result;
}

bool JsonLinesManager::CheckSameHeader(const std::wstring& headerKeyString) const
{
	// Read the first line of the file and check if the data keys match
	std::ifstream readFileStream(m_FilePath.c_str(), std::ios::in | std::ios::binary);
	if (!readFileStream.is_open())
		return false;

	try
	{
		std::string firstLine;
		std::getline(readFileStream, firstLine);
		readFileStream.close();

		if (firstLine.empty())
			return false;

		json firstCar = json::parse(firstLine);
		if (!firstCar.contains("data") || !firstCar["data"].is_array() || firstCar["data"].empty())
			return false;

		const json& firstDataArray = firstCar["data"];

		// Extract lua_name from each data entry and compare
		std::wstring existingKeys;
		for (size_t i = 0; i < firstDataArray.size(); i++)
		{
			if (!firstDataArray[i].contains("lua_name"))
				return false;
			if (i > 0)
				existingKeys += L",";
			existingKeys += StringConverter::to_wstring(firstDataArray[i]["lua_name"].get<std::string>());
		}

		return existingKeys == headerKeyString;
	}
	catch (const json::parse_error&)
	{
		readFileStream.close();
		return false;
	}
}

void JsonLinesManager::Save(const std::vector<LuaDataHeader>& luaDataHeaders) const
{
	// Build the car entry for this export
	json carEntry;
	carEntry["car_name"] = StringConverter::to_utf8string(m_ExportManager->GetCarName());
	carEntry["exporter_version"] = BUILD_DATE_INT;
	carEntry["export_format"] = "jsonl";

	json dataArray = json::array();
	for (const auto& header : luaDataHeaders)
	{
		dataArray.push_back(SerializeLuaDataEntry(m_ExportManager, header));
	}
	carEntry["data"] = dataArray;

	std::string line = carEntry.dump();

	DWORD att = GetFileAttributes(m_FilePath.c_str());

	if (att != INVALID_FILE_ATTRIBUTES && att != FILE_ATTRIBUTE_DIRECTORY)
	{
		// File already exists — check headers if required
		if (m_RequireSameHeader)
		{
			std::wstring headerKeyString = BuildHeaderKeyString(luaDataHeaders);
			if (!CheckSameHeader(headerKeyString))
			{
				MessageBoxManager::ShowMessageBox(
					L"The exported JSON Lines header does not match the existing file header",
					L"Failed to write JSON Lines");
				return;
			}
		}

		// Append a new line to the existing file
		std::ofstream file(m_FilePath.c_str(), std::ios::out | std::ios::app | std::ios::binary);
		if (file.is_open())
		{
			file << line << "\n";
			file.close();
		}
		else
		{
			Logger::GetLogger()->Log(L"[JsonLinesManager] Failed to open JSON Lines file for appending: " + m_FilePath);
		}
	}
	else if (att == FILE_ATTRIBUTE_DIRECTORY)
	{
		Logger::GetLogger()->Log(L"[JsonLinesManager] Export path is a directory, cannot write JSON Lines: " + m_FilePath);
	}
	else
	{
		// New file — write the first line
		std::ofstream file(m_FilePath.c_str(), std::ios::out | std::ios::binary);
		if (file.is_open())
		{
			file << line << "\n";
			file.close();
		}
		else
		{
			Logger::GetLogger()->Log(L"[JsonLinesManager] Failed to open JSON Lines file for writing: " + m_FilePath);
		}
	}
}