#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "transaction.h"
#include "analytics.h"
#include "storage.h"

/* Doc ca dong de du lieu thua khong tro thanh lenh menu tiep theo. */
static void clearInputBuffer(FILE *stream)
{
    int character;
    do {
        character = fgetc(stream);
    } while (character != '\n' && character != EOF);
}

LineStatus readStreamLine(FILE *stream, char *line, size_t capacity)
{
    size_t length = 0;
    int character;
    while ((character = fgetc(stream)) != EOF && character != '\n') {
        if (character == '\r') {
            character = fgetc(stream);
            if (character == '\n' || character == EOF) {
                break;
            }
            clearInputBuffer(stream);
            return ferror(stream) ? LINE_ERROR : LINE_INVALID;
        }
        if (character == '\0' || length + 1 >= capacity) {
            clearInputBuffer(stream);
            return ferror(stream) ? LINE_ERROR : LINE_INVALID;
        }
        line[length++] = (char)character;
    }

    line[length] = '\0';
    if (ferror(stream)) {
        return LINE_ERROR;
    }
    return character == EOF && length == 0 ? LINE_END : LINE_OK;
}

static bool readLineSafe(const char *prompt, char *line, size_t capacity)
{
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        LineStatus status = readStreamLine(stdin, line, capacity);
        if (status == LINE_END || status == LINE_ERROR) {
            return false;
        }
        if (status == LINE_INVALID) {
            printf("Dong qua dai hoac chua ky tu loi (toi da %zu byte).\n", capacity - 1);
            continue;
        }

        char *start = line;
        while (isspace((unsigned char)*start)) {
            ++start;
        }
        size_t length = strlen(start);
        while (length > 0 && isspace((unsigned char)start[length - 1])) {
            --length;
        }
        memmove(line, start, length);
        line[length] = '\0';
        return true;
    }
}

bool isTextField(const char *text)
{
    bool hasContent = false;
    for (; *text; ++text) {
        unsigned char character = (unsigned char)*text;
        if (character == '|' || iscntrl(character)) {
            return false;
        }
        if (!isspace(character)) {
            hasContent = true;
        }
    }
    return hasContent;
}

bool readNonEmptyString(const char *prompt, char *value, size_t capacity)
{
    while (readLineSafe(prompt, value, capacity)) {
        if (isTextField(value)) {
            return true;
        }
        puts("Khong duoc de trong hoac dung ky tu '|'/ky tu dieu khien.");
    }
    return false;
}

bool parseInt(const char *text, int min, int max, int *value)
{
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno != 0 || end == text || *end || number < min || number > max) {
        return false;
    }
    *value = (int)number;
    return true;
}

bool readIntInRange(const char *prompt, int min, int max, int *value)
{
    char line[64];
    while (readLineSafe(prompt, line, sizeof line)) {
        if (parseInt(line, min, max, value)) {
            return true;
        }
        printf("Nhap so nguyen tu %d den %d.\n", min, max);
    }
    return false;
}

long long amountInCents(double amount)
{
    return (long long)(amount * 100.0 + 0.5);
}

static bool isValidAmount(double amount)
{
    return isfinite(amount) && amount >= 0.01 && amount <= MAX_AMOUNT &&
           (double)amountInCents(amount) / 100.0 == amount;
}

bool parseAmount(const char *text, double *value)
{
    if (strspn(text, "0123456789.") != strlen(text)) {
        return false;
    }
    const char *decimal = strchr(text, '.');
    if (decimal != NULL && strlen(decimal + 1) > 2) {
        return false;
    }
    char *end;
    errno = 0;
    double amount = strtod(text, &end);
    if (errno != 0 || end == text || *end || !isValidAmount(amount)) {
        return false;
    }
    *value = amount;
    return true;
}

bool readPositiveDouble(const char *prompt, double *value)
{
    char line[64];
    while (readLineSafe(prompt, line, sizeof line)) {
        if (parseAmount(line, value)) {
            return true;
        }
        puts("Nhap tu 0.01 den 1000000000000, toi da 2 chu so sau dau cham.");
    }
    return false;
}

static bool hasDigits(const char *text, size_t count)
{
    return strspn(text, "0123456789") >= count;
}

static int twoDigits(const char *text)
{
    return (text[0] - '0') * 10 + (text[1] - '0');
}

bool isValidMonth(const char *month)
{
    if (strlen(month) != 7 || !hasDigits(month, 4) || month[4] != '-' ||
        !hasDigits(month + 5, 2)) {
        return false;
    }
    int number = twoDigits(month + 5);
    return strncmp(month, "0000", 4) != 0 && number >= 1 && number <= 12;
}

bool isValidDate(const char *date)
{
    static const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (strlen(date) != 10 || date[7] != '-' || !hasDigits(date + 8, 2)) {
        return false;
    }
    char month[8];
    memcpy(month, date, 7);
    month[7] = '\0';
    if (!isValidMonth(month)) {
        return false;
    }

    int year = twoDigits(date) * 100 + twoDigits(date + 2);
    int monthNumber = twoDigits(date + 5);
    int day = twoDigits(date + 8);
    int lastDay = daysInMonth[monthNumber - 1];
    if (monthNumber == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) {
        ++lastDay;
    }
    return day >= 1 && day <= lastDay;
}

bool readMonth(const char *prompt, char month[8])
{
    while (readLineSafe(prompt, month, 8)) {
        if (isValidMonth(month)) {
            return true;
        }
        puts("Thang khong hop le. Vi du: 2026-11.");
    }
    return false;
}

bool containsIgnoreCase(const char *text, const char *keyword)
{
    if (*keyword == '\0') {
        return true;
    }
    for (; *text; ++text) {
        size_t i = 0;
        while (text[i] && keyword[i] &&
               tolower((unsigned char)text[i]) == tolower((unsigned char)keyword[i])) {
            ++i;
        }
        if (keyword[i] == '\0') {
            return true;
        }
    }
    return false;
}

bool isValidTransaction(const Transaction *item)
{
    return item->id > 0 &&
           (item->type == INCOME || item->type == EXPENSE) &&
           (item->isDeleted == 0 || item->isDeleted == 1) &&
           isValidAmount(item->amount) &&
           memchr(item->category, '\0', sizeof item->category) != NULL &&
           memchr(item->date, '\0', sizeof item->date) != NULL &&
           memchr(item->note, '\0', sizeof item->note) != NULL &&
           isTextField(item->category) && isValidDate(item->date) && isTextField(item->note);
}

int findIndexById(const Transaction list[], int count, int id)
{
    for (int i = 0; i < count; ++i) {
        if (list[i].id == id) {
            return i;
        }
    }
    return -1;
}

static bool readDetails(Transaction *item)
{
    if (!readIntInRange("Loai (1 Thu, 2 Chi): ", INCOME, EXPENSE, &item->type) ||
        !readNonEmptyString("Danh muc: ", item->category, sizeof item->category) ||
        !readPositiveDouble("So tien (VND): ", &item->amount)) {
        return false;
    }
    while (readLineSafe("Ngay (YYYY-MM-DD): ", item->date, sizeof item->date)) {
        if (isValidDate(item->date)) {
            return readNonEmptyString("Mo ta: ", item->note, sizeof item->note);
        }
        puts("Ngay khong hop le. Kiem tra thang, so ngay va nam nhuan.");
    }
    return false;
}

void printTransactionHeader(void)
{
    printf("\n%-10s %-4s %-29s %16s %-10s %s\n",
           "ID", "Loai", "Danh muc", "So tien (VND)", "Ngay", "Mo ta");
    puts("---------- ---- ----------------------------- ---------------- ---------- ---------");
}

void printTransactionRow(const Transaction *item)
{
    printf("%-10d %-4s %-29s %16.2f %-10s %s\n",
           item->id, item->type == INCOME ? "Thu" : "Chi",
           item->category, item->amount, item->date, item->note);
}

static void listByStatus(const Transaction list[], int count, int deleted)
{
    int shown = 0;
    for (int i = 0; i < count; ++i) {
        if (list[i].isDeleted == deleted) {
            if (shown++ == 0) {
                printTransactionHeader();
            }
            printTransactionRow(&list[i]);
        }
    }
    if (shown == 0) {
        puts(deleted ? "Thung rac rong." : "Khong co giao dich dang hoat dong.");
    } else {
        printf("So giao dich: %d\n", shown);
    }
}

void listActiveTransactions(const Transaction list[], int count)
{
    listByStatus(list, count, 0);
}

void listDeletedTransactions(const Transaction list[], int count)
{
    listByStatus(list, count, 1);
}

/* Cap nhat RAM va hoan lai neu khong the ghi file. */
static bool saveChange(Transaction list[], int count, int index, Transaction item)
{
    Transaction previous = list[index];
    list[index] = item;
    if (saveToBinary(list, count)) {
        return true;
    }
    list[index] = previous;
    return false;
}

bool addTransaction(Transaction list[], int *count, const Budget *budget)
{
    if (*count == MAX_TRANSACTIONS) {
        puts("Danh sach da day (tinh ca giao dich trong thung rac).");
        return false;
    }
    Transaction item = {0};
    if (!readIntInRange("ID giao dich moi: ", 1, INT_MAX, &item.id)) {
        return false;
    }
    if (findIndexById(list, *count, item.id) >= 0) {
        puts("ID da ton tai (kiem tra ca thung rac).");
        return false;
    }
    if (!readDetails(&item)) {
        return false;
    }
    list[*count] = item;
    if (!saveToBinary(list, *count + 1)) {
        return false;
    }
    ++*count;
    puts("Da them va luu giao dich.");
    if (item.type == EXPENSE) {
        checkBudgetWarning(list, *count, budget, item.date);
    }
    return true;
}

static int selectTransaction(const Transaction list[], int count, int deleted)
{
    int id;
    if (!readIntInRange("Nhap ID giao dich: ", 1, INT_MAX, &id)) {
        return -1;
    }
    int index = findIndexById(list, count, id);
    if (index < 0 || list[index].isDeleted != deleted) {
        puts(deleted ? "Khong tim thay ID trong thung rac."
                     : "Khong tim thay ID dang hoat dong.");
        return -1;
    }
    return index;
}

bool updateTransaction(Transaction list[], int count, const Budget *budget)
{
    int index = selectTransaction(list, count, 0);
    if (index < 0) {
        return false;
    }
    printTransactionHeader();
    printTransactionRow(&list[index]);
    puts("Nhap thong tin moi. ID duoc giu nguyen.");
    Transaction item = list[index];
    if (!readDetails(&item) || !saveChange(list, count, index, item)) {
        return false;
    }
    puts("Da cap nhat va luu giao dich.");
    if (item.type == EXPENSE) {
        checkBudgetWarning(list, count, budget, item.date);
    }
    return true;
}

bool softDeleteTransaction(Transaction list[], int count)
{
    int index = selectTransaction(list, count, 0);
    int confirm;
    if (index < 0 || !readIntInRange("Chuyen vao thung rac? (1 Co, 0 Huy): ", 0, 1, &confirm) ||
        !confirm) {
        return false;
    }
    Transaction item = list[index];
    item.isDeleted = 1;
    if (!saveChange(list, count, index, item)) {
        return false;
    }
    puts("Da chuyen giao dich vao thung rac.");
    return true;
}

bool restoreTransaction(Transaction list[], int count, const Budget *budget)
{
    int index = selectTransaction(list, count, 1);
    if (index < 0) {
        return false;
    }
    Transaction item = list[index];
    item.isDeleted = 0;
    if (!saveChange(list, count, index, item)) {
        return false;
    }
    puts("Da khoi phuc va luu giao dich.");
    if (item.type == EXPENSE) {
        checkBudgetWarning(list, count, budget, item.date);
    }
    return true;
}
