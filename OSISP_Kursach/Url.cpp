#include "Url.h"
#include <windows.h>
#include <winhttp.h>
#include <stdexcept>

Url ParseUrl(const std::wstring& url)
{
    Url result{};

    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);

    uc.dwSchemeLength     = (DWORD)-1;
    uc.dwHostNameLength   = (DWORD)-1;
    uc.dwUrlPathLength    = (DWORD)-1;
    uc.dwUserNameLength   = (DWORD)-1;
    uc.dwPasswordLength   = (DWORD)-1;
    uc.dwExtraInfoLength  = (DWORD)-1;

    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc))
        throw std::runtime_error("WinHttpCrackUrl failed");

    result.https = (uc.nScheme == INTERNET_SCHEME_HTTPS);

    if (uc.dwHostNameLength > 0)
        result.host.assign(uc.lpszHostName, uc.dwHostNameLength);

    if (uc.dwUrlPathLength > 0)
        result.path.assign(uc.lpszUrlPath, uc.dwUrlPathLength);

    if (result.path.empty())
        result.path = L"/";

    result.port = uc.nPort ? uc.nPort : (result.https ? 443 : 80);

    size_t slashPos = result.path.find_last_of(L"/");
    std::wstring fullName =
            (slashPos == std::wstring::npos)
            ? result.path
            : result.path.substr(slashPos + 1);

    if (fullName.empty())
        fullName = L"download.bin";

    size_t dotPos = fullName.find_last_of(L'.');

    if (dotPos != std::wstring::npos &&
        dotPos > 0 &&
        dotPos < fullName.size() - 1)
    {
        result.fileName = fullName.substr(0, dotPos);
        result.extension = fullName.substr(dotPos);
    }
    else
    {
        result.fileName = fullName;
        result.extension = L"";
    }

    return result;
}


