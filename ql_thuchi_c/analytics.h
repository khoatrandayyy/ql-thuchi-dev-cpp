#ifndef ANALYTICS_H
#define ANALYTICS_H

#include "models.h"

void searchTransactions(const Transaction list[], int count);
void sortTransactions(const Transaction list[], int count);
void showMonthlyAnalytics(const Transaction list[], int count, const Budget *budget);
void setMonthlyBudget(const Transaction list[], int count, Budget *budget);
void checkBudgetWarning(const Transaction list[], int count, const Budget *budget,
                        const char *month);

#endif
