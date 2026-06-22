#include "HttpClient.h"
#include "Url.h"
#include <stdexcept>
#include <iostream>

HttpClient::HttpClient() {
    hSession = WinHttpOpen(
            L"MultiThreadDownloader/1.0",
            WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
            WINHTTP_NO_PROXY_NAME,
            WINHTTP_NO_PROXY_BYPASS,
            0
    );

    if (!hSession)
        throw std::runtime_error("WinHttpOpen failed");
}

HttpClient::~HttpClient() {
    if (hSession)
        WinHttpCloseHandle(hSession);
}

HttpFileInfo HttpClient::GetFileInfo(const std::wstring& urlStr) {
    Url url = ParseUrl(urlStr);

    HINTERNET hConnect = WinHttpConnect(hSession, url.host.c_str(), url.port, 0);
    if (!hConnect)
        throw std::runtime_error("WinHttpConnect failed");

    HINTERNET hRequest = WinHttpOpenRequest(
            hConnect,
            L"HEAD",
            url.path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            url.https ? WINHTTP_FLAG_SECURE : 0
    );

    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    BOOL bResult = WinHttpSendRequest(
            hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0
    );

    if (!bResult || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("HEAD request failed");
    }

    HttpFileInfo info{};

    // Content-Length
    DWORD size = sizeof(unsigned long long);
    unsigned long long length = 0;

    if (WinHttpQueryHeaders(
            hRequest,
            WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER,
            WINHTTP_HEADER_NAME_BY_INDEX,
            &length,
            &size,
            WINHTTP_NO_HEADER_INDEX))
    {
        info.contentLength = length;
    }

    // Accept-Ranges
    wchar_t buf[64];
    size = sizeof(buf);

    if (WinHttpQueryHeaders(
            hRequest,
            WINHTTP_QUERY_ACCEPT_RANGES,
            WINHTTP_HEADER_NAME_BY_INDEX,
            buf,
            &size,
            WINHTTP_NO_HEADER_INDEX))
    {
        std::wstring v(buf, size / sizeof(wchar_t));
        if (v.find(L"bytes") != std::wstring::npos)
            info.acceptRanges = true;
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);

    return info;
}

std::vector<char> HttpClient::DownloadRange(const std::wstring& urlStr,
                                            unsigned long long start,
                                            unsigned long long end)
{
    Url url = ParseUrl(urlStr);

    HINTERNET hConnect = WinHttpConnect(hSession, url.host.c_str(), url.port, 0);
    if (!hConnect)
        throw std::runtime_error("WinHttpConnect failed");

    HINTERNET hRequest = WinHttpOpenRequest(
            hConnect,
            L"GET",
            url.path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            url.https ? WINHTTP_FLAG_SECURE : 0
    );

    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    std::wstring rangeHeader =
            L"Range: bytes=" + std::to_wstring(start) + L"-" + std::to_wstring(end);

    BOOL bResult = WinHttpSendRequest(
            hRequest,
            rangeHeader.c_str(),
            (DWORD)rangeHeader.size(),
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0
    );

    if (!bResult || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("GET range failed");
    }

    std::vector<char> data;
    DWORD dwSize = 0;

    do {
        if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
            break;
        if (!dwSize)
            break;

        size_t oldSize = data.size();
        data.resize(oldSize + dwSize);

        DWORD dwRead = 0;
        if (!WinHttpReadData(hRequest, data.data() + oldSize, dwSize, &dwRead))
            break;

        data.resize(oldSize + dwRead);

    } while (dwSize > 0);

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);

    return data;
}

std::vector<char> HttpClient::DownloadWhole(const std::wstring& urlStr) {
    Url url = ParseUrl(urlStr);

    HINTERNET hConnect = WinHttpConnect(hSession, url.host.c_str(), url.port, 0);
    if (!hConnect)
        throw std::runtime_error("WinHttpConnect failed");

    HINTERNET hRequest = WinHttpOpenRequest(
            hConnect,
            L"GET",
            url.path.c_str(),
            nullptr,
            WINHTTP_NO_REFERER,
            WINHTTP_DEFAULT_ACCEPT_TYPES,
            url.https ? WINHTTP_FLAG_SECURE : 0
    );

    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("WinHttpOpenRequest failed");
    }

    BOOL bResult = WinHttpSendRequest(
            hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS,
            0,
            WINHTTP_NO_REQUEST_DATA,
            0,
            0,
            0
    );

    if (!bResult || !WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest);
        WinHttpCloseHandle(hConnect);
        throw std::runtime_error("GET failed");
    }

    std::vector<char> data;
    DWORD dwSize = 0;

    do {
        if (!WinHttpQueryDataAvailable(hRequest, &dwSize))
            break;
        if (!dwSize)
            break;

        size_t oldSize = data.size();
        data.resize(oldSize + dwSize);

        DWORD dwRead = 0;
        if (!WinHttpReadData(hRequest, data.data() + oldSize, dwSize, &dwRead))
            break;

        data.resize(oldSize + dwRead);

    } while (dwSize > 0);

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);

    return data;
}

