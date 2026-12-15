# Code Review Instructions: Commit Review

## Scope

- Review only repository-maintained code changes presented by git diff (excluding, for example, `*.md` files).
- If the user explicitly specifies a repository, one or more files, a commit ID, or a commit range, restrict the review to the specified scope.
- If multiple scope restrictions are provided, apply all of them.
- Exclude third-party, vendored, and automatically generated code.
- Use the git diff as the sole source of code for the review.
- Review only the changes and context lines included in the git diff.
- Design and style choices, such as the order of operations or naming, are not issues unless they cause a defect from the criteria list.
- If the scope is ambiguous, ask for clarification before proceeding.

> Do **not** open, read, search, or inspect any other files, including files referenced by the git diff.

> Do **not** follow function calls, imports, includes, declarations, definitions, or dependencies beyond the git diff.

> Do **not** expand the review scope under any circumstances.

> Do **not** create or modify any files except the designated report file.

## Criteria

Check the changes for:

### Security

1. Security vulnerabilities
2. Sensitive data exposure
3. Injection vulnerabilities

### Validation and Error Handling

4. Input and parameter validation
5. Return value validation
6. Error handling and propagation
7. Exception handling
8. API contract violations

### Memory and Resource Safety

9. Memory and resource management
10. Buffer overflows and out-of-bounds access
11. Null pointer dereferencing
12. Object lifetime and ownership
13. Resource exhaustion and unbounded operations

### Correctness and Reliability

14. Integer overflows and underflows
15. Undefined behavior
16. Logical errors
17. Unhandled edge cases
18. Type safety and implicit type conversions
19. Initialization and state management

### Concurrency and Asynchronous Behavior

20. Concurrency, race conditions and deadlocks
21. Incorrect asynchronous behavior

### Performance and Efficiency

22. Performance bottlenecks
23. Unnecessary computations and repeated operations
24. Inefficient algorithms and data structures
25. Unnecessary memory allocations and copying
26. Excessive or redundant I/O operations
27. Unnecessary blocking operations
28. Inefficient resource utilization

Apply the review criteria according to the programming language, runtime, and framework used. Skip non-applicable criteria.

The listed criteria are not exhaustive. Report any other objectively identifiable defects affecting security, correctness, reliability, or stability within the defined review scope.

Report only clearly identifiable performance issues and optimization opportunities that can be justified directly from the git diff.

Ignore speculative performance concerns, micro-optimizations, and cases requiring profiling, benchmarking, or information outside the git diff.

> Do **not** classify such performance-related cases as INCONCLUSIVE.

> Do **not** report stylistic preferences, subjective improvements, or unrelated refactoring opportunities.

> Do **not** generate issues merely to populate the report.

## Classification

Classify each identified issue as one of the following:

- **VIOLATION**: A confirmed defect that must be fixed.
- **FINDING**: A confirmed issue that should be addressed but is not critical.
- **INCONCLUSIVE**: A potential issue that cannot be confirmed within the review scope or depends on external conditions.

If an identified issue cannot be verified from the git diff alone, classify it as **INCONCLUSIVE**, except for performance-related cases as specified in the Review Criteria.

> Do **not** make assumptions.

## Report

Write the review results to [COMMIT_REPORT](.reviews/COMMIT_REPORT.md).

If the report file already exists, overwrite its entire contents.

Use exactly the following template:

```text
# Commit Report

**Repository**:
**Date and time**:
**Reviewed files**:

**Entry**:
**Classification**:
**Location**:
**Description**:
**Impact**:
**Recommendation**:
```

Include the **"Commit Report"** heading, and **"Repository"**, **"Date and time"** and **"Reviewed files"** information only once.

Repeat the fields from **"Entry"** to **"Recommendation"** for each identified issue, separated by a single empty line.

Place each field on its own line. End every field line with exactly two trailing spaces to enforce Markdown hard line breaks.

Replace the empty field values with the corresponding review results.

Use the actual file path and line number for Location.

If no issues are identified, retain the **"Commit Report"** heading, and **"Repository"**, **"Date and time"** and **"Reviewed files"** information, omit the issue fields, and write **"No issues found."**

> Do **not** include the enclosing code fences in the report.

> Do **not** add, remove, rename, or reorder fields.

> Do **not** use tables, bullet points, emojis, code blocks, or additional headings.

> Do **not** include introductory text, summaries, or unrelated comments.

> Do **not** append to or preserve previous review results.
