#include "stdafx.h"
#include "JsonManager.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <fstream>
#include <sstream>
#include <ctime>
#include "MessageBoxManager.h"

JsonManager::JsonManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader) :
	m_FilePath(filepath),
	m_PrettyPrint(prettyPrint),
	m_RequireSameHeader(requireSameHeader),
	m_ExportManager(AuExpManager::GetInstance())
{
}

json JsonManager::SerializeHeader(const LuaDataHeader& data) const
{
	json j;
	j["header"] = StringConverter::to_utf8string(data.HeaderTitle);
	j["lua_name"] = StringConverter::to_utf8string(data.HeaderName);

	switch (data.CSVDataType)
	{
	case CSVDataType::STRING:
	{
		std::wstring value = L"???";
		m_ExportManager->TryGetStringData(data.HeaderName, value);
		if (!data.DoNotTranslate)
		{
			m_ExportManager->GetTranslation(&value);
		}
		j["value"] = StringConverter::to_utf8string(value);
		j["type"] = "string";
	}
	break;
	case CSVDataType::FLOAT:
	{
		float num;
		if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
		{
			int precision = data.Precision >= 0 ? data.Precision : 6;
			char buf[64];
			snprintf(buf, sizeof(buf), "%.*f", precision, num);
			j["value"] = std::stod(buf);
		}
		else
		{
			j["value"] = nullptr;
		}
		j["type"] = "float";
	}
	break;
	case CSVDataType::INTEGER:
	{
		float num;
		if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
		{
			j["value"] = static_cast<nlohmann::json::number_integer_t>(num);
		}
		else
		{
			j["value"] = nullptr;
		}
		j["type"] = "integer";
	}
	break;
	case CSVDataType::BOOL:
	{
		float num;
		if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
		{
			j["value"] = (num != 0.0f);
		}
		else
		{
			j["value"] = nullptr;
		}
		j["type"] = "boolean";
	}
	break;
	case CSVDataType::DATETIME:
	{
		float num;
		if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
		{
			time_t rawTime = static_cast<time_t>(num);
			std::tm tm;
			localtime_s(&tm, &rawTime);
			char buf[64];
			size_t len = strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", &tm);
			if (len > 0)
			{
				j["value"] = buf;
			}
			else
			{
				j["value"] = nullptr;
			}
		}
		else
		{
			j["value"] = nullptr;
		}
		j["type"] = "datetime";
	}
	break;
	case CSVDataType::CAR_NAME:
		j["value"] = StringConverter::to_utf8string(m_ExportManager->GetCarName());
		j["type"] = "car_name";
		break;
	case CSVDataType::EXPORTER_VERSION:
		j["value"] = BUILD_DATE_INT;
		j["type"] = "exporter_version";
		break;
	default:
		j["value"] = nullptr;
		j["type"] = "unknown";
		break;
	}

	return j;
}

std::wstring JsonManager::BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const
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

bool JsonManager::CheckSameHeader(const std::wstring& headerKeyString) const
{
	// Read existing file and check if the data keys match
	std::ifstream readFileStream(m_FilePath.c_str(), std::ios::in | std::ios::binary);
	if (!readFileStream.is_open())
		return false;

	try
	{
		json existingArray;
		readFileStream >> existingArray;
		readFileStream.close();

		if (!existingArray.is_array() || existingArray.empty())
			return false;

		// Get the first car entry and its data array
		const json& firstCar = existingArray[0];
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

void JsonManager::Save(const std::vector<LuaDataHeader>& luaDataHeaders) const
{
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
					L"The exported JSON header does not match the existing file header",
					L"Failed to write JSON");
				return;
			}
		}

		// Append as a new car entry to the existing array
		try
		{
			std::ifstream readFile(m_FilePath.c_str(), std::ios::in | std::ios::binary);
			json existingArray;
			readFile >> existingArray;
			readFile.close();

			if (!existingArray.is_array())
			{
				Logger::GetLogger()->Log(L"[JsonManager] Existing file is not a JSON array, cannot append");
				return;
			}

			json carEntry;
			carEntry["car_name"] = StringConverter::to_utf8string(m_ExportManager->GetCarName());
			carEntry["exporter_version"] = BUILD_DATE_INT;
			carEntry["export_format"] = "json";

			json dataArray = json::array();
			for (const auto& header : luaDataHeaders)
			{
				dataArray.push_back(SerializeHeader(header));
			}
			carEntry["data"] = dataArray;

			existingArray.push_back(carEntry);

			std::ofstream file(m_FilePath.c_str(), std::ios::out | std::ios::trunc | std::ios::binary);
			if (file.is_open())
			{
				file << existingArray.dump(m_PrettyPrint ? 2 : 0);
				file.close();
			}
			else
			{
				Logger::GetLogger()->Log(L"[JsonManager] Failed to open JSON file for writing: " + m_FilePath);
			}
		}
		catch (const json::parse_error&)
		{
			Logger::GetLogger()->Log(L"[JsonManager] Failed to parse existing JSON file for appending: " + m_FilePath);
		}
	}
	else if (att == FILE_ATTRIBUTE_DIRECTORY)
	{
		Logger::GetLogger()->Log(L"[JsonManager] Export path is a directory, cannot write JSON: " + m_FilePath);
	}
	else
	{
		// New file — create a JSON array with one car entry
		json outputArray = json::array();

		json carEntry;
		carEntry["car_name"] = StringConverter::to_utf8string(m_ExportManager->GetCarName());
		carEntry["exporter_version"] = BUILD_DATE_INT;
		carEntry["export_format"] = "json";

		json dataArray = json::array();
		for (const auto& header : luaDataHeaders)
		{
			dataArray.push_back(SerializeHeader(header));
		}
		carEntry["data"] = dataArray;

		outputArray.push_back(carEntry);

		std::ofstream file(m_FilePath.c_str(), std::ios::out | std::ios::binary);
		if (file.is_open())
		{
			file << outputArray.dump(m_PrettyPrint ? 2 : 0);
			file.close();
		}
		else
		{
			Logger::GetLogger()->Log(L"[JsonManager] Failed to open JSON file for writing: " + m_FilePath);
		}
	}
}

