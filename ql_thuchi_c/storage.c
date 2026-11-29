#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif
#include "storage.h"
#include "transaction.h"

#ifdef _WIN32
static HANDLE dataLock;

static void releaseStorage(void)
{
    CloseHandle(dataLock);
}

static bool useExecutableDirectory(void)
{
    char path[MAX_PATH];
    DWORD length = GetModuleFileNameA(NULL, path, sizeof path);
    if (length == 0 || length >= sizeof path) {
        return false;
    }
    char *separator = strrchr(path, '\\');
    if (separator == NULL) {
        return false;
    }
    separator[1] = '\0';
    return SetCurrentDirectoryA(path) != 0;
}
#else
static int dataLock;

static void releaseStorage(void)
{
    close(dataLock);
}
#endif

bool prepareStorage(void)
{
#ifdef _WIN32
    if (!useExecutableDirectory()) {
        fputs("Khong xac dinh duoc thu muc cua chuong trinh.\n", stderr);
        return false;
    }
    int result = _mkdir("data");
#else
    int result = mkdir("data", 0755);
#endif
    if (result != 0 && errno != EEXIST) {
        fputs("Khong tao duoc thu muc data/.\n", stderr);
        return false;
    }

    /* Chi mot tien trinh tai mot thoi diem duoc sua so giao dich. */
#ifdef _WIN32
    dataLock = CreateFileA("data/.lock", GENERIC_READ | GENERIC_WRITE | DELETE, 0,
                           NULL, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, NULL);
    bool locked = dataLock != INVALID_HANDLE_VALUE;
#else
    dataLock = open("data/.lock", O_RDWR | O_CREAT, 0600);
    bool locked = dataLock >= 0 && flock(dataLock, LOCK_EX | LOCK_NB) == 0;
    if (!locked && dataLock >= 0) {
        close(dataLock);
    }
#endif
    if (!locked) {
        fputs("Khong khoa duoc data/. Dong phien dang chay hoac kiem tra quyen thu muc.\n",
              stderr);
        return false;
    }
    if (atexit(releaseStorage) != 0) {
        releaseStorage();
        fputs("Khong the khoi tao luu tru.\n", stderr);
        return false;
    }
    return true;
}

bool splitFields(char *line, char *fields[], int count)
{
    if (strncmp(line, "\xEF\xBB\xBF", 3) == 0) {
        line += 3; /* Chap nhan BOM UTF-8 tu Notepad. */
    }
    for (int i = 0; i < count; ++i) {
        fields[i] = line;
        char *separator = strchr(line, '|');
        if (i == count - 1) {
            return separator == NULL;
        }
        if (separator == NULL) {
            return false;
        }
        *separator = '\0';
        line = separator + 1;
    }
    return false;
}

static FileStatus openReadError(const char *path)
{
    if (errno == ENOENT) {
        return FILE_MISSING;
    }
    fprintf(stderr, "Khong mo duoc %s de doc.\n", path);
    return FILE_IO_ERROR;
}

static FileStatus finishRead(FILE *file, const char *path, FileStatus status)
{
    if (ferror(file)) {
        status = FILE_IO_ERROR;
    }
    if (fclose(file) != 0) {
        status = FILE_IO_ERROR;
    }
    if (status == FILE_IO_ERROR) {
        fprintf(stderr, "Loi doc %s.\n", path);
    }
    return status;
}

static bool parseTransaction(char *line, Transaction *item)
{
    char *fields[7];
    if (!splitFields(line, fields, 7) ||
        !parseInt(fields[0], 1, INT_MAX, &item->id) ||
        !parseInt(fields[1], INCOME, EXPENSE, &item->type) ||
        !parseAmount(fields[3], &item->amount) ||
        !parseInt(fields[6], 0, 1, &item->isDeleted) ||
        strlen(fields[2]) >= sizeof item->category ||
        strlen(fields[4]) >= sizeof item->date ||
        strlen(fields[5]) >= sizeof item->note) {
        return false;
    }
    strcpy(item->category, fields[2]);
    strcpy(item->date, fields[4]);
    strcpy(item->note, fields[5]);
    return isValidTransaction(item);
}

FileStatus loadFromText(Transaction list[], int *count)
{
    FILE *file = fopen(TEXT_FILE, "rb");
    if (file == NULL) {
        return openReadError(TEXT_FILE);
    }
    char line[512];
    int loaded = 0;
    size_t lineNumber = 0;
    FileStatus status = FILE_OK;
    LineStatus lineStatus;
    while ((lineStatus = readStreamLine(file, line, sizeof line)) != LINE_END) {
        ++lineNumber;
        if (lineStatus == LINE_ERROR) {
            status = FILE_IO_ERROR;
            break;
        }
        if (lineStatus == LINE_OK && line[0] == '\0') {
            continue;
        }
        Transaction item = {0};
        if (lineStatus == LINE_INVALID || loaded >= MAX_TRANSACTIONS ||
            !parseTransaction(line, &item) || findIndexById(list, loaded, item.id) >= 0) {
            fprintf(stderr, "%s dong %zu: du lieu sai, ID trung hoac danh sach vuot gioi han.\n",
                    TEXT_FILE, lineNumber);
            status = FILE_INVALID;
            break;
        }
        list[loaded++] = item;
    }
    status = finishRead(file, TEXT_FILE, status);
    if (status == FILE_OK) {
        *count = loaded;
    }
    return status;
}

FileStatus loadFromBinary(Transaction list[], int *count)
{
    FILE *file = fopen(BINARY_FILE, "rb");
    if (file == NULL) {
        return openReadError(BINARY_FILE);
    }
    int loaded;
    bool valid = fread(&loaded, sizeof loaded, 1, file) == 1 &&
                 loaded >= 0 && loaded <= MAX_TRANSACTIONS &&
                 fread(list, sizeof *list, (size_t)loaded, file) == (size_t)loaded &&
                 fgetc(file) == EOF;
    for (int i = 0; valid && i < loaded; ++i) {
        valid = isValidTransaction(&list[i]) && findIndexById(list, i, list[i].id) < 0;
    }
    FileStatus status = finishRead(file, BINARY_FILE, valid ? FILE_OK : FILE_INVALID);
    if (status == FILE_OK) {
        *count = loaded;
    } else if (status == FILE_INVALID) {
        fprintf(stderr, "%s bi hong hoac khong dung bo cuc struct.\n", BINARY_FILE);
    }
    return status;
}

FileStatus loadBudget(Budget *budget)
{
    FILE *file = fopen(BUDGET_FILE, "rb");
    if (file == NULL) {
        return openReadError(BUDGET_FILE);
    }
    Budget candidate = {0};
    char line[128];
    char *fields[2];
    bool valid = readStreamLine(file, line, sizeof line) == LINE_OK &&
                 splitFields(line, fields, 2) && isValidMonth(fields[0]) &&
                 parseAmount(fields[1], &candidate.limit) &&
                 fgetc(file) == EOF;
    if (valid) {
        strcpy(candidate.month, fields[0]);
    }
    FileStatus status = finishRead(file, BUDGET_FILE, valid ? FILE_OK : FILE_INVALID);
    if (status == FILE_OK) {
        *budget = candidate;
    } else if (status == FILE_INVALID) {
        fprintf(stderr, "%s khong hop le. Dinh dang: YYYY-MM|SoTien.\n", BUDGET_FILE);
    }
    return status;
}

static FILE *openTemporary(const char *path, const char *mode, char temporary[64])
{
    snprintf(temporary, 64, "%s.tmp", path);
    FILE *file = fopen(temporary, mode);
    if (file == NULL) {
        fprintf(stderr, "Khong mo duoc tep tam cua %s de ghi.\n", path);
    }
    return file;
}

/* Ghi xong tep tam moi thay tep chinh, de tranh mat ban cu khi loi ghi. */
static bool finishWrite(FILE *file, const char *temporary, const char *path, bool written)
{
    if (fclose(file) != 0) {
        written = false;
    }
    if (written) {
#ifdef _WIN32
        written = MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        written = rename(temporary, path) == 0;
#endif
    }
    if (!written) {
        remove(temporary);
        fprintf(stderr, "Khong luu duoc %s. Thay doi chua duoc ap dung.\n", path);
    }
    return written;
}

bool saveToBinary(const Transaction list[], int count)
{
    char temporary[64];
    FILE *file = openTemporary(BINARY_FILE, "wb", temporary);
    if (file == NULL) {
        return false;
    }
    bool written = fwrite(&count, sizeof count, 1, file) == 1 &&
                   fwrite(list, sizeof *list, (size_t)count, file) == (size_t)count;
    return finishWrite(file, temporary, BINARY_FILE, written);
}

bool saveToText(const Transaction list[], int count)
{
    char temporary[64];
    FILE *file = openTemporary(TEXT_FILE, "w", temporary);
    if (file == NULL) {
        return false;
    }
    bool written = true;
    for (int i = 0; written && i < count; ++i) {
        const Transaction *item = &list[i];
        written = fprintf(file, "%d|%d|%s|%.2f|%s|%s|%d\n", item->id, item->type,
                          item->category, item->amount, item->date, item->note,
                          item->isDeleted) >= 0;
    }
    return finishWrite(file, temporary, TEXT_FILE, written);
}

bool saveBudget(const Budget *budget)
{
    char temporary[64];
    FILE *file = openTemporary(BUDGET_FILE, "w", temporary);
    if (file == NULL) {
        return false;
    }
    bool written = fprintf(file, "%s|%.2f\n", budget->month, budget->limit) >= 0;
    return finishWrite(file, temporary, BUDGET_FILE, written);
}
