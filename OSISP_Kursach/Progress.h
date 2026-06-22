#pragma once
#include <vector>
#include <atomic>
#include <mutex>
#include <iostream>

class Progress {
public:
    explicit Progress(int segments);

    void SetSegmentSize(int index, unsigned long long size);
    void AddProgress(int index, unsigned long long bytes);
    void MarkDone(int index);
    unsigned long long GetTotalDownloaded() const {
        return totalDownloaded_.load();
    }

    void Print();

private:
    std::vector<std::atomic<unsigned long long>> downloaded_;
    std::vector<unsigned long long> segmentSizes_;

    std::atomic<unsigned long long> totalDownloaded_{0};
    unsigned long long totalSize_ = 0;

    std::mutex printMutex_;
};

