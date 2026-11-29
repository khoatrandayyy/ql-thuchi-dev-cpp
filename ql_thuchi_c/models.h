#ifndef MODELS_H
#define MODELS_H

#define MAX_TRANSACTIONS 1000
#define MAX_ACCOUNTS 2
#define MAX_AMOUNT 1000000000000.0

#define USERS_FILE "data/users.txt"
#define TEXT_FILE "data/transactions.txt"
#define BINARY_FILE "data/transactions.dat"
#define BUDGET_FILE "data/budget.txt"

enum TransactionType { INCOME = 1, EXPENSE = 2 };

typedef struct {
    int id;
    int type;
    char category[30];
    double amount;
    char date[11];
    char note[100];
    int isDeleted;
} Transaction;

typedef struct {
    char username[32];
    char password[64];
} Account;

typedef struct {
    char month[8];
    double limit;
} Budget;

#endif
