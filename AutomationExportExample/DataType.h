#pragma once
#include <string>
#include <unordered_map>

enum class CSVDataType : uint8_t
{
	UNKNOWN,

	STRING,
	FLOAT,
	INTEGER,
	BOOL,
	DATETIME,
	EXPORTER_VERSION,
	CAR_NAME
};

extern const std::unordered_map<std::wstring, CSVDataType> CSVDataTypeMap;

CSVDataType ParseDataType(std::wstring inString);