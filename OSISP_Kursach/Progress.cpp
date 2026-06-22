#include "Progress.h"
#include <iostream>
#include <windows.h>
#include <sstream>


Progress::Progress(int segments)
        : downloaded_(segments), segmentSizes_(segments, 0)
{
    for (auto& d : downloaded_)
        d = 0;
}

void Progress::SetSegmentSize(int index, unsigned long long size) {
    segmentSizes_[index] = size;

    totalSize_ = 0;
    for (auto s : segmentSizes_)
        totalSize_ += s;
}

void Progress::AddProgress(int index, unsigned long long bytes) {
    downloaded_[index] += bytes;
    totalDownloaded_ += bytes;
}

void Progress::MarkDone(int) {
}

void Progress::Print() {
    std::lock_guard<std::mutex> lock(printMutex_);

    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    GetConsoleScreenBufferInfo(h, &info);

    int consoleWidth = info.dwSize.X;

    std::wstringstream ss;
    ss << L"[";
    for (size_t i = 0; i < downloaded_.size(); ++i) {
        ss << L"S" << i << L": "
           << downloaded_[i] << L"/" << segmentSizes_[i] << L"  ";
    }
    ss << L"] Total: " << totalDownloaded_ << L"/" << totalSize_;

    std::wstring line = ss.str();

    int linesUsed = (int)(line.size() / consoleWidth) + 1;

    COORD origPos = info.dwCursorPosition;

    for (int i = 0; i < linesUsed; ++i) {
        SHORT y = origPos.Y - i;
        if (y < 0) break;

        COORD pos{ 0, y };

        DWORD written;
        FillConsoleOutputCharacterW(h, L' ', consoleWidth, pos, &written);
        FillConsoleOutputAttribute(h, info.wAttributes, consoleWidth, pos, &written);
    }

    SHORT topY = origPos.Y - (linesUsed - 1);
    if (topY < 0) topY = 0;
    COORD printPos{ 0, topY };
    SetConsoleCursorPosition(h, printPos);

    std::wcout << line << std::flush;
}




