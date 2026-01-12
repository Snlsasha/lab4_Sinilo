#include <windows.h>
#include <iostream>
#include <vector>
#include <ctime>
#include <iomanip>

using namespace std;

// --- ЧАСТИНА 1: Атрибути файлу ---
void printFileAttributes(const char* filePath) {
    WIN32_FILE_ATTRIBUTE_DATA fileInfo;
    if (GetFileAttributesExA(filePath, GetFileExInfoStandard, &fileInfo)) {
        cout << "\n=== Атрибути файлу: " << filePath << " ===\n";
        cout << "Розмір: " << ((unsigned long long)fileInfo.nFileSizeHigh << 32 | fileInfo.nFileSizeLow) / (1024 * 1024) << " MB\n";
        
        SYSTEMTIME st;
        FileTimeToSystemTime(&fileInfo.ftCreationTime, &st);
        cout << "Час створення: " << st.wDay << "." << st.wMonth << "." << st.wYear << endl;

        if (fileInfo.dwFileAttributes & FILE_ATTRIBUTE_READONLY) cout << "- Тільки для читання\n";
        if (fileInfo.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) cout << "- Прихований\n";
        if (fileInfo.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) cout << "- Системний\n";
    } else {
        cout << "Файл не знайдено для аналізу атрибутів.\n";
    }
}

// --- ЧАСТИНА 2: Порівняння продуктивності ---
void comparePerformance(const char* filePath) {
    const int bufferSize = 65536; // 64 KB
    char* buffer = new char[bufferSize];

    // 1. Стандартна бібліотека C (fopen)
    clock_t start = clock();
    FILE* f = fopen(filePath, "rb");
    if (f) {
        while (fread(buffer, 1, bufferSize, f) > 0);
        fclose(f);
        cout << "Час (C fopen/fread): " << (double)(clock() - start) / CLOCKS_PER_SEC << " сек\n";
    }

    // 2. Windows API (CreateFile)
    start = clock();
    HANDLE hFile = CreateFileA(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile != INVALID_HANDLE_VALUE) {
        DWORD bytesRead;
        while (ReadFile(hFile, buffer, bufferSize, &bytesRead, NULL) && bytesRead > 0);
        CloseHandle(hFile);
        cout << "Час (WinAPI CreateFile/ReadFile): " << (double)(clock() - start) / CLOCKS_PER_SEC << " сек\n";
    }
    delete[] buffer;
}

// --- ЧАСТИНА 3: Асинхронне читання ---
void asyncRead(const char* filePath) {
    HANDLE hFile = CreateFileA(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return;

    OVERLAPPED ol = {0};
    char buffer[1024];
    DWORD bytesRead;

    cout << "Початок асинхронного читання...\n";
    BOOL result = ReadFile(hFile, buffer, 1024, &bytesRead, &ol);

    if (!result && GetLastError() == ERROR_IO_PENDING) {
        cout << "Операція в процесі... Очікуємо.\n";
        WaitForSingleObject(hFile, INFINITE);
        GetOverlappedResult(hFile, &ol, &bytesRead, FALSE);
    }
    cout << "Асинхронно прочитано: " << bytesRead << " байт.\n";
    CloseHandle(hFile);
}

int main() {
    const char* testFile = "test_large.bin"; 

    printFileAttributes(testFile);
    comparePerformance(testFile);
    asyncRead(testFile);

    return 0;
}