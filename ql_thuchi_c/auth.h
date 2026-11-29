#ifndef AUTH_H
#define AUTH_H

#include <stdbool.h>
#include "models.h"

int loadUsers(Account accounts[]);
bool loginScreen(const Account accounts[], int count);

#endif
