#include "CSVManager.h"

#include "stdafx.h"

#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include <codecvt>
#undef _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING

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
			outputFile << string;
		}
			break;
		case CSVDataType::FLOAT:
		{
			float num;
			if (m_ExportManager->TryGetFloatData(data.HeaderName, &num))
			{
				outputFile << std::to_wstring(num);
			}
			else
			{
				outputFile << L"???";
			}
		}
			break;
		case CSVDataType::CAR_NAME:
			outputFile << m_ExportManager->GetCarName();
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

