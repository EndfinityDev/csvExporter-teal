#include "stdafx.h"
#include "JsonManager.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <fstream>
#include <sstream>
#include <ctime>

JsonManager::JsonManager(std::wstring filepath, bool prettyPrint) :
	m_FilePath(filepath),
	m_PrettyPrint(prettyPrint),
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

void JsonManager::Save(const std::vector<LuaDataHeader>& luaDataHeaders) const
{
	json output;
	output["car_name"] = StringConverter::to_utf8string(m_ExportManager->GetCarName());
	output["exporter_version"] = BUILD_DATE_INT;
	output["export_format"] = "json";

	json dataArray = json::array();
	for (const auto& header : luaDataHeaders)
	{
		dataArray.push_back(SerializeHeader(header));
	}
	output["data"] = dataArray;

	std::ofstream file(m_FilePath.c_str(), std::ios::out | std::ios::binary);
	if (file.is_open())
	{
		if (m_PrettyPrint)
		{
			file << output.dump(2);
		}
		else
		{
			file << output.dump(0);
		}
		file.close();
	}
	else
	{
		Logger::GetLogger()->Log(L"[JsonManager] Failed to open JSON file for writing: " + m_FilePath);
	}
}

