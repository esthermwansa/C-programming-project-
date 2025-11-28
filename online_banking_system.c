/*
  online_banking_student.c
  Rockview University - Final Promotion Individual Project (C Programming)

  Features:
  - User Registration (enter account number, name, password, initial deposit)
  - Login (account number + password)
  - Deposit
  - Withdrawal (with sufficient funds check)
  - Transfer (between two existing accounts)
  - Change password
  - Display account details (password never displayed)
  - File handling: accounts stored persistently in "accounts.dat"
  - Input validation and error handling
  - Menu system built with switch-case
  - Well-commented and readable code

  To compile:
    gcc -o online_banking online_banking_student.c

  To run:
    ./online_banking
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DATAFILE "accounts.dat"
#define NAME_LEN 100
#define ACC_NUM_LEN 20
#define PASS_LEN 50

typedef struct {
    char name[NAME_LEN];
    char acc_number[ACC_NUM_LEN];
    char password[PASS_LEN];
    double balance;
} Account;

/* Dynamic array of accounts in memory */
Account *accounts = NULL;
size_t account_count = 0;

/* --- Utility / File I/O --- */

/* Load accounts from DATAFILE into memory */
void load_accounts() {
    FILE *fp = fopen(DATAFILE, "rb");
    if (!fp) {
        /* No file yet - start with empty list */
        account_count = 0;
        accounts = NULL;
        return;
    }
    /* Determine file size and count */
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    rewind(fp);
    if (sz <= 0) {
        fclose(fp);
        return;
    }
    account_count = (size_t)(sz / sizeof(Account));
    accounts = malloc(account_count * sizeof(Account));
    if (!accounts) {
        fprintf(stderr, "Memory allocation failed while loading accounts.\n");
        fclose(fp);
        exit(EXIT_FAILURE);
    }
    size_t read = fread(accounts, sizeof(Account), account_count, fp);
    if (read != account_count) {
        fprintf(stderr, "Warning: could not read all accounts from file.\n");
    }
    fclose(fp);
}

/* Save all accounts from memory to DATAFILE */
void save_accounts() {
    FILE *fp = fopen(DATAFILE, "wb");
    if (!fp) {
        fprintf(stderr, "Error: could not open data file for writing.\n");
        return;
    }
    if (account_count > 0 && accounts != NULL) {
        fwrite(accounts, sizeof(Account), account_count, fp);
    }
    fclose(fp);
}

/* Write new accounts array sized new_count (helper) */
void replace_accounts_array(Account *new_array, size_t new_count) {
    if (accounts) free(accounts);
    accounts = new_array;
    account_count = new_count;
    save_accounts();
}

/* --- Helpers --- */

/* Trim newline and extra spaces */
void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n == 0) return;
    if (s[n-1] == '\n') s[n-1] = '\0';
}

/* Read a line from stdin safely */
void read_line(const char *prompt, char *buffer, size_t size) {
    if (prompt) printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        /* EOF or error */
        buffer[0] = '\0';
        return;
    }
    trim_newline(buffer);
}

/* Check if account number is unique; return 1 if unique, 0 otherwise */
int is_acc_number_unique(const char *acc_number) {
    for (size_t i = 0; i < account_count; ++i) {
        if (strcmp(accounts[i].acc_number, acc_number) == 0) return 0;
    }
    return 1;
}

/* Find account index by account number, or -1 if not found */
ssize_t find_account_index(const char *acc_number) {
    for (size_t i = 0; i < account_count; ++i) {
        if (strcmp(accounts[i].acc_number, acc_number) == 0) return (ssize_t)i;
    }
    return -1;
}

/* Add a new account to in-memory list and persist */
void add_account(const Account *acc) {
    Account *new_array = realloc(accounts, (account_count + 1) * sizeof(Account));
    if (!new_array) {
        fprintf(stderr, "Memory allocation failed while adding account.\n");
        return;
    }
    accounts = new_array;
    accounts[account_count] = *acc;
    account_count++;
    save_accounts();
}

/* Update existing account at index and persist */
void update_account_at_index(size_t idx, const Account *acc) {
    if (idx >= account_count) return;
    accounts[idx] = *acc;
    save_accounts();
}

/* --- Validation functions --- */

/* Validate account number format: non-empty, digits only, length limit */
int validate_account_number(const char *s) {
    if (!s || s[0] == '\0') return 0;
    size_t len = strlen(s);
    if (len >= ACC_NUM_LEN) return 0;
    for (size_t i = 0; i < len; ++i) {
        if (!isdigit((unsigned char)s[i])) return 0;
    }
    return 1;
}

/* Validate password (simple): length >= 4 and <= PASS_LEN-1 */
int validate_password(const char *s) {
    if (!s) return 0;
    size_t len = strlen(s);
    if (len < 4 || len >= PASS_LEN) return 0;
    return 1;
}

/* Validate money amount: positive */
int validate_amount(double amount) {
    return amount > 0.0;
}

/* --- Core features --- */

/* Register a new user */
void register_user() {
    Account acc;
    char input[256];

    printf("\n=== Register New Account ===\n");
    /* Name */
    read_line("Full name: ", acc.name, NAME_LEN);
    if (strlen(acc.name) == 0) {
        printf("Name cannot be empty. Registration cancelled.\n");
        return;
    }

    /* Account number */
    while (1) {
        read_line("Choose an account number (digits only): ", input, sizeof(input));
        if (!validate_account_number(input)) {
            printf("Invalid account number format. Use digits only, shorter than %d chars.\n", ACC_NUM_LEN);
            continue;
        }
        if (!is_acc_number_unique(input)) {
            printf("That account number is already taken. Try another.\n");
            continue;
        }
        strcpy(acc.acc_number, input);
        break;
    }

    /* Password */
    while (1) {
        read_line("Create password (min 4 chars): ", input, sizeof(input));
        if (!validate_password(input)) {
            printf("Password too short or invalid. Try again.\n");
            continue;
        }
        /* Confirm */
        char confirm[PASS_LEN];
        read_line("Confirm password: ", confirm, sizeof(confirm));
        if (strcmp(input, confirm) != 0) {
            printf("Passwords do not match. Try again.\n");
            continue;
        }
        strncpy(acc.password, input, PASS_LEN);
        acc.password[PASS_LEN - 1] = '\0';
        break;
    }

    /* Initial deposit */
    while (1) {
        read_line("Initial deposit amount (e.g. 100.50): ", input, sizeof(input));
        double amt = atof(input);
        if (!validate_amount(amt)) {
            printf("Invalid amount. Must be greater than 0.\n");
            continue;
        }
        acc.balance = amt;
        break;
    }

    add_account(&acc);
    printf("Account created successfully! Account number: %s\n", acc.acc_number);
}

/* Login function: returns index of logged-in account or -1 */
ssize_t login() {
    char accnum[ACC_NUM_LEN];
    char pass[PASS_LEN];

    printf("\n=== Login ===\n");
    read_line("Account number: ", accnum, sizeof(accnum));
    if (!validate_account_number(accnum)) {
        printf("Invalid account number format.\n");
        return -1;
    }
    ssize_t idx = find_account_index(accnum);
    if (idx < 0) {
        printf("Account not found.\n");
        return -1;
    }
    read_line("Password: ", pass, sizeof(pass));
    if (strcmp(accounts[idx].password, pass) != 0) {
        printf("Incorrect password.\n");
        return -1;
    }
    printf("Login successful. Welcome, %s!\n", accounts[idx].name);
    return idx;
}

/* Deposit funds */
void deposit_to_account(size_t idx) {
    char input[128];
    printf("\n=== Deposit Money ===\n");
    printf("Current balance: %.2f\n", accounts[idx].balance);
    read_line("Amount to deposit: ", input, sizeof(input));
    double amt = atof(input);
    if (!validate_amount(amt)) {
        printf("Invalid amount. Deposit cancelled.\n");
        return;
    }
    accounts[idx].balance += amt;
    update_account_at_index(idx, &accounts[idx]);
    printf("Deposit successful. New balance: %.2f\n", accounts[idx].balance);
}

/* Withdraw funds */
void withdraw_from_account(size_t idx) {
    char input[128];
    printf("\n=== Withdraw Money ===\n");
    printf("Current balance: %.2f\n", accounts[idx].balance);
    read_line("Amount to withdraw: ", input, sizeof(input));
    double amt = atof(input);
    if (!validate_amount(amt)) {
        printf("Invalid amount. Withdrawal cancelled.\n");
        return;
    }
    if (amt > accounts[idx].balance) {
        printf("Insufficient funds. Withdrawal cancelled.\n");
        return;
    }
    accounts[idx].balance -= amt;
    update_account_at_index(idx, &accounts[idx]);
    printf("Withdrawal successful. New balance: %.2f\n", accounts[idx].balance);
}

/* Transfer funds between accounts */
void transfer_from_account(size_t idx_from) {
    char input[128];
    char target_acc[ACC_NUM_LEN];
    printf("\n=== Transfer Funds ===\n");
    read_line("Target account number: ", target_acc, sizeof(target_acc));
    if (!validate_account_number(target_acc)) {
        printf("Invalid target account number format.\n");
        return;
    }
    ssize_t idx_to = find_account_index(target_acc);
    if (idx_to < 0) {
        printf("Target account not found.\n");
        return;
    }
    if ((size_t)idx_to == idx_from) {
        printf("Cannot transfer to the same account.\n");
        return;
    }
    read_line("Amount to transfer: ", input, sizeof(input));
    double amt = atof(input);
    if (!validate_amount(amt)) {
        printf("Invalid amount. Transfer cancelled.\n");
        return;
    }
    if (amt > accounts[idx_from].balance) {
        printf("Insufficient funds. Transfer cancelled.\n");
        return;
    }
    accounts[idx_from].balance -= amt;
    accounts[idx_to].balance += amt;
    update_account_at_index(idx_from, &accounts[idx_from]);
    update_account_at_index((size_t)idx_to, &accounts[idx_to]);
    printf("Transfer successful. Your new balance: %.2f\n", accounts[idx_from].balance);
}

/* Change password */
void change_password(size_t idx) {
    char old[PASS_LEN], nw[PASS_LEN], confirm[PASS_LEN];
    printf("\n=== Change Password ===\n");
    read_line("Enter current password: ", old, sizeof(old));
    if (strcmp(accounts[idx].password, old) != 0) {
        printf("Incorrect current password. Aborting.\n");
        return;
    }
    while (1) {
        read_line("New password (min 4 chars): ", nw, sizeof(nw));
        if (!validate_password(nw)) {
            printf("Invalid password. Try again.\n");
            continue;
        }
        read_line("Confirm new password: ", confirm, sizeof(confirm));
        if (strcmp(nw, confirm) != 0) {
            printf("Passwords do not match. Try again.\n");
            continue;
        }
        break;
    }
    strncpy(accounts[idx].password, nw, PASS_LEN);
    accounts[idx].password[PASS_LEN - 1] = '\0';
    update_account_at_index(idx, &accounts[idx]);
    printf("Password changed successfully.\n");
}

/* Display account details (without password) */
void display_account_details(size_t idx) {
    printf("\n=== Account Details ===\n");
    printf("Account holder: %s\n", accounts[idx].name);
    printf("Account number: %s\n", accounts[idx].acc_number);
    printf("Current balance: %.2f\n", accounts[idx].balance);
    printf("(Password is hidden and not displayed.)\n");
}

/* Logged-in user menu */
void user_menu(size_t idx) {
    while (1) {
        printf("\n--- User Menu ---\n");
        printf("1. Deposit\n");
        printf("2. Withdraw\n");
        printf("3. Transfer\n");
        printf("4. Change password\n");
        printf("5. Display account details\n");
        printf("6. Logout\n");
        printf("Choose an option: ");
        char optbuf[8];
        if (fgets(optbuf, sizeof(optbuf), stdin) == NULL) {
            printf("Input error. Logging out.\n");
            return;
        }
        int opt = atoi(optbuf);
        switch (opt) {
            case 1: deposit_to_account(idx); break;
            case 2: withdraw_from_account(idx); break;
            case 3: transfer_from_account(idx); break;
            case 4: change_password(idx); break;
            case 5: display_account_details(idx); break;
            case 6: printf("Logged out.\n"); return;
            default: printf("Invalid option. Try again.\n");
        }
    }
}

/* Admin / debug function: display all accounts (for instructor/testing) */
/* Note: In production this would be protected. For grading/testing purposes only. */
void debug_list_all_accounts() {
    printf("\n--- All Accounts (debug) ---\n");
    if (account_count == 0) {
        printf("No accounts available.\n");
        return;
    }
    for (size_t i = 0; i < account_count; ++i) {
        printf("Name: %s | Acc#: %s | Balance: %.2f\n",
               accounts[i].name, accounts[i].acc_number, accounts[i].balance);
    }
}

/* --- Main application loop --- */
int main() {
    load_accounts();
    printf("Welcome to Rockview University Online Banking System\n");

    while (1) {
        printf("\n=== Main Menu ===\n");
        printf("1. Register new account\n");
        printf("2. Login\n");
        printf("3. List all accounts (debug) \n");
        printf("4. Exit\n");
        printf("Choose an option: ");
        char choicebuf[8];
        if (fgets(choicebuf, sizeof(choicebuf), stdin) == NULL) {
            printf("\nInput error. Exiting.\n");
            break;
        }
        int choice = atoi(choicebuf);
        switch (choice) {
            case 1:
                register_user();
                break;
            case 2: {
                ssize_t idx = login();
                if (idx >= 0) user_menu((size_t)idx);
                break;
            }
            case 3:
                /* debug listing */
                debug_list_all_accounts();
                break;
            case 4:
                printf("Thank you for using the system. Exiting...\n");
                /* Clean up */
                if (accounts) free(accounts);
                return 0;
            default:
                printf("Invalid option. Try again.\n");
        }
    }

    if (accounts) free(accounts);
    return 0;
}
