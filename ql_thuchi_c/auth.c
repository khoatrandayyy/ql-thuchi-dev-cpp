#include <stdio.h>
#include <string.h>
#include "auth.h"
#include "storage.h"
#include "transaction.h"

#define MAX_LOGIN_ATTEMPTS 5

int loadUsers(Account accounts[])
{
    FILE *file = fopen(USERS_FILE, "rb");
    if (file == NULL) {
        fprintf(stderr, "Khong mo duoc %s.\n", USERS_FILE);
        return 0;
    }

    char line[128];
    char *fields[2];
    int count = 0;
    LineStatus status;
    while ((status = readStreamLine(file, line, sizeof line)) == LINE_OK) {
        if (line[0] == '\0') {
            continue;
        }
        if (count >= MAX_ACCOUNTS || !splitFields(line, fields, 2) ||
            !isTextField(fields[0]) || !isTextField(fields[1]) ||
            fields[0][0] == ' ' || fields[1][0] == ' ' ||
            fields[0][strlen(fields[0]) - 1] == ' ' || fields[1][strlen(fields[1]) - 1] == ' ' ||
            strlen(fields[0]) >= sizeof accounts[count].username ||
            strlen(fields[1]) >= sizeof accounts[count].password ||
            (count == 1 && strcmp(accounts[0].username, fields[0]) == 0)) {
            status = LINE_INVALID;
            break;
        }
        strcpy(accounts[count].username, fields[0]);
        strcpy(accounts[count].password, fields[1]);
        ++count;
    }
    if (fclose(file) != 0 || status != LINE_END || count == 0) {
        fprintf(stderr, "%s can 1-2 tai khoan, moi dong la username|password.\n", USERS_FILE);
        return 0;
    }
    return count;
}

bool loginScreen(const Account accounts[], int count)
{
    Account input;
    for (int attempt = 1; attempt <= MAX_LOGIN_ATTEMPTS; ++attempt) {
        if (!readNonEmptyString("Tai khoan: ", input.username, sizeof input.username) ||
            !readNonEmptyString("Mat khau: ", input.password, sizeof input.password)) {
            return false;
        }
        for (int i = 0; i < count; ++i) {
            if (strcmp(accounts[i].username, input.username) == 0 &&
                strcmp(accounts[i].password, input.password) == 0) {
                printf("Dang nhap thanh cong. Xin chao, %s!\n", input.username);
                return true;
            }
        }
        printf("Sai tai khoan hoac mat khau. Con %d lan thu.\n", MAX_LOGIN_ATTEMPTS - attempt);
    }
    puts("Da het 5 lan thu. Chuong trinh ket thuc.");
    return false;
}
