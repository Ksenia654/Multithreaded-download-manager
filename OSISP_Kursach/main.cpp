#include <iostream>
#include <string>
#include <windows.h>
#include "DownloadManager.h"
#include "Url.h"

void PrintLastError(const wchar_t* msg)
{
    DWORD err = GetLastError();
    std::wcerr << msg << L" (GetLastError = " << err << L")\n";
}

int wmain(int argc, wchar_t* argv[])
{

    if (argc < 3) {
        std::cout << "Использование:\n"
                  << "  downloader.exe <URL> <выходной_файл> [потоки]\n\n"
                  << "Пример:\n"
                  << "  downloader.exe https://example.com/file.bin out 4\n";
        return 0;
    }

    std::wstring url = argv[1];
    std::wstring outPath = argv[2];

    Url parsed;
    try {
        parsed = ParseUrl(url);
    }
    catch (...) {
        std::cout << "[ERROR] ParseUrl() выбросил исключение!\n";
        return 1;
    }

    bool hasSlash = outPath.find(L"\\") != std::wstring::npos ||
                    outPath.find(L"/") != std::wstring::npos;

    if (!hasSlash)
    {
        outPath = L"C:\\Users\\shaveika\\Downloads\\" + outPath;
    }

    size_t dotPos = outPath.find_last_of(L'.');
    if (dotPos == std::wstring::npos)
    {
        outPath += parsed.extension.empty() ? L".bin" : parsed.extension;
    }

    int threads = 4;
    if (argc >= 4) {
        threads = _wtoi(argv[3]);
        if (threads <= 0) threads = 1;
    }


    try {
        DownloadManager mgr(url, outPath, threads);
        mgr.Run();
    }
    catch (const std::exception& ex) {
        std::cout << "\n[ERROR] Фатальная ошибка: " << ex.what() << "\n";
        PrintLastError(L"[ERROR] WinAPI сообщает");
        return 1;
    }
    catch (...) {
        std::cout << "\n[ERROR] Неизвестное исключение!\n";
        PrintLastError(L"[ERROR] WinAPI сообщает");
        return 1;
    }

    return 0;
}

