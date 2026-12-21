/************************************************* *
** Copyright(c) 2019 -- Camshaft Software PTY LTD
** All Rights Reserved
************************************************** */


#include "stdafx.h"
#include <ShlObj.h>

#ifndef CSVE_ALRILMA_BUILD
#include "..\Include\AuCarExportDLL.h"
#else
#include "..\Include\AuCarExportDLL_AlRilma.h"
#endif

#if defined(_M_X64) || defined(_M_AMD64)
	#define ARCHITECTURE_x64
#endif

#include "BuildDate.h"
#include "ExportManager.h"
#include "VersionChecker.h"
#include "ExportPrefs.h"
#include "ExportCustomParamsManager.h"
#include "UiTranslations.h"
#include "PreviewSettings.h"

//Gets the plugin name, to be displayed in the drop-down list of available plugins
AuCarExpErrorCode AuCarExportDLL::GetExporterName(AuCarExpArray<wchar_t>& name, wchar_t const* locale)
{
	UiTranslations::Initialize();
	std::wstring lang = UiTranslations::ExtractLanguageFromLocale(locale);

	// Try to get translated plugin name, fall back to English, then default
	std::wstring transName = UiTranslations::Get(L"plugin_name", L"CSVExporter Teal");
	wcscpy_s(name.GetData(), name.GetCount(), transName.c_str());
	return AuCarExpErrorCode_Success;
}

//Gets the plugin version number
//This is for display in the UI only (to help when users report bugs, etc.). Automation does nothing else with this information.
AuCarExpErrorCode AuCarExportDLL::GetExporterVersion(unsigned int* VersionNumber)
{
	//*VersionNumber = EXPVERSION;
	*VersionNumber = BUILD_DATE_INT;

#ifdef ARCHITECTURE_x64
	VersionChecker::RunVersionCheck();
#endif
	return AuCarExpErrorCode_Success;
}

//Gets the number of user-supplied strings that the plugin will be requesting
AuCarExpErrorCode AuCarExportDLL::GetRequiredStringDataCount(unsigned int* retCount)
{
	Logger::CreateLogger(L"CSVExporterTeal-PreInit.log", true);
	Logger::GetLogger()->Log(L"GetRequiredStringDataCount");

	*retCount = ExporterStringData_Count;

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring exportParamDir = path + AuExpManager::APPDATA_EXPORTER_DIR + L"\\UserFiles\\.ExportParams";
		ExportCustomParamsGroup exportParams = ExportCustomParamsManager::LoadParameterJSONs(exportParamDir, false, false);
		*retCount += exportParams.StringParams.size();
	}

	Logger::FreeLogger();
	return AuCarExpErrorCode_Success;
}

//Gets the user-supplied string information
AuCarExpErrorCode AuCarExportDLL::GetRequiredStringData(AuCarExpArray<AuCarExpUIStringData>& stringData, wchar_t const* locale)
{
	Logger::CreateLogger(L"CSVExporterTeal-PreInit.log", false);
	Logger::GetLogger()->Log(L"GetRequiredStringData");

	UiTranslations::Initialize();
	std::wstring lang = UiTranslations::ExtractLanguageFromLocale(locale);

	unsigned int stringDataCount = ExporterStringData_Count;

	ExportPrefs prefs = ExportPrefs::LoadFromFile();

	wcscpy_s(stringData[ExporterStringData_FileName].Label, UiTranslations::Get(L"file_name", L"File Name").c_str());
	wcscpy_s(stringData[ExporterStringData_FileName].ToolTip, UiTranslations::Get(L"file_name_tooltip", L"The .csv/.json/.xml file the data will be put into").c_str());
	wcscpy_s(stringData[ExporterStringData_FileName].Value, L"[PlayerName] [PlatformName] [TrimName]");

	wcscpy_s(stringData[ExporterStringData_CSVDelimiter].Label, UiTranslations::Get(L"csv_delimiter", L"CSV Delimiter").c_str());
	wcscpy_s(stringData[ExporterStringData_CSVDelimiter].ToolTip, UiTranslations::Get(L"csv_delimiter_tooltip", L"The character(s) to use as the delimiter for columns of data").c_str());
	wcscpy_s(stringData[ExporterStringData_CSVDelimiter].Value, prefs.Delimiter);

	wcscpy_s(stringData[ExporterStringData_LuaFileName].Label, UiTranslations::Get(L"lua_file", L"Lua File").c_str());
	wcscpy_s(stringData[ExporterStringData_LuaFileName].ToolTip, UiTranslations::Get(L"lua_file_tooltip", L"The name of the Lua code file in the CSVExporter Teal user data folder. A .lua extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. \"*\" can be used to inject the default file into the order").c_str());
	wcscpy_s(stringData[ExporterStringData_LuaFileName].Value, prefs.LuaFile);

	wcscpy_s(stringData[ExporterStringData_DataJSONFileName].Label, UiTranslations::Get(L"dataset_file", L"Dataset File").c_str());
	wcscpy_s(stringData[ExporterStringData_DataJSONFileName].ToolTip, UiTranslations::Get(L"dataset_file_tooltip", L"The name of the dataset JSON file in the CSVExporter Teal user data folder. A .json extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. \"*\" can be used to inject the default file into the order").c_str());
	wcscpy_s(stringData[ExporterStringData_DataJSONFileName].Value, prefs.DataFile);

	wcscpy_s(stringData[ExporterStringData_TranslationsJSONFileName].Label, UiTranslations::Get(L"translations_file", L"Translations File").c_str());
	wcscpy_s(stringData[ExporterStringData_TranslationsJSONFileName].ToolTip, UiTranslations::Get(L"translations_file_tooltip", L"The name of the translations JSON file in the CSVExporter Teal user data folder. A .json extension is added automatically if one is not provided. The default file is used if left blank. Multiple files names can be provided separated by commas, they will be loaded in the provided order. \"*\" can be used to inject the default file into the order").c_str());
	wcscpy_s(stringData[ExporterStringData_TranslationsJSONFileName].Value, prefs.TranslationsFile);

	wcscpy_s(stringData[ExporterStringData_Locale].Label, UiTranslations::Get(L"locale", L"Locale").c_str());
	wcscpy_s(stringData[ExporterStringData_Locale].ToolTip, UiTranslations::Get(L"locale_tooltip", L"The system locale to use for data and text formatting. Can be used along with a custom delimiter to export decimal point numbers with commas as delimiters. Examples: en-US, en-GB, ru-RU").c_str());
	wcscpy_s(stringData[ExporterStringData_Locale].Value, prefs.Locale);

	wcscpy_s(stringData[ExporterStringData_OutputFormat].Label, UiTranslations::Get(L"output_format", L"Output Format").c_str());
	wcscpy_s(stringData[ExporterStringData_OutputFormat].ToolTip, UiTranslations::Get(L"output_format_tooltip", L"The output file format: csv, json, or xml").c_str());
	wcscpy_s(stringData[ExporterStringData_OutputFormat].Value, prefs.OutputFormat);

	Logger::GetLogger()->Log(L"GetRequiredStringData: Loading prefs data");

	ExportCustomParamsGroup exportParams;
	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring exportParamDir = path + AuExpManager::APPDATA_EXPORTER_DIR + L"\\UserFiles\\.ExportParams";
		exportParams = ExportCustomParamsManager::LoadParameterJSONs(exportParamDir, false, false);
	}

	std::unordered_map<std::wstring, std::wstring> exportParamSaveTable =
		ExportCustomStringParamPrefs::ToWStringMap(ExportCustomStringParamPrefs::LoadFromFile(AuExpManager::APPDATA_EXPORTER_PREFS_DIR));

	Logger::GetLogger()->Log(L"GetRequiredStringData: Gathered " + std::to_wstring(exportParams.StringParams.size()) + L" parameters from prefs file");
	for (int i = 0; i < exportParams.StringParams.size(); i++)
	{
		wcscpy_s(stringData[ExporterStringData_Count + i].Label, exportParams.StringParams[i].Label.c_str());
		wcscpy_s(stringData[ExporterStringData_Count + i].ToolTip, exportParams.StringParams[i].Tooltip.c_str());
		wcscpy_s(stringData[ExporterStringData_Count + i].Value, exportParams.StringParams[i].Value.c_str());
		if (!exportParams.StringParams[i].AllowSavingToPrefs)
		{
			continue;
		}
		auto iterator = exportParamSaveTable.find(exportParams.StringParams[i].LuaName);
		if (iterator != exportParamSaveTable.end())
		{
			wcscpy_s(stringData[ExporterStringData_Count + i].Value, iterator->second.c_str());
		}
	}

	Logger::FreeLogger();
	return AuCarExpErrorCode_Success;
}

//Gets the number of user-supplied booleans that the plugin will be requesting
AuCarExpErrorCode AuCarExportDLL::GetRequiredBoolDataCount(unsigned int* retCount)
{
	*retCount = ExporterBoolData_Count;
	Logger::CreateLogger(L"CSVExporterTeal-PreInit.log", false);
	Logger::GetLogger()->Log(L"GetRequiredBoolDataCount");

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring exportParamDir = path + AuExpManager::APPDATA_EXPORTER_DIR + L"\\UserFiles\\.ExportParams";
		ExportCustomParamsGroup exportParams = ExportCustomParamsManager::LoadParameterJSONs(exportParamDir, false, false);
		*retCount += exportParams.BoolParams.size();
	}
	Logger::FreeLogger();
	return AuCarExpErrorCode_Success;
}

//Gets the user-supplied boolean information
AuCarExpErrorCode AuCarExportDLL::GetRequiredBoolData(AuCarExpArray<AuCarExpUIBoolData>& boolData, wchar_t const* locale)
{
	Logger::CreateLogger(L"CSVExporterTeal-PreInit.log", false);
	Logger::GetLogger()->Log(L"GetRequiredBoolData");

	UiTranslations::Initialize();

	unsigned int boolDataCount = ExporterBoolData_Count;

	ExportPrefs prefs = ExportPrefs::LoadFromFile();

	wcscpy_s(boolData[ExporterBoolData_RequireSameHeader].Label, UiTranslations::Get(L"require_same_header", L"Require Same Header").c_str());
	wcscpy_s(boolData[ExporterBoolData_RequireSameHeader].ToolTip, UiTranslations::Get(L"require_same_header_tooltip", L"If checked, when writing to an existing file with a mismatched header the exporter will show an error and skip writing. Otherwise it will append the data even if the headers don't match").c_str());
	boolData[ExporterBoolData_RequireSameHeader].Value = prefs.RequireSameHeader;

	wcscpy_s(boolData[ExporterBoolData_AutoOpenFolder].Label, UiTranslations::Get(L"auto_open_folder", L"Auto-Open Export Folder").c_str());
	wcscpy_s(boolData[ExporterBoolData_AutoOpenFolder].ToolTip, UiTranslations::Get(L"auto_open_folder_tooltip", L"If checked, automatically opens the Windows Explorer at the export folder after a successful export").c_str());
	boolData[ExporterBoolData_AutoOpenFolder].Value = prefs.AutoOpenFolder;


	ExportCustomParamsGroup exportParams;

	TCHAR path[MAX_PATH];
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		std::wstring exportParamDir = path + AuExpManager::APPDATA_EXPORTER_DIR + L"\\UserFiles\\.ExportParams";
		exportParams = ExportCustomParamsManager::LoadParameterJSONs(exportParamDir, false, true);
		boolDataCount += exportParams.BoolParams.size();
	}

	if (boolData.GetCount() != boolDataCount)
	{
		//Automation has not given us the number of items we asked for
		//(this should never happen)
		Logger::FreeLogger();
		return AuCarExpErrorCode_UnknownError;
	}

	Logger::GetLogger()->Log(L"GetRequiredBoolData: Loading prefs data");

	std::unordered_map<std::wstring, bool> exportParamSaveTable =
		ExportCustomBoolParamPrefs::ToWStringMap(ExportCustomBoolParamPrefs::LoadFromFile(AuExpManager::APPDATA_EXPORTER_PREFS_DIR));

	Logger::GetLogger()->Log(L"GetRequiredBoolData: Gathered " + std::to_wstring(exportParams.BoolParams.size()) + L" parameters from prefs file");

	for (int i = 0; i < exportParams.BoolParams.size(); i++)
	{
		wcscpy_s(boolData[ExporterBoolData_Count + i].Label, exportParams.BoolParams[i].Label.c_str());
		wcscpy_s(boolData[ExporterBoolData_Count + i].ToolTip, exportParams.BoolParams[i].Tooltip.c_str());
		boolData[ExporterBoolData_Count + i].Value = exportParams.BoolParams[i].Value;
		if (!exportParams.BoolParams[i].AllowSavingToPrefs)
		{
			continue;
		}
		auto iterator = exportParamSaveTable.find(exportParams.BoolParams[i].LuaName);
		if (iterator != exportParamSaveTable.end())
		{
			boolData[ExporterBoolData_Count + i].Value = iterator->second;
		}
	}

	Logger::FreeLogger();
	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::GetExportDirectory(AuCarExpArray<wchar_t>& retDir)
{

	//tell Automation which directory the plugin will be exporting files to (so this can be displayed in a message to the user):
	wcscpy_s(retDir.GetData(), retDir.GetCount(), AuExpManager::GetExportDirectory());

	//set the flags to none:
	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::BeginExport(const AuCarExpCarData* carData, AuCarExpArray<wchar_t>& retDir, unsigned int* retFlags)
{
	Logger::CreateLogger(L"CSVExporterTeal.log", true);
	Logger::GetLogger()->Log(L"BeginExport");
	AuExpManager::CreateInstance();
	AuCarExpErrorCode error = AuExpManager::GetInstance()->Init(carData);

	//tell Automation which directory the plugin will be exporting files to (so this can be displayed in a message to the user):
	wcscpy_s(retDir.GetData(), retDir.GetCount(), AuExpManager::GetInstance()->GetCarExportDirectory());

	//set the flags to none:
	*retFlags = AuCarExpExporterFlags_None;

	return error;
}

//Called after all data has been supplied to the export plugin, and all texture information has been finalised
AuCarExpErrorCode AuCarExportDLL::EndExport()
{
	//texture information is all good now, we can save the image files:
	AuExpManager::GetInstance()->SaveImages();
	AuExpManager::GetInstance()->EndExport();

	Logger::GetLogger()->Log(L"EndExport");
	return AuCarExpErrorCode_Success;
}

//Called after EndExport(), to give the plugin the chance to finish any threaded operations that may still be running
AuCarExpErrorCode AuCarExportDLL::IsExportInProgress(bool* retInProgress)
{
	//*retInProgress = false;//set to true if there are still threads running
	*retInProgress = AuExpManager::GetInstance()->IsExportInProcess();

	return AuCarExpErrorCode_Success;
}

//Called after the export has finished, and IsExportInProgress() has reported nothing in progress.
//There will be no further function calls for this export.
//All outstanding plugin-allocated memory should be cleaned up here
AuCarExpErrorCode AuCarExportDLL::FreeAllData()
{
	//de-allocate everything:
	AuExpManager::DestroyInstance();
	Logger::GetLogger()->Log(L"FreeAllData");
	Logger::FreeLogger();

	return AuCarExpErrorCode_Success;
}


//Export the car body mesh
AuCarExpErrorCode AuCarExportDLL::AddBodyMesh(AuCarExpMesh* mesh)
{
	//AuExpManager::Instance()->SaveMesh(mesh, L"car_body");

	return AuCarExpErrorCode_Success;
}

//Export a (single) fixture
AuCarExpErrorCode AuCarExportDLL::AddFixtureMeshes(const AuCarExpArray<AuCarExpMesh*>& meshes, bool isBreakable, const wchar_t* name, const bool isTowBar, const AuCarExpVector& towPosition)
{
	//for (unsigned int i = 0; i < meshes.GetCount(); i++)
	//{
	//	AuExpManager::Instance()->SaveMesh(meshes[i], L"fixture");
	//}

	return AuCarExpErrorCode_Success;
}

//Export an engine mesh
AuCarExpErrorCode AuCarExportDLL::AddEngineMesh(const AuCarExpMesh* mesh, const wchar_t* name)
{
	//AuExpManager::Instance()->SaveMesh(mesh, L"engine");

	return AuCarExpErrorCode_Success;
}

//Export an engine mesh whose mesh data is shared with another mesh
AuCarExpErrorCode AuCarExportDLL::AddEngineMeshInstance(const AuCarExpMeshInstance* meshInstance)
{
	return AuCarExpErrorCode_Success;
}

//Export an exhaust line
//meshes will include piping, catalytic converter, mufflers and exhaust tip fixture (if present)
#ifndef CSVE_ALRILMA_BUILD
AuCarExpErrorCode AuCarExportDLL::AddExhaust(const AuCarExpArray<AuCarExpMesh*>& meshes, const AuCarExpArray<AuCarExpVector>& points, bool endsInOutlet)
#else
AuCarExpErrorCode AuCarExportDLL::AddExhaust(const AuCarExpArray<AuCarExpMesh*>& meshes, const AuCarExpArray<AuCarExpVector>& points)
#endif
{
	//for (unsigned int i = 0; i < meshes.GetCount(); i++)
	//{
	//	AuExpManager::Instance()->SaveMesh(meshes[i], L"exhaust");
	//}

	return AuCarExpErrorCode_Success;
}

//Set the driver and bonnet camera positions
AuCarExpErrorCode AuCarExportDLL::AddCameraPositions(const AuCarExpCameraData& driverCam, const AuCarExpCameraData& bonnetCam)
{
	return AuCarExpErrorCode_Success;
}

//Export a pair of wheels (either front or back), including the suspension meshes
AuCarExpErrorCode AuCarExportDLL::AddWheelPair(const AuCarExpWheelData& wheelData, const bool isFront)
{
	//AuExpManager::Instance()->SaveMesh(wheelData.SuspensionMesh, isFront ? L"suspension_front" : L"suspension_");
	//AuExpManager::Instance()->SaveMesh(wheelData.RimMesh, isFront ? L"rim_front" : L"rim_rear");
	//AuExpManager::Instance()->SaveMesh(wheelData.TyreMesh, isFront ? L"tyre_front" : L"tyre_rear");
	//
	//for (int i = 0; i < 3; i++)
	//{
	//	AuExpManager::Instance()->SaveMesh(wheelData.BrakeMeshes[i], isFront ? L"brake_front" : L"brake_rear");
	//}

	return AuCarExpErrorCode_Success;
}

//Export the chassis meshes
AuCarExpErrorCode AuCarExportDLL::AddChassis(const AuCarExpArray<AuCarExpMesh*>& meshes)
{
	//for (unsigned int i = 0; i < meshes.GetCount(); i++)
	//{
	//	AuExpManager::Instance()->SaveMesh(meshes[i], L"chassis");
	//}

	return AuCarExpErrorCode_Success;
}

//Export the stamp map
//See Readme.txt for more information
AuCarExpErrorCode AuCarExportDLL::SetStampTexture(AuCarExpTexture* stampTexture)
{
	//AuExpManager::Instance()->AddImage(stampTexture);

	return AuCarExpErrorCode_Success;
}




//Get render information required to generate a preview image
AuCarExpErrorCode AuCarExportDLL::GetPreviewImageData(unsigned int* retTextureWidth, unsigned int* retTextureHeight, float* retFOV)
{
	PreviewSettings settings = PreviewSettings::LoadFromFile();

	*retTextureWidth = settings.Width;
	*retTextureHeight = settings.Height;
	*retFOV = settings.FOV;
	return AuCarExpErrorCode_Success;
}

//Get camera transform information required to generate a preview image
AuCarExpErrorCode AuCarExportDLL::GetPreviewTransformData(const AuCarExpVector* carMin, const AuCarExpVector* carMax, AuCarExpVector* retPosition, AuCarExpVector* retLookAt)
{
	PreviewSettings settings = PreviewSettings::LoadFromFile();

	float carLength = carMax->z - carMin->z;
	float carHeight = carMax->y - carMin->y;

	retLookAt->x = (carMin->x + carMax->x) * 0.0f;
	retLookAt->y = (carMin->y + carMax->y) * 0.5f;
	retLookAt->z = (carMin->z + carMax->z) * 0.5f;

	retLookAt->y -= 0.02f * carHeight;
	*retPosition = *retLookAt;

	retPosition->x -= settings.CameraDistanceMultiplier * carLength;
	return AuCarExpErrorCode_Success;
}

//Export the generated preview image for the car
AuCarExpErrorCode AuCarExportDLL::AddPreviewImage(AuCarExpTexture* image)
{
	Logger::GetLogger()->Log(L"AddPreviewImage");
	AuExpManager::GetInstance()->AddImage(image);
	return AuCarExpErrorCode_Success;
}


AuCarExpErrorCode AuCarExportDLL::AddLuaFiles(const AuCarExpArray<AuCarLuaDataFile>& Data)
{
	Logger::GetLogger()->Log(L"AddLuaFiles");
	AuExpManager::GetInstance()->AddLuaFiles(Data);
	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::AddLuaFloatData(const AuCarExpArray<AuCarExpLuaFloatData>& Data)
{
	Logger::GetLogger()->Log(L"AddLuaFloatData");
	AuExpManager::GetInstance()->AddLuaFloatData(Data);
	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::AddLuaStringData(const AuCarExpArray<AuCarExpLuaStringData>& Data)
{
	Logger::GetLogger()->Log(L"AddLuaStringData");
	AuExpManager::GetInstance()->AddLuaStringData(Data);
	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::GetLuaFileCount(unsigned int* fileCount)
{
	Logger::GetLogger()->Log(L"GetLuaFileCount");
	*fileCount = AuExpManager::GetInstance()->GetLuaFileCount();

	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::GetLuaFileLength(unsigned int* retLength, unsigned int FileNum)
{
	Logger::GetLogger()->Log(L"GetLuaFileLength");
	*retLength = AuExpManager::GetInstance()->GetLuaFileLength(FileNum);

	return AuCarExpErrorCode_Success;
}

AuCarExpErrorCode AuCarExportDLL::GetLuaFile(AuCarExpArray<wchar_t>& stringBuffer, unsigned int FileNum)
{
	Logger::GetLogger()->Log(L"GetLuaFile");
	if (!stringBuffer.GetData())
	{
		return AuCarExpErrorCode_UnknownError;
	}

	size_t size = AuExpManager::GetInstance()->GetLuaFileLength(FileNum);
	std::string data = AuExpManager::GetInstance()->GetLuaFile(FileNum);

	if ((size + 1) <= stringBuffer.GetCount())
	{
		for (unsigned int i = 0; i < size; i++)
		{
			stringBuffer[i] = data[i];
		}

		stringBuffer[static_cast<unsigned int>(size)] = L'\0';

	}

	//UnlockResource(hResourceLoaded);

	return AuCarExpErrorCode_Success;
}

#ifndef CSVE_ALRILMA_BUILD
//Gets info for an OK/Cancel dialog to show to the user before exporting
//Empty strings will result in no dialog shown
AuCarExpErrorCode AuCarExportDLL::GetDialogData(AuCarExpUIDialogData* retDialogData, wchar_t const* locale, const AuCarExpCarData* carData)
{
	/*
	AuExpManager::CreateInstance();

	//get the export directory:
	std::wstring exportDirectory;
	const AuCarExpErrorCode status = AuExpManager::Instance()->GetExportDirectory(exportDirectory);

	if (status == AuCarExpErrorCode_Success)
	{
		exportDirectory += L"\\";
		exportDirectory += carData->GetCarName();

		//check the directory exists:
		const DWORD att = GetFileAttributes(exportDirectory.c_str());

		if (att != INVALID_FILE_ATTRIBUTES && att & FILE_ATTRIBUTE_DIRECTORY)
		{
			//directory exists, show a confirm overwrite message to the user:
			wcscpy_s(retDialogData->Heading, L"Confirm overwrite?");
			wcscpy_s(retDialogData->Message, L"This car export already exists and will be overwritten.");
		}
	}

	return status;
	*/
	return AuCarExpErrorCode_Success;
}
#endif

//_declspec(dllimport) void CheckExporterVersion();



