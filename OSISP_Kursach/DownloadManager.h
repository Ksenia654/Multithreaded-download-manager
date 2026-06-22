#pragma once
#include <string>
#include <vector>
#include <thread>
#include <mutex>

#include "HttpClient.h"
#include "FileWriter.h"
#include "Progress.h"


class DownloadManager {
public:
    DownloadManager(std::wstring url, std::wstring outPath, int threads);

    void Run();

private:
    std::wstring url_;
    std::wstring outPath_;
    int threads_;

    HttpClient http_;
};
