#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analytics.h"
#include "auth.h"
#include "storage.h"
#include "transaction.h"

static bool loadTransactions(Transaction list[], int *count)
{
    FileStatus status = loadFromBinary(list, count);
    if (status == FILE_OK) {
        return true;
    }
    if (status != FILE_MISSING) {
        puts("Dung nap du lieu de bao toan tep goc.");
        return false;
    }

    puts("Khong tim thay data/transactions.dat. Dang khoi tao lai.");
    status = loadFromText(list, count);
    if (status == FILE_OK) {
        printf("Da nap %d giao dich tu data/transactions.txt.\n", *count);
    } else if (status == FILE_MISSING) {
        puts("Khong co ban van ban. Khoi tao danh sach rong.");
        *count = 0;
    } else {
        return false;
    }
    if (!saveToBinary(list, *count)) {
        return false;
    }
    puts("Da tao data/transactions.dat.");
    return true;
}

static void showTrash(Transaction list[], int count, const Budget *budget)
{
    int option;
    for (;;) {
        puts("\n----- THUNG RAC -----");
        listDeletedTransactions(list, count);
        if (!readIntInRange("1 Khoi phuc | 0 Quay lai: ", 0, 1, &option) || option == 0) {
            return;
        }
        restoreTransaction(list, count, budget);
    }
}

static void exportTransactions(const Transaction list[], int count)
{
    int confirm;
    puts("Xuat tat ca giao dich, ke ca thung rac, de thay noi dung " TEXT_FILE ".");
    if (readIntInRange("1 Xuat | 0 Huy: ", 0, 1, &confirm) && confirm &&
        saveToText(list, count)) {
        printf("Da xuat %d giao dich ra " TEXT_FILE ".\n", count);
    }
}

static void importTransactions(Transaction list[], int *count, const Budget *budget)
{
    static Transaction imported[MAX_TRANSACTIONS];
    int importedCount;
    FileStatus status = loadFromText(imported, &importedCount);
    if (status == FILE_MISSING) {
        puts("Khong tim thay " TEXT_FILE ".");
    }
    if (status != FILE_OK) {
        puts("Nhap that bai. Giao dich hien tai van duoc bao toan.");
        return;
    }

    int confirm;
    printf("Thay %d giao dich hien tai bang %d giao dich trong " TEXT_FILE ".\n",
           *count, importedCount);
    if (!readIntInRange("1 Nhap va thay the | 0 Huy: ", 0, 1, &confirm) || !confirm ||
        !saveToBinary(imported, importedCount)) {
        return;
    }
    memcpy(list, imported, (size_t)importedCount * sizeof *list);
    *count = importedCount;
    printf("Da nhap va luu %d giao dich.\n", *count);
    checkBudgetWarning(list, *count, budget, budget->month);
}

static void mainMenu(Transaction list[], int *count, Budget *budget)
{
    int option;
    for (;;) {
        puts("\n========== QUAN LY THU CHI CA NHAN ==========");
        puts(" 1. Them giao dich       2. Danh sach giao dich");
        puts(" 3. Sua giao dich        4. Xoa mem giao dich");
        puts(" 5. Thung rac            6. Tim kiem");
        puts(" 7. Sap xep              8. Thong ke theo thang");
        puts(" 9. Dat ngan sach       10. Xuat ra tep TXT");
        puts("11. Nhap tu tep TXT      0. Dang xuat");
        if (!readIntInRange("Chon: ", 0, 11, &option)) {
            return;
        }

        switch (option) {
            case 0: puts("Da dang xuat."); return;
            case 1: addTransaction(list, count, budget); break;
            case 2: listActiveTransactions(list, *count); break;
            case 3: updateTransaction(list, *count, budget); break;
            case 4: softDeleteTransaction(list, *count); break;
            case 5: showTrash(list, *count, budget); break;
            case 6: searchTransactions(list, *count); break;
            case 7: sortTransactions(list, *count); break;
            case 8: showMonthlyAnalytics(list, *count, budget); break;
            case 9: setMonthlyBudget(list, *count, budget); break;
            case 10: exportTransactions(list, *count); break;
            case 11: importTransactions(list, count, budget); break;
        }
    }
}

int main(void)
{
    if (!prepareStorage()) {
        return EXIT_FAILURE;
    }
    Account accounts[MAX_ACCOUNTS];
    int accountCount = loadUsers(accounts);
    if (accountCount == 0) {
        return EXIT_FAILURE;
    }

    static Transaction list[MAX_TRANSACTIONS];
    int count = 0;
    Budget budget = {0};
    bool dataLoaded = false;
    int option;
    while (!feof(stdin) && !ferror(stdin)) {
        puts("\n========== QUAN LY THU CHI | BAT DAU ==========");
        if (!readIntInRange("1 Dang nhap | 0 Thoat: ", 0, 1, &option) || option == 0) {
            break;
        }
        if (!loginScreen(accounts, accountCount)) {
            return feof(stdin) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if (!dataLoaded) {
            if (!loadTransactions(list, &count)) {
                return EXIT_FAILURE;
            }
            loadBudget(&budget);
            dataLoaded = true;
        }
        mainMenu(list, &count, &budget);
    }
    puts("Tam biet!");
    return ferror(stdin) ? EXIT_FAILURE : EXIT_SUCCESS;
}
