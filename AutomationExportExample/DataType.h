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

static const std::unordered_map<std::wstring, CSVDataType> CSVDataTypeMap = {
	{ L"DataType_String", CSVDataType::STRING },
	{ L"DataType_Float", CSVDataType::FLOAT },
	{ L"DataType_Integer", CSVDataType::INTEGER },
	{ L"DataType_Bool", CSVDataType::BOOL },
	{ L"DataType_DateTime", CSVDataType::DATETIME },
	{ L"DataType_ExporterVersion", CSVDataType::EXPORTER_VERSION },
	{ L"DataType_CarName", CSVDataType::CAR_NAME },
	{ L"string", CSVDataType::STRING },
	{ L"float", CSVDataType::FLOAT },
	{ L"integer", CSVDataType::INTEGER },
	{ L"boolean", CSVDataType::BOOL },
	{ L"datetime", CSVDataType::DATETIME },
	{ L"exporter_version", CSVDataType::EXPORTER_VERSION },
	{ L"car_name", CSVDataType::CAR_NAME },
};

CSVDataType ParseDataType(std::wstring inString);