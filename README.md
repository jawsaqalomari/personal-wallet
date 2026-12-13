# Personal Wallet

A command-line income and expense tracker written in C99. It records each entry by date and category, saves everything to a plain-text file, and reports your totals, balance and spending for any period.

Built as the semester project for **Basics of Programming 1** at the Budapest University of Technology and Economics (BME), Fall 2026.

## Features

- Add income and expense entries with a date, a category and an amount in HUF
- Six built-in categories (Home, Food, Travel, Party, Scholarship, Salary), plus your own
- Summary of total income, total expenses, balance and the most expensive category
- Per-category statistics for any date range
- Saves automatically after every change, and checks every line of the file when loading
- Re-asks on any invalid input: real calendar dates with leap years, amount ranges, category names

## Example

```
=== WALLET ===
1) Add income or expenses
2) Create a category
3) Summary
4) Statistics for a period
5) Exit
Select [1-5]: 3
Total income: 250000 HUF
Total expenses: 18400 HUF
Balance: 231600 HUF
Most expensive category: Food (18400 HUF)

=== WALLET ===
...
Select [1-5]: 4
Start Date (YYYY-MM-DD, press Enter to cancel): 2026-10-01
End Date (YYYY-MM-DD): 2026-10-31
Period: from 2026-10-01 to 2026-10-31 (3 records)
Category                  Income    Expenses
Home                           0           0
Food                           0       18400
Travel                         0           0
Party                          0           0
Scholarship               250000           0
Salary                         0           0
Gym                            0           0
All                       250000       18400
```

## Build and run

You need a C99 compiler such as GCC, Clang or MinGW.

```sh
make
./wallet
```

Without `make`:

```sh
gcc -Wall -Wextra -pedantic -std=c99 src/main.c src/wallet.c -o wallet
```

On Windows, run `wallet.exe`. The code compiles with no warnings under `-Wall -Wextra -pedantic`. To start with sample data, copy `examples/wallet.txt` into the same folder as the program.

## How it works

- **Data model.** One `WalletDB` struct holds a dynamic array of category names (`char **`, each name allocated to its exact length) and a dynamic array of `Entry` structs. There are no global variables.
- **Memory.** Arrays grow with `realloc` through a temporary pointer, so the existing data survives a failed allocation. Every exit path, including error exits, frees all memory.
- **Input.** Lines are read one character at a time and overlong input is discarded. Numbers are parsed digit by digit, so they cannot overflow. The file loader runs every line through the same checks as keyboard input.
- **Totals** are kept in `long long`, so large sums cannot overflow.

## Data file

Data is kept in `wallet.txt` in the same folder as the program: the number of categories, one name per line, the number of entries, then one entry per line (date, type `I` or `E`, amount, category number).

```
6
Home
Food
Travel
Party
Scholarship
Salary
2
2026-10-01 I 250000 5
2026-10-03 E 4500 2
```

## Project structure

```
personal-wallet/
├── src/
│   ├── main.c        menu and the four menu options
│   ├── wallet.c      memory, input checking, loading and saving
│   └── wallet.h      data types, constants and prototypes
├── docs/
│   ├── specification.md
│   ├── user-guide.md
│   └── developer-guide.md
├── examples/
│   └── wallet.txt    sample data file
└── Makefile
```

## Documentation

- [Specification](docs/specification.md): what the program does with every input
- [User guide](docs/user-guide.md): how to use it
- [Developer guide](docs/developer-guide.md): data structures, algorithms and every function

## Author

Jawsaq Alomari, Electrical Engineering student at BME · [LinkedIn](https://www.linkedin.com/in/jawsaq-alomari)
