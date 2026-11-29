#include <stdio.h>
#include <string.h>
#include "analytics.h"
#include "storage.h"
#include "transaction.h"

#define BAR_WIDTH 24

typedef struct {
    char name[30];
    long long spending;
} CategoryTotal;

static bool isInMonth(const Transaction *item, const char *month)
{
    return !item->isDeleted && strncmp(item->date, month, 7) == 0;
}

void searchTransactions(const Transaction list[], int count)
{
    int criterion;
    if (!readIntInRange("Tim theo (1 Tu khoa, 2 Thang, 0 Quay lai): ", 0, 2, &criterion) ||
        criterion == 0) {
        return;
    }

    char keyword[100];
    char month[8];
    if (criterion == 1) {
        if (!readNonEmptyString("Tu khoa trong danh muc hoac mo ta: ", keyword, sizeof keyword)) {
            return;
        }
    } else if (!readMonth("Thang (YYYY-MM): ", month)) {
        return;
    }

    int found = 0;
    for (int i = 0; i < count; ++i) {
        const Transaction *item = &list[i];
        if (item->isDeleted) {
            continue;
        }
        bool matches = criterion == 1 ?
            (containsIgnoreCase(item->category, keyword) || containsIgnoreCase(item->note, keyword)) :
            isInMonth(item, month);
        if (matches) {
            if (found++ == 0) {
                printTransactionHeader();
            }
            printTransactionRow(item);
        }
    }
    if (found == 0) {
        puts("Khong tim thay giao dich phu hop.");
    } else {
        printf("So ket qua: %d\n", found);
    }
}

static bool comesBefore(const Transaction *left, const Transaction *right,
                        int criterion, bool descending)
{
    int order;
    if (criterion == 1) {
        order = (left->amount > right->amount) - (left->amount < right->amount);
    } else {
        order = strcmp(left->date, right->date);
    }
    if (order == 0) {
        return left->id < right->id;
    }
    return descending ? order > 0 : order < 0;
}

void sortTransactions(const Transaction list[], int count)
{
    Transaction temp[MAX_TRANSACTIONS];
    int active = 0;
    for (int i = 0; i < count; ++i) {
        if (!list[i].isDeleted) {
            temp[active++] = list[i];
        }
    }
    if (active == 0) {
        puts("Khong co giao dich dang hoat dong de sap xep.");
        return;
    }

    int criterion;
    int direction;
    if (!readIntInRange("Sap xep theo (1 So tien, 2 Ngay, 0 Quay lai): ", 0, 2, &criterion) ||
        criterion == 0 ||
        !readIntInRange("Thu tu (1 Tang dan, 2 Giam dan): ", 1, 2, &direction)) {
        return;
    }

    /* Sap xep chen tren ban sao: thu tu trong so giao dich khong doi. */
    for (int i = 1; i < active; ++i) {
        Transaction current = temp[i];
        int position = i;
        while (position > 0 && comesBefore(&current, &temp[position - 1], criterion, direction == 2)) {
            temp[position] = temp[position - 1];
            --position;
        }
        temp[position] = current;
    }
    listActiveTransactions(temp, active);
}

/* Cong don theo don vi 0.01 de cac moc 80% va 100% tinh chinh xac. */
static void printMoney(long long amount)
{
    if (amount < 0) {
        printf("-");
        amount = -amount;
    }
    printf("%lld.%02lld VND", amount / 100, amount % 100);
}

void checkBudgetWarning(const Transaction list[], int count, const Budget *budget,
                        const char *month)
{
    if (budget->limit == 0 || strncmp(budget->month, month, 7) != 0) {
        return;
    }

    long long spending = 0;
    for (int i = 0; i < count; ++i) {
        if (isInMonth(&list[i], month) && list[i].type == EXPENSE) {
            spending += amountInCents(list[i].amount);
        }
    }
    long long limit = amountInCents(budget->limit);
    printf("Ngan sach %s: da chi ", budget->month);
    printMoney(spending);
    printf(" / ");
    printMoney(limit);
    printf(" (%.2f%%).\n", 100.0 * (double)spending / (double)limit);

    if (spending > limit) {
        puts("CANH BAO: Da vuot 100% han muc!");
    } else if (spending == limit) {
        puts("CANH BAO: Da cham 100% han muc.");
    } else if (spending * 5 >= limit * 4) {
        puts("CANH BAO: Da dat it nhat 80% han muc.");
    }
}

void setMonthlyBudget(const Transaction list[], int count, Budget *budget)
{
    Budget updated = {0};
    puts("Chi luu mot han muc. Luu moi se thay han muc hien tai.");
    if (budget->limit > 0) {
        printf("Hien tai: %s, ", budget->month);
        printMoney(amountInCents(budget->limit));
        puts(".");
    }
    if (!readMonth("Thang ap dung (YYYY-MM): ", updated.month) ||
        !readPositiveDouble("Han muc chi (VND): ", &updated.limit) ||
        !saveBudget(&updated)) {
        return;
    }
    *budget = updated;
    puts("Da luu han muc.");
    checkBudgetWarning(list, count, budget, budget->month);
}

static void addCategory(CategoryTotal categories[], int *count, const Transaction *item)
{
    int index = 0;
    while (index < *count) {
        if (strlen(categories[index].name) == strlen(item->category) &&
            containsIgnoreCase(categories[index].name, item->category)) {
            break;
        }
        ++index;
    }
    if (index == *count) {
        strcpy(categories[index].name, item->category);
        categories[index].spending = 0;
        ++*count;
    }
    categories[index].spending += amountInCents(item->amount);
}

static void printCategoryChart(const CategoryTotal categories[], int count, long long total)
{
    puts("\nTY TRONG CHI TIEU THEO DANH MUC");
    if (count == 0) {
        puts("Khong co khoan chi trong thang.");
        return;
    }
    for (int i = 0; i < count; ++i) {
        double fraction = (double)categories[i].spending / (double)total;
        int filled = (int)(fraction * BAR_WIDTH + 0.5);
        printf("%-29s [", categories[i].name);
        for (int column = 0; column < BAR_WIDTH; ++column) {
            putchar(column < filled ? '#' : '.');
        }
        printf("] %6.2f%%  ", 100.0 * fraction);
        printMoney(categories[i].spending);
        putchar('\n');
    }
}

void showMonthlyAnalytics(const Transaction list[], int count, const Budget *budget)
{
    char month[8];
    if (!readMonth("Thong ke thang (YYYY-MM): ", month)) {
        return;
    }
    long long income = 0;
    long long spending = 0;
    CategoryTotal categories[MAX_TRANSACTIONS];
    int categoryCount = 0;
    for (int i = 0; i < count; ++i) {
        const Transaction *item = &list[i];
        if (!isInMonth(item, month)) {
            continue;
        }
        if (item->type == INCOME) {
            income += amountInCents(item->amount);
        } else {
            spending += amountInCents(item->amount);
            addCategory(categories, &categoryCount, item);
        }
    }

    printf("\nTHONG KE THANG %s\n", month);
    printf("Tong thu : ");
    printMoney(income);
    printf("\nTong chi : ");
    printMoney(spending);
    printf("\nSo du    : ");
    printMoney(income - spending);
    putchar('\n');
    printCategoryChart(categories, categoryCount, spending);
    if (budget->limit == 0 || strcmp(budget->month, month) != 0) {
        puts("Thang nay chua co han muc.");
    } else {
        checkBudgetWarning(list, count, budget, month);
    }
}
