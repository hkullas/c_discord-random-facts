# Code Review Instructions

## Review Scope

- Review only repository-maintained code changes presented by `git diff` (excluding, for example, `*.md` files).
- If the user explicitly specifies a repository, one or more files, a commit ID, or a commit range, restrict the review to the specified scope.
- If multiple scope restrictions are provided, apply all of them.
- Exclude third-party, vendored, and automatically generated code.
- Use the diff as the sole source of code for the review.
- Review only the changes and context lines included in the diff.
- If the scope is ambiguous, ask for clarification before proceeding.

> Do **not** open, read, search, or inspect any other files, including files referenced by the diff.

> Do **not** follow function calls, imports, includes, declarations, definitions, or dependencies beyond the diff.

> Do **not** expand the review scope under any circumstances.

> Do **not** create or modify any files except the designated report file.

## Review Criteria

Check the changes for:

1. Security vulnerabilities
2. Input and parameter validation
3. Return value validation
4. Error handling and propagation
5. Exception handling
6. Memory and resource management
7. Buffer overflows and out-of-bounds access
8. Null pointer dereferencing
9. Integer overflows and underflows
10. Undefined behavior
11. Logical errors
12. Unhandled edge cases
13. Type safety and implicit type conversions
14. Concurrency, race conditions and deadlocks
15. Object lifetime and ownership
16. Initialization and state management
17. API contract violations
18. Incorrect asynchronous behavior
19. Resource exhaustion and unbounded operations
20. Sensitive data exposure
21. Injection vulnerabilities
22. Performance bottlenecks
23. Unnecessary computations and repeated operations
24. Inefficient algorithms and data structures
25. Unnecessary memory allocations and copying
26. Excessive or redundant I/O operations
27. Unnecessary blocking operations
28. Inefficient resource utilization

Apply the review criteria according to the programming language, runtime, and framework used. Skip non-applicable criteria.

The listed criteria are not exhaustive. Report any other objectively identifiable defects affecting security, correctness, reliability, or stability within the defined review scope.

Report only clearly identifiable performance issues and optimization opportunities that can be justified directly from the diff.

Ignore speculative performance concerns, micro-optimizations, and cases requiring profiling, benchmarking, or information outside the diff.

> Do **not** classify such performance-related cases as INCONCLUSIVE.

> Do **not** report stylistic preferences, subjective improvements, or unrelated refactoring opportunities.

> Do **not** generate issues merely to populate the report.

## Classification

Classify each identified issue as one of the following:

- **VIOLATION**: A confirmed defect that must be fixed.
- **FINDING**: A confirmed issue that should be addressed but is not critical.
- **INCONCLUSIVE**: A potential issue that cannot be confirmed within the review scope or depends on external conditions.

If an identified issue cannot be verified from the diff alone, classify it as INCONCLUSIVE, except for performance-related cases as specified in the Review Criteria.

> Do **not** make assumptions.

## Report

Write the review results to `REVIEW_REPORT.md`.

If the report file already exists, overwrite its entire contents.

Use exactly the following template:

```text
# Result

Repository:
Date and time:
Reviewed files:

Classification:
Location:
Description:
Impact:
Recommendation:
```

Include the heading and repository information only once.

Repeat the fields from Classification to Recommendation for each identified issue, separated by a single empty line.

Replace the empty field values with the corresponding review results.

Use the actual file path and line number for Location.

If no issues are identified, retain the heading and repository information, omit the issue fields, and write _"No issues found."_

> Do **not** include the enclosing code fences in the report.

> Do **not** add, remove, rename, or reorder fields.

> Do **not** use tables, bullet points, bold text, emojis, code blocks, or additional headings.

> Do **not** include introductory text, summaries, or unrelated comments.

> Do **not** append to or preserve previous review results.
