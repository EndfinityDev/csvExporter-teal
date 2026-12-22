#include "stdafx.h"

#include <thread>
#include <chrono>
#include <fstream>

#include "BuildDate.h"
#include "VersionChecker.h"
#include "MessageBoxManager.h"
#include "StringConverter.h"
#include "DirectoryManager.h"

namespace
{
	//Self-contained file logging for the version check. The check runs on a detached
	//background thread and must never touch the global Logger singleton, which the main
	//export lifecycle creates (BeginExport) and destroys (FreeAllData).
	void LogVersionCheck(const std::wstring& message)
	{
		TCHAR path[MAX_PATH];
		if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) != S_OK)
			return;

		std::wstring dir = std::wstring(path) + L"\\AutomationGame\\CSVExporter Teal\\Logs";
		if (!DirectoryManager::CheckPathIsDirectory(dir))
		{
			DirectoryManager::TryCreateDirectoryRecursive(dir);
		}

		std::wofstream log((dir + L"\\CSVExporterTeal-VersionCheck.log").c_str(), std::ios::out | std::ios::app);
		if (!log.is_open())
			return;

		auto now = std::chrono::system_clock::now();
		auto timeT = std::chrono::system_clock::to_time_t(now);
		std::tm tm;
		localtime_s(&tm, &timeT);

		wchar_t timestamp[64];
		wcsftime(timestamp, 64, L"%Y-%m-%d %H:%M:%S", &tm);

		log << L"[" << timestamp << L"] [INFO] " << message << std::endl;
	}

	//Self-contained HTTP GET for the version check thread. HTTPManager::Get logs through
	//the global Logger singleton (dereferencing it without a null check), so it must not
	//be used from the background thread. Everything here is local: its own client, its
	//own strings, and the file logging above.
	std::string VersionCheckHttpGet(const std::string& urlHost, const std::string& urlPath, const httplib::Params& params, bool includeAPIKey)
	{
		try
		{
			httplib::Client client(urlHost);
			httplib::Headers headers = {
				{ "User-Agent", CSVE_HTTP_USER_AGENT },
				{ "Connection", "close" }
			};

#ifdef CSVE_HTTP_API_KEY
			if (includeAPIKey)
			{
				headers.emplace("X-API-Key", CSVE_HTTP_API_KEY);
			}
#endif

			std::string queryString = httplib::append_query_params(urlPath, params);

			client.set_connection_timeout(5, 0);
			client.set_read_timeout(5, 0);

			auto result = client.Get(queryString, headers);
			if (result)
			{
				if (result->status == 200)
				{
					return result->body;
				}

				LogVersionCheck(L"[VersionChecker] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
				LogVersionCheck(L"Status: " + std::to_wstring(result->status));
				LogVersionCheck(StringConverter::to_wstring(result->body));
			}
			else
			{
				LogVersionCheck(L"[VersionChecker] Request connection failed: " + StringConverter::to_wstring(urlHost + urlPath));
			}
		}
		catch (const std::exception& e)
		{
			LogVersionCheck(L"[VersionChecker] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
			LogVersionCheck(StringConverter::to_wstring(e.what()));
		}
		catch (...)
		{
			LogVersionCheck(L"[VersionChecker] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
			LogVersionCheck(L"Unknown error");
		}
		return "";
	}
}

void VersionChecker::RunVersionCheck()
{
	if (CSVE_VERSIONCHECK_TARGET_URL_HOST[0] != '\0')
	{
		std::thread([]() {
			RunVersionCheckThread();
			}).detach();
	}
}

void VersionChecker::RunVersionCheckThread()
{
	LogVersionCheck(L"RunVersionCheckThread");

	httplib::Params requestParams = { CSVE_VERSIONCHECK_TARGET_URL_PARAMS };

	std::string responseData = VersionCheckHttpGet(CSVE_VERSIONCHECK_TARGET_URL_HOST, CSVE_VERSIONCHECK_TARGET_URL_PATH, requestParams, true);
	if (responseData.empty())
	{
		LogVersionCheck(L"[VersionChecker] Failed to reach endpoint to retrieve version data");
		return;
	}
	LogVersionCheck(L"[VersionChecker]");
	LogVersionCheck(StringConverter::to_wstring(responseData));

	json jsonData;
	if (JSONFileManager::TryParseJSONData<std::string>(responseData, &jsonData, true))
	{
		if (!jsonData.contains("exporterVersion"))
		{
			LogVersionCheck(L"[VersionChecker] Failed to retrieve version data from server response");
			return;
		}

		int exporterVersion = jsonData["exporterVersion"].get<int>();

		std::wstring exporterDisplayVersion = std::to_wstring(exporterVersion);

		if (jsonData.contains("displayVersion") && jsonData["displayVersion"].is_string())
		{
			std::string exporterDisplayVersionUTF8 = jsonData["displayVersion"].get<std::string>();
			exporterDisplayVersion = StringConverter::to_wstring(exporterDisplayVersionUTF8);
		}

		if (exporterVersion > BUILD_DATE_INT && !CheckNotificationPaused())
		{
			std::wstringstream ss;
			ss << "A new exporter version " << exporterDisplayVersion << " is available.";
#ifdef CSVE_VERSIONCHECK_UPDATE_URL
			const std::wstring updateURL = CSVE_VERSIONCHECK_UPDATE_URL;
			ss << "\nWould you like to open the download page now?";
			MessageBoxManager::ShowOpenDialog(ss.str(), L"CSVExporter Teal Update available", updateURL);
#else
			MessageBoxManager::ShowMessageBox(ss.str(), L"CSVExporter Teal Update available");
#endif
		}
	}
}

bool VersionChecker::CheckNotificationPaused()
{
	TCHAR path[MAX_PATH];

	std::wstring prefsDir;

	bool notificationPaused = true; // true = within pause threshold, false if the time limit has elapsed or timestamp hasn't been cached

	//get the user's documents directory:
	if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
	{
		prefsDir = path;
		prefsDir += L"\\AutomationGame\\ExporterPrefs\\";

		bool writeNewFile = false;

		std::wstring timestampFile = prefsDir + L"CSVExporterTeal.tsc";

		FILE* file;
		errno_t err = _wfopen_s(&file, timestampFile.c_str(), L"rb");

		if (!err && file)
		{
			fseek(file, 0, SEEK_END);
			size_t timestampFileSize = ftell(file);
			fseek(file, 0, SEEK_SET);

			if (timestampFileSize == sizeof(uint8_t) + sizeof(int64_t))
			{
				uint8_t timestampFileVersion = 0;
				fread_s(&timestampFileVersion, sizeof(timestampFileVersion), sizeof(timestampFileVersion), 1, file);

				if (timestampFileVersion == CSVE_VERSIONCHECK_TIMESTAMP_FILE_VERSION)
				{
					int64_t savedSeconds = 0;
					fread_s(&savedSeconds, sizeof(savedSeconds), sizeof(int64_t), 1, file);
					fclose(file);

					auto now = std::chrono::system_clock::now();
					std::chrono::seconds durationSinceEpoch(savedSeconds);
					std::chrono::system_clock::time_point pastTime(durationSinceEpoch);
					auto timeDiff = now - pastTime;
					auto hoursDiff = std::chrono::duration_cast<std::chrono::hours>(timeDiff).count();

					if (hoursDiff > CSVE_VERSIONCHECK_HOURS_LIMIT)
					{
						writeNewFile = true;
						notificationPaused = false;
					}
				}
				else
				{
					fclose(file);
					writeNewFile = true;
					notificationPaused = false;
				}
			}
			else
			{
				fclose(file);
				writeNewFile = true;
				notificationPaused = false;
			}
		}
		else
		{
			writeNewFile = true;
			notificationPaused = false;
		}

		if (writeNewFile)
		{
			//Create the directory before writing, otherwise the timestamp never persists
			//on a fresh install and the update notification fires on every launch
			if (!DirectoryManager::CheckPathIsDirectory(prefsDir))
			{
				if (!DirectoryManager::TryCreateDirectoryRecursive(prefsDir))
				{
					LogVersionCheck(L"[VersionChecker] Failed to create directory for notification timestamp: " + prefsDir);
				}
			}

			errno_t writeErr = _wfopen_s(&file, timestampFile.c_str(), L"wb");
			if (!writeErr && file)
			{
				auto now = std::chrono::system_clock::now();
				uint8_t timestampFileVersion = CSVE_VERSIONCHECK_TIMESTAMP_FILE_VERSION;
				if (fwrite(&timestampFileVersion, sizeof(timestampFileVersion), 1, file) != 1)
				{
					LogVersionCheck(L"[VersionChecker] Failed to write notification timestamp file version: " + timestampFile);
				}

				int64_t currentSeconds = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
				if (fwrite(&currentSeconds, sizeof(int64_t), 1, file) != 1)
				{
					LogVersionCheck(L"[VersionChecker] Failed to write notification timestamp: " + timestampFile);
				}

				fclose(file);
			}
			else
			{
				LogVersionCheck(L"[VersionChecker] Failed to open notification timestamp file for writing: " + timestampFile);
			}
		}
	}
	return notificationPaused;
}