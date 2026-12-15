# Code Review Instructions: Standards Review

## Scope

- Review only repository-maintained code files (e.g. `*.md` files are excluded).
- Exclude third-party, vendored, and automatically generated code.
- Design and style choices, such as the order of operations or naming, are not issues unless they cause a defect from the standards list.

> Do **not** open, read, search, or inspect any other files.

> Do **not** follow function calls, imports, includes, declarations, definitions, or dependencies beyond the repository-maintained code files.

> Do **not** expand the review scope under any circumstances.

> Do **not** create or modify any files except the designated report file.

## Standards

1. Return values must be checked and handled appropriately
2. Parameters must be validated in public functions
3. All loops must have a fixed upper-bound
4. No dynamic memory allocation after initialization
5. No recursive functions
6. Assertions are used to validate assumptions in private functions
7. Simple control flow
8. Avoid excessive nesting
9. Data objects must be declared in the smallest possible scope

## Report

Write the review results to .reviews/STANDARDS_REPORT.md.

If the report file already exists, overwrite its entire contents.

Use exactly the following template:

text
# Standards Report

**Repository**:
**Date and time**:
**Reviewed files**:

**Entry**:
**Coding standard**:
**Location**:
**Issue**:
**Improvements**:


Include the **"Standards Report"** heading, and **"Repository"**, **"Date and time"** and **"Reviewed files"** information only once.

Repeat the fields from **"Entry"** to **"Improvements"** for each identified issue, separated by a single empty line.

Place each field on its own line. End every field line with exactly two trailing spaces to enforce Markdown hard line breaks.

Replace the empty field values with the corresponding review results.

If no issues are identified, retain the **"Standards Report"** heading, and **"Repository"**, **"Date and time"** and **"Reviewed files"** information, omit the issue fields, and write **"No issues found."**

> Do **not** include the enclosing code fences in the report.

> Do **not** add, remove, rename, or reorder fields.

> Do **not** use tables, bullet points, emojis, code blocks, or additional headings.

> Do **not** include introductory text, summaries, or unrelated comments.

> Do **not** append to or preserve previous review results.
