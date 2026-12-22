#include "stdafx.h"
#include "HTTPManager.h"
#include "StringConverter.h"

std::string HTTPManager::Get(const std::string& urlHost, const std::string urlPath, const httplib::Params& params, bool includeAPIKey, bool allowAnyStatus, int* outStatus)
{
	// The logger may not be initialized (e.g. when called outside an export),
	// so guard every log call against a null logger
	auto log = [](const std::wstring& message)
	{
		Logger* logger = Logger::GetLogger();
		if (logger)
		{
			logger->Log(message);
		}
	};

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

		if (auto result = client.Get(queryString, headers))
		{
			if (outStatus)
			{
				*outStatus = result->status;
			}

			if (allowAnyStatus || result->status == 200)
			{
				return result->body;
			}
			else
			{
				log(L"[HTTPManager] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
				log(L"Status: " + std::to_wstring(result->status));
				log(StringConverter::to_wstring(result->body));
			}
		}
		else
		{
			log(L"[HTTPManager] Request connection failed: " + StringConverter::to_wstring(urlHost + urlPath));
		}
	}
	catch (const std::exception& e)
	{
		log(L"[HTTPManager] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
		log(StringConverter::to_wstring(e.what()));
	}
	catch (...)
	{
		log(L"[HTTPManager] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
		log(L"Unknown error");
	}
	return "";
}