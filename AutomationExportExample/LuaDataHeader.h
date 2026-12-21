#pragma once


#include "DataType.h"

struct LuaDataHeader
{

	LuaDataHeader(std::wstring title, std::wstring name, CSVDataType type, bool doNotTranslate = false) 
	{
		HeaderTitle = title;
		HeaderName = name;
		CSVDataType = type;
		DoNotTranslate = doNotTranslate;
		Precision = -1;
	}

	//void SetData(std::wstring data) { Data = data; }

	std::wstring HeaderTitle;
	std::wstring HeaderName;
	CSVDataType CSVDataType;
	bool DoNotTranslate;
	int Precision; // -1 = default (6 decimal places), >= 0 = use this precision

	//std::wstring Data;
};

