#pragma once
#include <string>
#include <vector>
#include <fstream>
#include "StringConverter.h"

// Text file encodings supported by the exporter.
// New files are only ever written as Utf8WithBom or Utf8; Utf16Le exists solely to
// preserve the encoding of legacy files when appending to them.
enum class TextFileEncoding
{
	Utf8WithBom, // UTF-8 with a leading BOM (Excel-friendly)
	Utf8,        // UTF-8 without BOM (the original csvExporter 2 format)
	Utf16Le      // UTF-16 little-endian (legacy files only)
};

class FileUtils
{
public:
	// Detects the encoding of an existing text file:
	// a leading UTF-8 BOM means UTF-8 with BOM, a high ratio of NUL bytes means
	// UTF-16LE (ASCII text in UTF-16LE has a NUL at every other byte position),
	// everything else is treated as UTF-8 without BOM.
	static TextFileEncoding DetectTextFileEncoding(const std::wstring& path)
	{
		std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
		if (!file.is_open())
			return TextFileEncoding::Utf8;

		std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		file.close();

		return DetectEncodingFromBytes(bytes);
	}

	// Reads a text file, auto-detecting the encoding (see DetectTextFileEncoding).
	static bool ReadTextFile(const std::wstring& path, std::wstring& outContent)
	{
		std::ifstream file(path.c_str(), std::ios::in | std::ios::binary);
		if (!file.is_open())
			return false;

		std::string bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		file.close();

		outContent.clear();
		switch (DetectEncodingFromBytes(bytes))
		{
		case TextFileEncoding::Utf8WithBom:
			outContent = StringConverter::to_wstring(bytes.substr(3));
			break;
		case TextFileEncoding::Utf16Le:
		{
			// wchar_t-sized units, little-endian on Windows
			size_t wcharCount = bytes.size() / sizeof(wchar_t);
			outContent.assign(reinterpret_cast<const wchar_t*>(bytes.data()), wcharCount);
			break;
		}
		default:
			outContent = StringConverter::to_wstring(bytes);
			break;
		}
		return true;
	}

	// Writes text content in the given encoding. Utf8WithBom prepends a BOM for new
	// files (appends never add one). Utf16Le is only used to keep appending to legacy
	// UTF-16LE files consistent; new files are never written in that encoding.
	static bool WriteTextFile(const std::wstring& path, const std::wstring& content, TextFileEncoding encoding, bool append)
	{
		std::ofstream file(path.c_str(), std::ios::out | std::ios::binary | (append ? std::ios::app : std::ios::trunc));
		if (!file.is_open())
			return false;

		if (encoding == TextFileEncoding::Utf16Le)
		{
			if (!content.empty())
			{
				file.write(reinterpret_cast<const char*>(content.data()), static_cast<std::streamsize>(content.size() * sizeof(wchar_t)));
			}
		}
		else
		{
			if (encoding == TextFileEncoding::Utf8WithBom && !append)
			{
				file.write("\xEF\xBB\xBF", 3);
			}
			std::string utf8 = StringConverter::to_utf8string(content);
			if (!utf8.empty())
			{
				file.write(utf8.data(), static_cast<std::streamsize>(utf8.size()));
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

private:
	// Detects the encoding from already-read file bytes (see DetectTextFileEncoding).
	static TextFileEncoding DetectEncodingFromBytes(const std::string& bytes)
	{
		if (bytes.size() >= 3 &&
			(unsigned char)bytes[0] == 0xEF && (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF)
		{
			return TextFileEncoding::Utf8WithBom;
		}

		// NUL-byte sniffing: sample up to 8 KiB. ASCII text in UTF-16LE is ~50% NUL
		// bytes, plain UTF-8 (or ANSI) text is ~0%. A 25% threshold is far above
		// anything UTF-8 data produces, yet catches UTF-16LE with mixed non-ASCII.
		if (!bytes.empty())
		{
			size_t sampleSize = bytes.size() < 8192 ? bytes.size() : 8192;
			size_t nulCount = 0;
			for (size_t i = 0; i < sampleSize; i++)
			{
				if ((unsigned char)bytes[i] == 0x00)
					nulCount++;
			}

			if (nulCount * 4 > sampleSize)
				return TextFileEncoding::Utf16Le;
		}

		return TextFileEncoding::Utf8;
	}
};