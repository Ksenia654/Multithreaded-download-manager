cmake_minimum_required(VERSION 3.26)
project(OSISP_Kursach)

set(CMAKE_CXX_STANDARD 17)

add_definitions(-DUNICODE -D_UNICODE)

add_executable(OSISP_Kursach
        main.cpp
        DownloadManager.cpp
        DownloadManager.h
        FileWriter.cpp
        FileWriter.h
        HttpClient.cpp
        HttpClient.h
        Url.cpp
        Url.h
        Progress.h
        Progress.cpp
)

target_link_libraries(OSISP_Kursach
        winhttp
)


