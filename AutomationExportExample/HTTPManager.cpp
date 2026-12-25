#include "stdafx.h"
#include "HTTPManager.h"

#include <winhttp.h>

#include "BuildDate.h"
#include "Logger.h"
#include "StringConverter.h"

namespace
{
	// Percent-encode a query parameter component; RFC 3986 unreserved characters are kept
	std::string UrlEncode(const std::string& value)
	{
		static const char* const hexDigits = "0123456789ABCDEF";
		std::string result;
		for (std::string::size_type i = 0; i < value.size(); ++i)
		{
			unsigned char c = static_cast<unsigned char>(value[i]);
			if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
				c == '-' || c == '_' || c == '.' || c == '~')
			{
				result += static_cast<char>(c);
			}
			else
			{
				result += '%';
				result += hexDigits[c >> 4];
				result += hexDigits[c & 0xF];
			}
		}
		return result;
	}

	// Build "?name=value&..." from params; parameters with an empty name are skipped.
	// Returns an empty string when there are no parameters.
	std::string BuildQueryString(const HttpParams& params)
	{
		std::string queryString;
		for (HttpParams::const_iterator it = params.begin(); it != params.end(); ++it)
		{
			if (it->first.empty())
			{
				continue;
			}
			if (!queryString.empty())
			{
				queryString += "&";
			}
			queryString += UrlEncode(it->first);
			queryString += "=";
			queryString += UrlEncode(it->second);
		}
		if (queryString.empty())
		{
			return "";
		}
		return "?" + queryString;
	}

	struct ParsedUrlHost
	{
		bool secure;		// true for https (SChannel TLS)
		std::string host;	// hostname without scheme and port
		int port;			// explicit port or the scheme default
	};

	// Parse "scheme://host[:port]" into its components. The scheme is optional and
	// defaults to http; a trailing path (if any) is ignored. Returns false for an
	// empty or invalid host.
	bool ParseUrlHost(const std::string& urlHost, ParsedUrlHost& parsed)
	{
		parsed.secure = false;
		parsed.port = 80;

		std::string remainder = urlHost;

		std::string::size_type schemeEnd = remainder.find("://");
		if (schemeEnd != std::string::npos)
		{
			std::string scheme = remainder.substr(0, schemeEnd);
			for (std::string::size_type i = 0; i < scheme.size(); ++i)
			{
				scheme[i] = static_cast<char>(tolower(static_cast<unsigned char>(scheme[i])));
			}
			if (scheme != "http" && scheme != "https")
			{
				return false;
			}
			parsed.secure = (scheme == "https");
			parsed.port = parsed.secure ? 443 : 80;
			remainder = remainder.substr(schemeEnd + 3);
		}

		// The host part must not contain a path; drop anything from the first '/' on
		std::string::size_type slash = remainder.find('/');
		if (slash != std::string::npos)
		{
			remainder = remainder.substr(0, slash);
		}

		// Split off an optional ":port" suffix (IPv6 literals are not supported,
		// matching the previous httplib-based behavior for the configured hosts)
		std::string::size_type colon = remainder.rfind(':');
		if (colon != std::string::npos)
		{
			std::string portStr = remainder.substr(colon + 1);
			bool allDigits = !portStr.empty();
			for (std::string::size_type i = 0; i < portStr.size(); ++i)
			{
				if (portStr[i] < '0' || portStr[i] > '9')
				{
					allDigits = false;
					break;
				}
			}
			if (allDigits)
			{
				int port = atoi(portStr.c_str());
				if (port > 0 && port <= 65535)
				{
					parsed.port = port;
					remainder = remainder.substr(0, colon);
				}
			}
		}

		if (remainder.empty())
		{
			return false;
		}
		parsed.host = remainder;
		return true;
	}
}

HttpResult HTTPManager::Execute(const std::string& urlHost, const std::string& urlPath, const HttpParams& params,
								bool includeAPIKey, int timeoutSeconds)
{
	HttpResult result;

	ParsedUrlHost parsed;
	if (!ParseUrlHost(urlHost, parsed))
	{
		result.error = "Invalid URL host: " + urlHost;
		return result;
	}

	// Ensure the request path starts with '/' and append the encoded query string
	std::string fullPath = urlPath.empty() ? std::string("/") : urlPath;
	if (fullPath[0] != '/')
	{
		fullPath = "/" + fullPath;
	}
	fullPath += BuildQueryString(params);

	std::wstring hostWide = StringConverter::to_wstring(parsed.host);
	std::wstring pathWide = StringConverter::to_wstring(fullPath);

	DWORD timeoutMs = static_cast<DWORD>(timeoutSeconds) * 1000;

	HINTERNET session = WinHttpOpen(L"CSVExporterTeal", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (!session)
	{
		result.error = "WinHttpOpen failed (error " + std::to_string(GetLastError()) + ")";
		return result;
	}

	WinHttpSetOption(session, WINHTTP_OPTION_RESOLVE_TIMEOUT, &timeoutMs, sizeof(timeoutMs));

	HINTERNET connect = NULL;
	HINTERNET request = NULL;

	connect = WinHttpConnect(session, hostWide.c_str(), static_cast<INTERNET_PORT>(parsed.port), 0);
	if (connect)
	{
		DWORD flags = parsed.secure ? WINHTTP_FLAG_SECURE : 0;
		request = WinHttpOpenRequest(connect, L"GET", pathWide.c_str(), NULL,
			WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
	}

	if (request)
	{
		WinHttpSetOption(request, WINHTTP_OPTION_CONNECT_TIMEOUT, &timeoutMs, sizeof(timeoutMs));
		WinHttpSetOption(request, WINHTTP_OPTION_SEND_TIMEOUT, &timeoutMs, sizeof(timeoutMs));
		WinHttpSetOption(request, WINHTTP_OPTION_RECEIVE_TIMEOUT, &timeoutMs, sizeof(timeoutMs));

		std::wstring requestHeaders = std::wstring(L"User-Agent: ") + CSVE_HTTP_USER_AGENT_W + L"\r\nConnection: close\r\n";
		if (includeAPIKey)
		{
			// Marks the request as a version check. The version header is sent even when
			// CSVE_HTTP_API_KEY is not defined (LocalSecrets.props is optional).
			requestHeaders += L"X-Exporter-Version: " + std::to_wstring(BUILD_DATE_INT) + L"\r\n";
#ifdef CSVE_HTTP_API_KEY
			requestHeaders += L"X-API-Key: " + StringConverter::to_wstring(CSVE_HTTP_API_KEY) + L"\r\n";
#endif
		}
		WinHttpAddRequestHeaders(request, requestHeaders.c_str(),
			static_cast<DWORD>(requestHeaders.size()), WINHTTP_ADDREQ_FLAG_ADD);

		if (WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0,
				WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
			WinHttpReceiveResponse(request, NULL))
		{
			result.transportOk = true;

			DWORD statusCode = 0;
			DWORD statusCodeSize = sizeof(statusCode);
			if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
					WINHTTP_HEADER_NAME_BY_INDEX, &statusCode, &statusCodeSize, WINHTTP_NO_HEADER_INDEX))
			{
				result.status = static_cast<int>(statusCode);
			}

			// Read the complete response body, capped at MAX_RESPONSE_BODY_SIZE so a
			// hostile or misbehaving server cannot exhaust memory. Exceeding the cap
			// is treated as a transport failure with an empty body.
			static const size_t MAX_RESPONSE_BODY_SIZE = 10 * 1024 * 1024; // 10 MB
			for (;;)
			{
				DWORD available = 0;
				if (!WinHttpQueryDataAvailable(request, &available))
				{
					result.transportOk = false;
					result.error = "Failed to query response data (error " + std::to_string(GetLastError()) + ")";
					break;
				}
				if (available == 0)
				{
					break;
				}

				if (result.body.size() >= MAX_RESPONSE_BODY_SIZE)
				{
					result.transportOk = false;
					result.error = "Response body exceeds the maximum size of " +
						std::to_string(MAX_RESPONSE_BODY_SIZE) + " bytes";
					break;
				}

				// Never read more than the remaining budget, so a single huge chunk
				// cannot allocate more than the cap either
				size_t toRead = available;
				size_t remaining = MAX_RESPONSE_BODY_SIZE - result.body.size();
				if (toRead > remaining)
				{
					toRead = remaining;
				}

				std::vector<char> buffer(toRead);
				DWORD bytesRead = 0;
				if (!WinHttpReadData(request, &buffer[0], static_cast<DWORD>(toRead), &bytesRead))
				{
					result.transportOk = false;
					result.error = "Failed to read response data (error " + std::to_string(GetLastError()) + ")";
					break;
				}
				if (bytesRead == 0)
				{
					break;
				}
				result.body.append(&buffer[0], bytesRead);
			}

			if (!result.transportOk)
			{
				result.body.clear();
				result.status = 0;
			}
		}
		else
		{
			result.error = "Request failed (error " + std::to_string(GetLastError()) + ")";
		}
	}
	else if (connect)
	{
		result.error = "WinHttpOpenRequest failed (error " + std::to_string(GetLastError()) + ")";
	}
	else
	{
		result.error = "WinHttpConnect failed (error " + std::to_string(GetLastError()) + ")";
	}

	if (request)
	{
		WinHttpCloseHandle(request);
	}
	if (connect)
	{
		WinHttpCloseHandle(connect);
	}
	WinHttpCloseHandle(session);

	return result;
}

std::string HTTPManager::Get(const std::string& urlHost, const std::string urlPath, const HttpParams& params,
							bool includeAPIKey, bool allowAnyStatus, int* outStatus)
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
		HttpResult result = Execute(urlHost, urlPath, params, includeAPIKey);

		if (outStatus)
		{
			*outStatus = result.status;
		}

		if (result.transportOk)
		{
			if (allowAnyStatus || result.status == 200)
			{
				return result.body;
			}

			log(L"[HTTPManager] Request failed: " + StringConverter::to_wstring(urlHost + urlPath));
			log(L"Status: " + std::to_wstring(result.status));
			log(StringConverter::to_wstring(result.body));
		}
		else
		{
			log(L"[HTTPManager] Request connection failed: " + StringConverter::to_wstring(urlHost + urlPath));
			log(StringConverter::to_wstring(result.error));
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