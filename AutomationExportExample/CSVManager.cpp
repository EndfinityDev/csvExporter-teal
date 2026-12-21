#include "CSVManager.h"

#include "stdafx.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

#include <ctime>

#include "BuildDate.h"
#include "MessageBoxManager.h"
#include "StringConverter.h"

CSVManager::CSVManager(std::wstring filepath, std::wstring delimiter, bool requireSameHeader) :
	m_FilePath(filepath),
	m_Delimiter(delimiter),
	m_RequireSameHeader(requireSameHeader),
	m_ExportManager(AuExpManager::GetInstance())
{
}

/*
void CSVManager::AddData(const LuaData& data)
{
	if (VerifyHeaders(data))
	{
		m_Data.push_back(data);
	}
	else
	{
		throw "Non-matching headers encountered";
	}
}
*/

std::wstring CSVManager::BuildCSVHeaderString(std::vector<LuaDataHeader>& luaDataHeaders, const std::locale& locale) const
{
	std::wstringstream stringStream;
	stringStream.imbue(locale);

	size_t dataCount = luaDataHeaders.size();
	for (size_t i = 0; i < dataCount; i++)
	{
		if (i > 0)
			stringStream << m_Delimiter;

		stringStream << luaDataHeaders[i].HeaderTitle;
	}
	return stringStream.str();
}

void CSVManager::WriteData(std::wofstream& outputFile, std::vector<LuaDataHeader>& luaDataHeaders) const
{
	outputFile << L"\n";
	//std::wstringstream stringStream;
	size_t dataCount = luaDataHeaders.size();
	for (size_t i = 0; i < dataCount; i++)
	{
		if (i > 0)
			outputFile << m_Delimiter;

		const LuaDataHeader& data = luaDataHeaders[i];
		switch (data.CSVDataType)
		{
		case CSVDataType::STRING:
		{
			std::wstring string = L"???";
			m_ExportManager->TryGetStringData(data.HeaderName, string);
			if (!data.DoNotTranslate)
			{
				m_ExportManager->GetTranslation(&string);
			}
			WriteQuotedValue(outputFile, string);
		}
			break;
		case CSVDataType::FLOAT:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
			{
				wchar_t buf[64];
				int precision = data.Precision >= 0 ? data.Precision : 6;
				swprintf_s(buf, 64, L"%.*f", precision, num);
				outputFile << buf;
			}
			else
			{
				outputFile << L"???";
			}
		}
			break;
		case CSVDataType::CAR_NAME:
			WriteQuotedValue(outputFile, m_ExportManager->GetCarName());
			break;
		case CSVDataType::INTEGER:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
			{
				outputFile << static_cast<long long>(num);
			}
			else
			{
				outputFile << L"???";
			}
		}
			break;
		case CSVDataType::BOOL:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
			{
				outputFile << (num != 0.0f ? L"TRUE" : L"FALSE");
			}
			else
			{
				outputFile << L"???";
			}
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
				wchar_t buf[64];
				size_t len = wcsftime(buf, 64, L"%Y-%m-%dT%H:%M:%S", &tm);
				if (len > 0)
				{
					outputFile << buf;
				}
				else
				{
					outputFile << L"???";
				}
			}
			else
			{
				outputFile << L"???";
			}
		}
			break;
		case CSVDataType::EXPORTER_VERSION:
			outputFile << BUILD_DATE_INT;
			break;
		default:
			Logger::GetLogger()->Log(L"[CSVManager] Encountered unknown CSV data type");
			// error out
			break;
		}
	}
}

void CSVManager::Save(std::vector<LuaDataHeader>& luaDataHeaders) const
{
	std::wstring localeName = m_ExportManager->GetLocale();
	std::locale locale;
	if (!localeName.empty())
	{
		try
		{
			std::string localeNameA = StringConverter::to_utf8string(localeName);
			std::locale baseLocale(localeNameA);
			locale = std::locale(baseLocale, new std::codecvt_utf8_utf16<wchar_t>);
		}
		catch (const std::runtime_error&)
		{
			Logger::GetLogger()->Log(L"[CSVManager] Failed to set CSV file locale. Using default");
		}
	}

	DWORD att = GetFileAttributes(m_FilePath.c_str());
	if (att != INVALID_FILE_ATTRIBUTES && att != FILE_ATTRIBUTE_DIRECTORY)
	{
		// check headers
		if (m_RequireSameHeader)
		{
			std::wstring headerString = BuildCSVHeaderString(luaDataHeaders, locale);
			bool isSameHeader = CheckSameHeader(headerString);
			if (!isSameHeader)
			{
				// error out
				MessageBoxManager::ShowMessageBox(L"The exported CSV header does not match the existing file header", L"Failed to write CSV");
				return;
			}
		}

		std::wofstream outputFile(m_FilePath, std::ios::app | std::ios::binary);
		outputFile.imbue(locale);

		WriteData(outputFile, luaDataHeaders);
		outputFile.close();

	}
	else if (att == FILE_ATTRIBUTE_DIRECTORY)
	{
		Logger::GetLogger()->Log(L"[CSVManager] Export path is a directory, cannot write CSV: " + m_FilePath);
	}
	else
	{
		//make new file safely
		std::wstring headerString = BuildCSVHeaderString(luaDataHeaders, locale);
		std::wofstream outputFile(m_FilePath, std::ios::out | std::ios::binary);
		outputFile.imbue(locale);
		WriteHeader(outputFile, headerString);
		WriteData(outputFile, luaDataHeaders);
		outputFile.close();
	}
}

bool CSVManager::CheckSameHeader(const std::wstring& headerString) const
{
	std::wifstream readFileStream(m_FilePath.c_str(), std::ios::in | std::ios::binary);
	bool isSameHeader = false;

	std::wstring firstLine;
	if (std::getline(readFileStream, firstLine)) {
		if (!firstLine.empty() && firstLine.back() == L'\r') {
			firstLine.pop_back();
		}

		const wchar_t UTF8Bom = L'\xFEFF';
		if (!firstLine.empty() && firstLine[0] == UTF8Bom) {
			firstLine.erase(0, 1);
		}
		isSameHeader = firstLine == headerString;
	}

	readFileStream.close();
	return isSameHeader;
}

void CSVManager::WriteQuotedValue(std::wofstream& outputFile, const std::wstring& value) const
{
	bool needsQuoting = false;
	for (wchar_t c : value)
	{
		if (c == L'"' || c == L'\n' || c == L'\r' ||
			(m_Delimiter.length() > 0 && m_Delimiter.find(c) != std::wstring::npos))
		{
			needsQuoting = true;
			break;
		}
	}
	if (needsQuoting)
	{
		outputFile << L'"';
		for (wchar_t c : value)
		{
			if (c == L'"') outputFile << L"\"\""; // escape double quotes by doubling them
			else outputFile << c;
		}
		outputFile << L'"';
	}
	else
	{
		outputFile << value;
	}
}

