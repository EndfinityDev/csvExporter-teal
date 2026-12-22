#include "stdafx.h"

#include "DataType.h"

const std::unordered_map<std::wstring, CSVDataType> CSVDataTypeMap = {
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

CSVDataType ParseDataType(std::wstring inString)
{
	auto& iterator = CSVDataTypeMap.find(inString);
	if (iterator != CSVDataTypeMap.end())
	{
		return iterator->second;
	}
	return CSVDataType::UNKNOWN;

	/*
	if (inString == L"DataType_String")
		return DataType_String;
	else if (inString == L"DataType_Float")
		return DataType_Float;
	else if (inString == L"DataType_ExporterVersion")
		return DataType_ExporterVersion;
	else if (inString == L"DataType_CarName")
		return DataType_CarName;
	else
		return DataType_Unknown;
	*/
}