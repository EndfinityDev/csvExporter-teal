#pragma once

#include <cstdio>
#include <string>
#include <ShlObj.h>
#include <mutex>
#include <chrono>
#include <ctime>

#ifdef _WIN32
#include <io.h>
#define fileno _fileno
//#define commit _commit
#else
#include <unistd.h>
#define commit fsync
#endif

#include "DirectoryManager.h"

//#define CSVE_LOGGER_PATH L"\\AutomationGame\\CSVExporter Teal\\Logs\\"
static const std::wstring LOGGER_PATH = L"\\AutomationGame\\CSVExporter Teal\\Logs";

enum class LoggerLevel { Debug, Info, Warning, Error };

class Logger {
public:
    static void CreateLogger(const std::wstring& filename, bool truncateFile = false) { s_Logger = new Logger(filename, truncateFile); }

    // Legacy Log method - defaults to Info level
    void Log(const std::wstring& message) { Log(LoggerLevel::Info, message); }

    void LogDebug(const std::wstring& message) { Log(LoggerLevel::Debug, message); }
    void LogInfo(const std::wstring& message) { Log(LoggerLevel::Info, message); }
    void LogWarning(const std::wstring& message) { Log(LoggerLevel::Warning, message); }
    void LogError(const std::wstring& message) { Log(LoggerLevel::Error, message); }
        static Logger* GetLogger() { return s_Logger; }
    static void SafeLog(const std::wstring& message) { if (s_Logger) s_Logger->Log(message); }
    static void FreeLogger() 
    {
        if (s_Logger)
        {
            delete s_Logger;
            s_Logger = nullptr;
        }
    }

private:
    Logger(const std::wstring& filename, bool truncateFile = false)
    {
        TCHAR path[MAX_PATH];
        std::wstring filePath;
        if (SHGetFolderPathW(0, CSIDL_LOCAL_APPDATA, 0, SHGFP_TYPE_CURRENT, path) == S_OK)
        {
            filePath = path + LOGGER_PATH;
        }
        else
        {
            return;
        }

        if (!DirectoryManager::CheckPathIsDirectory(filePath))
        {
            if (!DirectoryManager::TryCreateDirectoryRecursive(filePath))
            {
                std::wstring error = L"Could not create directory: ";
                error += filePath;

                MessageBox(nullptr, error.c_str(), TEXT("Error creating directory"), MB_OK);

                return;
            }
        }

        filePath += L"\\" + filename;
        m_FilePath = filePath;

        const wchar_t* fileMode = truncateFile ? L"w, ccs=UTF-8" : L"a, ccs=UTF-8";

        errno_t err = _wfopen_s(&m_File, filePath.c_str(), fileMode);
        if (!err && m_File) {
            std::setvbuf(m_File, nullptr, _IONBF, 0);
            m_FD = fileno(m_File);
        }

        // Perform log rotation on creation
        RotateLog();
    }

    ~Logger() {
        if (m_File) {
            std::fclose(m_File);
        }
    }

    void Log(LoggerLevel level, const std::wstring& message) {
        if (!m_File || m_FD < 0)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(m_Mutex);

        // Write timestamp
        auto now = std::chrono::system_clock::now();
        auto timeT = std::chrono::system_clock::to_time_t(now);
        std::tm tm;
        localtime_s(&tm, &timeT);

        wchar_t timestamp[64];
        wcsftime(timestamp, 64, L"%Y-%m-%d %H:%M:%S", &tm);

        // Write level tag
        const wchar_t* levelStr = L"INFO";
        switch (level)
        {
        case LoggerLevel::Debug:   levelStr = L"DEBUG"; break;
        case LoggerLevel::Info:    levelStr = L"INFO"; break;
        case LoggerLevel::Warning: levelStr = L"WARN";  break;
        case LoggerLevel::Error:   levelStr = L"ERROR"; break;
        }

        std::fwprintf(m_File, L"[%s] [%s] ", timestamp, levelStr);
        std::fputws(message.c_str(), m_File);
        std::fputws(L"\n", m_File);

        //commit(m_FD);
    }

    void RotateLog()
    {
        // Only rotate main log files, not pre-init or version check logs
        if (m_FilePath.find(L"PreInit") != std::wstring::npos ||
            m_FilePath.find(L"VersionCheck") != std::wstring::npos)
        {
            return;
        }

        // Check file size (rotate at 1MB)
        const size_t maxFileSize = 1024 * 1024; // 1 MB

        FILE* testFile;
        if (_wfopen_s(&testFile, m_FilePath.c_str(), L"rb") == 0)
        {
            fseek(testFile, 0, SEEK_END);
            long fileSize = ftell(testFile);
            fclose(testFile);

            if (fileSize >= static_cast<long>(maxFileSize))
            {
                // Rotate: .log.4 -> delete, .log.3 -> .log.4, etc.
                wchar_t newPath[MAX_PATH];
                for (int i = 4; i >= 1; i--)
                {
                    wchar_t oldPath[MAX_PATH];
                    if (i == 4)
                    {
                        // Delete the oldest
                        swprintf_s(oldPath, MAX_PATH, L"%s.%d", m_FilePath.c_str(), i);
                        DeleteFileW(oldPath);
                    }
                    else
                    {
                        // Shift down
                        swprintf_s(oldPath, MAX_PATH, L"%s.%d", m_FilePath.c_str(), i);
                        swprintf_s(newPath, MAX_PATH, L"%s.%d", m_FilePath.c_str(), i + 1);
                        MoveFileW(oldPath, newPath);
                    }
                }

                // Move current to .1
                swprintf_s(newPath, MAX_PATH, L"%s.1", m_FilePath.c_str());
                MoveFileW(m_FilePath.c_str(), newPath);
            }
        }
    }

    static Logger* s_Logger;
    std::FILE* m_File = nullptr;
    int m_FD = -1;
    std::mutex m_Mutex;
    std::wstring m_FilePath;
};