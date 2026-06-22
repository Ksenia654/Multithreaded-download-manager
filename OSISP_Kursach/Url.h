#pragma once
#include <string>
#include <windows.h>

struct Url {
    bool https = false;
    std::wstring host;
    std::wstring path;
    unsigned short port = 0;

    std::wstring fileName;
    std::wstring extension;
};

Url ParseUrl(const std::wstring& url);



