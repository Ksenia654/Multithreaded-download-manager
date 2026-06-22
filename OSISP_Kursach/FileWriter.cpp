#include "FileWriter.h"
#include <stdexcept>
#include <iostream>
#include <windows.h>

static void PrintLastError(const wchar_t* msg)
{
    DWORD err = GetLastError();
    std::cerr << "[WINAPI ERROR] code=" << err << "\n";
}

FileWriter::FileWriter(const std::wstring& path, unsigned long long totalSize)
        : path_(path), totalSize_(totalSize)
{

    HANDLE hFile = CreateFileW(
            path_.c_str(),
            GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        PrintLastError(L"[ERROR] CreateFileW (CREATE_ALWAYS) провалился");
        throw std::runtime_error("CreateFile failed");
    }

    LARGE_INTEGER li{};
    li.QuadPart = totalSize_;

    if (!SetFilePointerEx(hFile, li, nullptr, FILE_BEGIN)) {
        PrintLastError(L"[ERROR] SetFilePointerEx провалился");
        CloseHandle(hFile);
        throw std::runtime_error("Failed to preallocate file");
    }

    if (!SetEndOfFile(hFile)) {
        PrintLastError(L"[ERROR] SetEndOfFile провалился");
        CloseHandle(hFile);
        throw std::runtime_error("Failed to preallocate file");
    }

    CloseHandle(hFile);
}

FileWriter::~FileWriter() = default;

void FileWriter::WriteSegment(unsigned long long offset, const std::vector<char>& data)
{
    HANDLE hFile = CreateFileW(
            path_.c_str(),
            GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        PrintLastError(L"[ERROR] CreateFileW (OPEN_EXISTING) провалился");
        throw std::runtime_error("CreateFile for segment failed");
    }

    LARGE_INTEGER li{};
    li.QuadPart = offset;

    if (!SetFilePointerEx(hFile, li, nullptr, FILE_BEGIN)) {
        PrintLastError(L"[ERROR] SetFilePointerEx провалился");
        CloseHandle(hFile);
        throw std::runtime_error("SetFilePointerEx failed");
    }

    DWORD written = 0;
    if (!WriteFile(hFile, data.data(), (DWORD)data.size(), &written, nullptr) ||
        written != data.size())
    {
        PrintLastError(L"[ERROR] WriteFile провалился");
        CloseHandle(hFile);
        throw std::runtime_error("WriteFile failed");
    }

    CloseHandle(hFile);
}
