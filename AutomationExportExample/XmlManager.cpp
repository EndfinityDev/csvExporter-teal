#include "stdafx.h"
#include "XmlManager.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <fstream>
#include <sstream>

XmlManager::XmlManager(std::wstring filepath, bool prettyPrint) :
	m_FilePath(filepath),
	m_PrettyPrint(prettyPrint),
	m_ExportManager(AuExpManager::GetInstance())
{
}

std::wstring XmlManager::EscapeXml(const std::wstring& value) const
{
	std::wstring result;
	result.reserve(value.size());
	for (wchar_t c : value)
	{
		switch (c)
		{
		case L'<': result += L"&lt;"; break;
		case L'>': result += L"&gt;"; break;
		case L'&': result += L"&amp;"; break;
		case L'"': result += L"&quot;"; break;
		case L'\'': result += L"&apos;"; break;
		default: result += c; break;
		}
	}
	return result;
}

void XmlManager::Save(const std::vector<LuaDataHeader>& luaDataHeaders) const
{
	std::wofstream file(m_FilePath.c_str(), std::ios::out | std::ios::binary);
	if (!file.is_open())
	{
		Logger::GetLogger()->Log(L"[XmlManager] Failed to open XML file for writing: " + m_FilePath);
		return;
	}

	// Write XML declaration
	file << L"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";

	// Write root element
	file << L"<car";
	file << L" name=\"" << EscapeXml(m_ExportManager->GetCarName()) << L"\"";
	file << L" exporter_version=\"" << BUILD_DATE_INT << L"\"";
	file << L" export_format=\"xml\">";
	if (m_PrettyPrint) file << L"\n";

	// Write each data entry
	for (const auto& header : luaDataHeaders)
	{
		file << L"  <data key=\"" << EscapeXml(header.HeaderName) << L"\" type=\"";

		switch (header.CSVDataType)
		{
		case CSVDataType::STRING:
		{
			std::wstring value = L"???";
			m_ExportManager->TryGetStringData(header.HeaderName, value);
			if (!header.DoNotTranslate)
			{
				m_ExportManager->GetTranslation(&value);
			}
			file << L"string\">" << EscapeXml(value) << L"</data>";
		}
			break;
		case CSVDataType::FLOAT:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(header.HeaderName, &num))
			{
				wchar_t buf[64];
				int precision = header.Precision >= 0 ? header.Precision : 6;
				swprintf_s(buf, 64, L"%.*f", precision, num);
				file << L"float\">" << buf << L"</data>";
			}
			else
			{
				file << L"float\">null</data>";
			}
		}
			break;
		case CSVDataType::INTEGER:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(header.HeaderName, &num))
			{
				file << L"integer\">" << static_cast<long long>(num) << L"</data>";
			}
			else
			{
				file << L"integer\">null</data>";
			}
		}
			break;
		case CSVDataType::BOOL:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(header.HeaderName, &num))
			{
				file << L"boolean\">" << (num != 0.0f ? L"true" : L"false") << L"</data>";
			}
			else
			{
				file << L"boolean\">null</data>";
			}
		}
			break;
		case CSVDataType::DATETIME:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(header.HeaderName, &num))
			{
				time_t rawTime = static_cast<time_t>(num);
				std::tm tm;
				localtime_s(&tm, &rawTime);
				wchar_t buf[64];
				size_t len = wcsftime(buf, 64, L"%Y-%m-%dT%H:%M:%S", &tm);
				if (len > 0)
				{
					file << L"datetime\">" << buf << L"</data>";
				}
				else
				{
					file << L"datetime\">null</data>";
				}
			}
			else
			{
				file << L"datetime\">null</data>";
			}
		}
			break;
		case CSVDataType::CAR_NAME:
			file << L"car_name\">" << EscapeXml(m_ExportManager->GetCarName()) << L"</data>";
			break;
		case CSVDataType::EXPORTER_VERSION:
			file << L"exporter_version\">" << BUILD_DATE_INT << L"</data>";
			break;
		default:
			file << L"unknown\">unknown</data>";
			break;
		}

		if (m_PrettyPrint) file << L"\n";
	}

	// Close root element
	file << L"</car>\n";

	file.close();
}

