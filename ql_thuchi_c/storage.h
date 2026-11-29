#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include "models.h"

typedef enum { FILE_OK, FILE_MISSING, FILE_INVALID, FILE_IO_ERROR } FileStatus;

bool prepareStorage(void);
bool splitFields(char *line, char *fields[], int count);
FileStatus loadFromText(Transaction list[], int *count);
bool saveToText(const Transaction list[], int count);
FileStatus loadFromBinary(Transaction list[], int *count);
bool saveToBinary(const Transaction list[], int count);
FileStatus loadBudget(Budget *budget);
bool saveBudget(const Budget *budget);

#endif
