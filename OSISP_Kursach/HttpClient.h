#pragma once
#include <string>
#include <vector>
#include <windows.h>
#include <winhttp.h>

struct HttpFileInfo {
    bool acceptRanges = false;
    unsigned long long contentLength = 0;
};

class HttpClient {
public:
    HttpClient();
    ~HttpClient();

    HttpFileInfo GetFileInfo(const std::wstring& url);
    std::vector<char> DownloadRange(const std::wstring& url, unsigned long long start, unsigned long long end);
    std::vector<char> DownloadWhole(const std::wstring& url);

private:
    HINTERNET hSession = nullptr;
};
