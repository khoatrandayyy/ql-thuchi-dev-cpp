#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <stdbool.h>
#include <stdio.h>
#include "models.h"

typedef enum { LINE_OK, LINE_END, LINE_INVALID, LINE_ERROR } LineStatus;

LineStatus readStreamLine(FILE *stream, char *line, size_t capacity);
bool readNonEmptyString(const char *prompt, char *value, size_t capacity);
bool readIntInRange(const char *prompt, int min, int max, int *value);
bool readPositiveDouble(const char *prompt, double *value);
bool parseInt(const char *text, int min, int max, int *value);
bool parseAmount(const char *text, double *value);
bool isTextField(const char *text);
bool isValidMonth(const char *month);
bool isValidDate(const char *date);
bool readMonth(const char *prompt, char month[8]);
bool containsIgnoreCase(const char *text, const char *keyword);
long long amountInCents(double amount);

bool isValidTransaction(const Transaction *transaction);
int findIndexById(const Transaction list[], int count, int id);
bool addTransaction(Transaction list[], int *count, const Budget *budget);
void listActiveTransactions(const Transaction list[], int count);
bool updateTransaction(Transaction list[], int count, const Budget *budget);
bool softDeleteTransaction(Transaction list[], int count);
void listDeletedTransactions(const Transaction list[], int count);
bool restoreTransaction(Transaction list[], int count, const Budget *budget);
void printTransactionHeader(void);
void printTransactionRow(const Transaction *transaction);

#endif
