#pragma once
#include <string>
#include <vector>
#include <windows.h>

class FileWriter {
public:
    FileWriter(const std::wstring& path, unsigned long long totalSize);
    ~FileWriter();

    void WriteSegment(unsigned long long offset, const std::vector<char>& data);

private:
    std::wstring path_;
    unsigned long long totalSize_;
};


