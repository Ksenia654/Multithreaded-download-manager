#include "DownloadManager.h"
#include <iostream>
#include <chrono>

DownloadManager::DownloadManager(std::wstring url, std::wstring outPath, int threads)
        : url_(std::move(url)),
          outPath_(std::move(outPath)),
          threads_(threads)
{
    if (threads_ <= 0)
        threads_ = 1;
}

void DownloadManager::Run()
{
    auto startTime = std::chrono::steady_clock::now();

    HttpFileInfo info = http_.GetFileInfo(url_);

    bool canRange = info.acceptRanges && info.contentLength > 0;

    if (!canRange) {
        std::cout << "Сервер не поддерживает Range — однопоточный режим.\n";

        auto data = http_.DownloadWhole(url_);

        FileWriter writer(outPath_, data.size());
        writer.WriteSegment(0, data);

        auto endTime = std::chrono::steady_clock::now();
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
        double speed = data.size() / (ms / 1000.0 + 1e-6);

        std::cout << "\n=== Итоговый отчёт ===\nРазмер: " << data.size()
                  << " байт\nВремя: " << ms << " мс\nСкорость: " << speed << "\n";

        return;
    }

    unsigned long long totalSize = info.contentLength;

    std::cout << "Размер файла: " << totalSize << " байт\n";
    std::cout << "Параллельная загрузка " << threads_ << " потоком(ами)...\n";

    FileWriter writer(outPath_, totalSize);

    Progress progress(threads_);

    std::mutex errorMutex;
    std::vector<std::string> errors;

    unsigned long long partSize = totalSize / threads_;
    unsigned long long remainder = totalSize % threads_;

    std::vector<std::thread> workers;

    for (int i = 0; i < threads_; ++i) {
        unsigned long long start = i * partSize;
        unsigned long long size = (i == threads_ - 1) ? (partSize + remainder) : partSize;
        unsigned long long end = start + size - 1;

        progress.SetSegmentSize(i, size);

        workers.emplace_back([this, &writer, &progress, &errorMutex, &errors, i, start, end]() {
            try {
                auto data = http_.DownloadRange(url_, start, end);

                unsigned long long expected = end - start + 1;

                if (data.size() != expected) {
                    std::lock_guard<std::mutex> lock(errorMutex);
                    errors.push_back(
                            "Поток " + std::to_string(i) +
                            ": скачано " + std::to_string(data.size()) +
                            " байт из " + std::to_string(expected)
                    );
                    return;
                }

                writer.WriteSegment(start, data);

                progress.AddProgress(i, data.size());
                progress.MarkDone(i);
            }
            catch (const std::exception& ex) {
                std::lock_guard<std::mutex> lock(errorMutex);
                errors.push_back("Ошибка в потоке " + std::to_string(i) + ": " + ex.what());
            }
        });
    }

    bool running = true;

    std::thread progressThread([&]() {
        while (running) {
            progress.Print();
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
        }
        progress.Print();
        std::wcout << L"\n";
    });

    for (auto& t : workers)
        t.join();

    running = false;
    progressThread.join();

    unsigned long long downloaded = progress.GetTotalDownloaded();

    std::cout << "\n=== Итоговый отчёт ===\n";

    auto endTime = std::chrono::steady_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
    double speed = totalSize / (ms / 1000.0 + 1e-6);

    std::cout << "Размер: " << downloaded << "/" << totalSize << " байт\n";
    std::cout << "Время: " << ms << " мс\n";
    std::cout << "Скорость: " << speed << " B/s\n";
    // std::cout << "CRC32: " << std::hex << crc.Value() << std::dec << "\n";


    if (!errors.empty()) {
        std::cout << "\n=== Ошибка ===\n";
        std::cout << "Во время загрузки произошли ошибки.\n";
        std::cout << "Неудачных сегментов: " << errors.size() << "\n";

        std::cout << "Проблемные потоки: ";
        for (auto& e : errors) {

            size_t pos = e.find("Поток ");
            if (pos == std::string::npos)
                pos = e.find("потоке ");

            if (pos != std::string::npos) {
                pos = e.find_first_of("0123456789", pos);
                if (pos != std::string::npos) {
                    int id = std::stoi(e.substr(pos));
                    std::cout << id << " ";
                }
            }
        }

        std::cout << "\nФайл не был скачан полностью.\n";
    }
}
