#pragma once
#include <string>
#include <vector>
#include <fstream>
#include "StringConverter.h"

class FileUtils
{
public:
	// Reads a text file, auto-detecting the encoding:
	// a leading UTF-8 BOM means UTF-8, otherwise the file is treated as UTF-16LE (legacy format).
	static bool ReadTextFile(const std::wstring& path, std::wstring& outContent)
	{
		std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
		if (!file.is_open())
			return false;

		std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		file.close();

		outContent.clear();
		if (bytes.size() >= 3 &&
			(unsigned char)bytes[0] == 0xEF && (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF)
		{
			outContent = StringConverter::to_wstring(bytes.substr(3));
		}
		else
		{
			// Legacy format: UTF-16LE (wchar_t-sized units, little-endian on Windows)
			size_t wcharCount = bytes.size() / sizeof(wchar_t);
			outContent.assign(reinterpret_cast<const wchar_t*>(bytes.data()), wcharCount);
		}
		return true;
	}

	// Returns true if the file starts with a UTF-8 BOM (EF BB BF)
	static bool FileStartsWithUtf8Bom(const std::wstring& path)
	{
		std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
		if (!file.is_open())
			return false;

		char bom[3] = { 0, 0, 0 };
		file.read(bom, 3);
		return file.gcount() == 3 &&
			(unsigned char)bom[0] == 0xEF && (unsigned char)bom[1] == 0xBB && (unsigned char)bom[2] == 0xBF;
	}

	// Writes text content. When utf8WithBom is true the file is written as UTF-8
	// (with a BOM if this is a new file), otherwise as legacy UTF-16LE.
	static bool WriteTextFile(const std::wstring& path, const std::wstring& content, bool utf8WithBom, bool append)
	{
		std::ofstream file(path.c_str(), std::ios::out | std::ios::binary | (append ? std::ios::app : std::ios::trunc));
		if (!file.is_open())
			return false;

		if (utf8WithBom)
		{
			if (!append)
			{
				file.write("\xEF\xBB\xBF", 3);
			}
			std::string utf8 = StringConverter::to_utf8string(content);
			if (!utf8.empty())
			{
				file.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
			}
		}
		else
		{
			if (!content.empty())
			{
				file.write(reinterpret_cast<const char*>(content.data()), static_cast<std::streamsize>(content.size() * sizeof(wchar_t)));
			}
		}

		file.close();
		return true;
	}

	static std::wstring SanitizeFileNameWithExtension(std::wstring filename, const std::wstring& defaultExtension)
	{
		size_t filenameSize = filename.size();

		for (size_t i = filenameSize; i > 0; i--)
		{
			if (filename[i - 1] != L' ')
				break;
			filename[i - 1] = L'\0'; // Remove trailing whitespaces by replacing them with a null terminator
		}

		std::wstring sanitizedName = L"";
		bool startOfString = true;

		for (size_t i = 0; i < filenameSize; i++)
		{
			wchar_t currentChar = filename[i];

			if (currentChar == L' ' && startOfString)
				continue;
			else
				startOfString = false;

			//if (currentChar == L'\\' || currentChar == L'\'' || currentChar == L'"' || currentChar == L'/')
			//	return false;

			sanitizedName += currentChar;
		}

		bool hasExtension = false;
		for (size_t i = 1; i < sanitizedName.size(); i++)
		{
			if (sanitizedName[i] == L'.')
			{
				hasExtension = true;
				break;
			}
		}

		if (!hasExtension)
		{
			sanitizedName += defaultExtension;
		}

		return sanitizedName;
	}

	static void SanitizeFileNameIllegalCharacters(std::wstring* inOutFilename, const std::wstring& illegalCharacters)
	{
		if (inOutFilename->empty())
		{
			*inOutFilename = L"_";
			return;
		}

		for (std::wstring::iterator i = inOutFilename->begin(); i < inOutFilename->end(); i++)
		{
			if (illegalCharacters.find(*i) != std::wstring::npos)
			{
				*i = L'_';
			}
		}

		if (inOutFilename->size() > 1)
		{
			while ((*inOutFilename)[inOutFilename->size() - 1] == L' ')
			{
				inOutFilename->resize(inOutFilename->size() - 1);

				if (inOutFilename->size() < 2)
				{
					if ((*inOutFilename)[0] == L' ')
						*inOutFilename = L"_";

					break;
				}
			}
		}
		else
		{
			if ((*inOutFilename)[0] == L' ')
			{
				*inOutFilename = L"_";
			}
		}
	}
};