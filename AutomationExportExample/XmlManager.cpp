#include "stdafx.h"
#include "XmlManager.h"

#include <fstream>
#include <sstream>
#include "MessageBoxManager.h"
#include "FileUtils.h"

XmlManager::XmlManager(std::wstring filepath, bool prettyPrint, bool requireSameHeader) :
	m_FilePath(filepath),
	m_PrettyPrint(prettyPrint),
	m_RequireSameHeader(requireSameHeader),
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

std::wstring XmlManager::BuildHeaderKeyString(const std::vector<LuaDataHeader>& luaDataHeaders) const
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

bool XmlManager::CheckSameHeader(const std::wstring& headerKeyString) const
{
	// Read existing file and extract the first <data key="..."> attributes to compare
	std::wstring content;
	if (!FileUtils::ReadTextFile(m_FilePath, content))
		return false;

	std::wistringstream stream(content);

	// Parse keys from the first <car> block only
	bool inFirstCar = false;
	bool carClosed = false;
	std::wstring existingKeys;
	std::wstring line;
	int dataCount = 0;

	while (!carClosed && std::getline(stream, line))
	{
		// Strip BOM if present (should already be handled by ReadTextFile, but be defensive)
		const wchar_t UTF8Bom = L'\xFEFF';
		if (!line.empty() && line[0] == UTF8Bom)
			line.erase(0, 1);

		if (line.find(L"<car ") != std::wstring::npos || line.find(L"<car>") != std::wstring::npos)
		{
			inFirstCar = true;
			continue;
		}

		if (inFirstCar && line.find(L"</car>") != std::wstring::npos)
		{
			carClosed = true;
			break;
		}

		if (inFirstCar)
		{
			// Extract key attribute from <data key="..." ...>
			size_t keyPos = line.find(L"key=\"");
			if (keyPos != std::wstring::npos)
			{
				size_t start = keyPos + 5;
				size_t end = line.find(L'\"', start);
				if (end != std::wstring::npos)
				{
					if (dataCount > 0)
						existingKeys += L",";
					existingKeys += line.substr(start, end - start);
					dataCount++;
				}
			}
		}
	}

	return existingKeys == headerKeyString;
}

void XmlManager::WriteCarElement(std::wostream& file, const std::vector<LuaDataHeader>& luaDataHeaders) const
{
	// Write a single <car> element
	file << L"<car";
	file << L" name=\"" << EscapeXml(m_ExportManager->GetCarName()) << L"\"";
	file << L" exporter_version=\"" << BUILD_DATE_INT << L"\"";
	file << L" export_format=\"xml\">";
	if (m_PrettyPrint) file << L"\n";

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

	file << L"</car>";
	if (m_PrettyPrint) file << L"\n";
}

void XmlManager::Save(const std::vector<LuaDataHeader>& luaDataHeaders) const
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
					L"The exported XML header does not match the existing file header",
					L"Failed to write XML");
				return;
			}
		}

		// Append: read existing content, insert new <car> before closing </cars>
		std::wstring content;
		if (!FileUtils::ReadTextFile(m_FilePath, content))
		{
			Logger::GetLogger()->Log(L"[XmlManager] Failed to read existing XML file for appending: " + m_FilePath);
			return;
		}

		// Find the last </cars> and insert our <car> element before it
		size_t closePos = content.rfind(L"</cars>");
		if (closePos == std::wstring::npos)
		{
			Logger::GetLogger()->Log(L"[XmlManager] Existing XML file has no </cars> closing tag, cannot append: " + m_FilePath);
			return;
		}

		std::wostringstream newContent;
		// Write everything up to </cars>
		newContent << content.substr(0, closePos);
		// Write the new car element
		WriteCarElement(newContent, luaDataHeaders);
		// Write the closing tag
		newContent << L"</cars>\n";

		// Rewrite the file, matching the encoding of the existing file
		TextFileEncoding existingEncoding = FileUtils::DetectTextFileEncoding(m_FilePath);
		if (!FileUtils::WriteTextFile(m_FilePath, newContent.str(), existingEncoding, false))
		{
			Logger::GetLogger()->Log(L"[XmlManager] Failed to open XML file for writing: " + m_FilePath);
		}
	}
	else if (att == FILE_ATTRIBUTE_DIRECTORY)
	{
		Logger::GetLogger()->Log(L"[XmlManager] Export path is a directory, cannot write XML: " + m_FilePath);
	}
	else
	{
		// New file — create with <cars> root wrapper
		std::wostringstream newContent;

		// Write XML declaration
		newContent << L"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
		newContent << L"<cars>\n";

		// Write the car element
		WriteCarElement(newContent, luaDataHeaders);

		// Close root element
		newContent << L"</cars>\n";

		TextFileEncoding newFileEncoding = m_ExportManager->GetWriteUTF8BOM() ? TextFileEncoding::Utf8WithBom : TextFileEncoding::Utf8;
		if (!FileUtils::WriteTextFile(m_FilePath, newContent.str(), newFileEncoding, false))
		{
			Logger::GetLogger()->Log(L"[XmlManager] Failed to open XML file for writing: " + m_FilePath);
		}
	}
}

