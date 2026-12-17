# Campaign Data Import Validator

A C++17 command-line practice project that checks a campaign lead CSV before a hypothetical import. Accepted rows are written separately from rejected rows, and each rejected row includes its source row number and validation reasons.

> **Data notice:** All included records are fictional. This is a local learning prototype, not a CRM/dialer integration. The consent rule is a practice check, not legal advice or a replacement for company compliance review.

## What it checks

- Required columns: `lead_id`, `campaign_id`, `phone`, `language`, `consent`, `priority`
- Required fields are non-empty
- Phone contains exactly 10 digits (specific to this example only)
- Consent is `YES` or `NO`; `NO` is rejected from import
- Priority is an integer from 1 to 5
- Duplicate lead IDs are rejected

The program writes:

- `accepted.csv`: header plus rows passing every check
- `rejected.csv`: source row, original columns and semicolon-separated validation errors

## Requirements

- A C++17 compiler such as GCC / MinGW-w64 g++ or Clang

Check the compiler:

```bash
g++ --version
```

## Compile on Windows PowerShell (MinGW g++)

```powershell
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o campaign_validator.exe
```

## Run on Windows PowerShell

```powershell
.\campaign_validator.exe data\sample_leads.csv accepted.csv rejected.csv
```

## Compile and run on macOS / Linux

```bash
g++ -std=c++17 -Wall -Wextra -O2 main.cpp -o campaign_validator
./campaign_validator data/sample_leads.csv accepted.csv rejected.csv
```

The program expects exactly three command-line arguments after the executable: input CSV, accepted output path and rejected output path.

## Example result from included synthetic data

- 3 accepted rows: `L001`, `L002`, `L007`
- 5 rejected rows: short phone number, consent set to NO, duplicate lead ID, priority outside 1–5, and missing phone

## Concepts demonstrated

C++ functions, vectors, strings, maps, unordered sets, file streams, command-line arguments, CSV parsing/writing, lambdas, input validation, exception handling and row-level error reporting.

## Automated build check

GitHub Actions compiles this program with C++17, runs it against the synthetic CSV and stores the output CSV files as a workflow artifact.

## Important limitations

- The CSV parser supports quoted fields and doubled quotes on one physical line, but not multiline quoted fields.
- The sample phone-number rule is exactly 10 digits; real requirements must come from the business and may be country-specific.
- The program does not validate whether a campaign ID or language exists in an external master table.
- It does not upload anything to a CRM or calling platform.
- It has no database, authentication, access control or audit log.
- The first occurrence of a non-empty lead ID is recorded for duplicate checking, even if that row is rejected for another reason.
