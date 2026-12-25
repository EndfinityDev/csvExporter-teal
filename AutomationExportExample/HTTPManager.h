#pragma once

#include <string>
#include <utility>
#include <vector>

#define CSVE_HTTP_USER_AGENT "CSVExporterTeal"
#define CSVE_HTTP_USER_AGENT_W L"CSVExporterTeal"

// HTTP query parameters as ordered name/value pairs.
typedef std::vector<std::pair<std::string, std::string> > HttpParams;

// Result of a low-level HTTP GET executed by HTTPManager::Execute.
struct HttpResult
{
	bool transportOk;	// false if the request could not be completed (DNS, connect, TLS, send/receive failure)
	int status;			// HTTP status code (0 if unknown)
	std::string body;	// response body (may be empty)
	std::string error;	// human-readable description on transport failure

	HttpResult() : transportOk(false), status(0) {}
};

// HTTPS/HTTP requests via WinHTTP (SChannel TLS, Windows certificate store).
// No third-party TLS library is linked; winhttp.dll is part of every supported Windows version.
class HTTPManager
{
public:
	// Low-level GET. Thread-safe: every call creates and closes its own handles,
	// no shared state. Performs no logging - callers provide their own.
	// urlHost is "scheme://host[:port]" (scheme optional, defaults to http).
	// includeAPIKey=true marks the request as a version check: it adds the
	// X-Exporter-Version header (and X-API-Key when CSVE_HTTP_API_KEY is defined).
	static HttpResult Execute(const std::string& urlHost, const std::string& urlPath, const HttpParams& params = HttpParams(),
							bool includeAPIKey = false, int timeoutSeconds = 5);

	// Convenience GET with logging through the global Logger (null-guarded).
	// Returns the response body if the transport succeeded and (allowAnyStatus or
	// status == 200), otherwise an empty string.
	static std::string Get(const std::string& urlHost, const std::string urlPath, const HttpParams& params,
							bool includeAPIKey = false, bool allowAnyStatus = false, int* outStatus = nullptr);
};