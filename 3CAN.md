# 3CAN Coding Standards
A slightly modified version of a `Power of 10` coding standard. The original can be found at: [P10.pdf](https://spinroot.com/gerard/pdf/P10.pdf)

## 1. Correctness
> _These rules are mandatory. They keep assumptions explicit and prevent invalid state._

### 1.1. Check inputs
Prefer types that rule out invalid valus. Validate external inputs at boundaries and assert internal preconditions where useful. [^first]
[^first]: External inputs include public API arguments, data read from files, and data received over the network.

### 1.2. Check return values
Handle or propagate errors. Explicitly discard ununsed results only when doing so is safe. [^second]
[^second]: For example, when reporting an existing error, you may discard a cleanup function’s return value if a cleanup failure requires no further action. 

### 1.3. Cap loop iterations
Bound each unit of work with a finite input range, an iteration limit, or a time limit.^[^third]
[^third]: The code must show what guarantees completion within the chosen bound. Blocking operations must respect any applicable time limit. The main application or server loop may run indefinitely. 

## 2. Avoidability
> _Avoid these practices when a simpler approach works. Make exceptions when they serve a clear purpose._

### 2.1. Avoid unnecessary runtime allocation
Reuse storage or allocate up front where practical. Keep avoidable allocations out of loops and performance-critical paths.

### 2.2. Avoid unnecessary recursion
Prefer iteration when it is equally clear. Bound the depth when using recursion.

### 2.3. Avoid hidden side effects
Keep side effects aligned with the function’s purpose. Use the function’s name or documentation to indicate when it modifies shared or external state.

## 3. Normality
> _These rules keep code easy to read and maintain. Use them to make each statement and execution path easy to follow._

### 3.1. No hidden control flow
Make exits, jumps, and error paths easy to see. Avoid constructs that transfer control in ways the reader cannot infer at the point of use.

### 3.2. No excessive nesting
Aim for at most three levels of nesting. Use early exits or extract focused helpers when they improve clarity.

### 3.3. No multiple statements per line
Write one statement or declaration per line. Move assignments and other state changes out of conditions.

---

#### Good practices
Build with a strict practical compiler, linker, and analysis options. Treat errors, warnings, and anomalies as issues to resolve, not as acceptable build output.

Write unit tests for all code. Use a test framework that supports automated testing and continuous integration.

Document code with comments that explain _why_ it exists, not _what_ it does. Use a consistent style for formatting and naming.

#### Exceptions to Sections 2 and 3
If code requires an exception to any guideline in Section 2 (Avoidance) or Section 3 (Normality), clearly state the exception in a comment that explicitly references the relevant guideline. Include a brief explanation of why the exception is necessary and how it maintains overall code quality.

---

## Review process
> _Be **strict**; "Better safe than sorry" is important part of this process._

Review the repository-maintained source files against the guidelines. AI may identify issues but must not correct or modify the code; all findings must be reviewed manually by a human.

Provide the report as a reply that can be copied into a markdown file.

Use these statuses:

| **Status** | **Description** |
| :--- | :--- |
| `Approved` | No violation or finding was found |
| `Violation` | A clear violation was found |
| `Finding` | A potential issue was found that should be reviewed |
| `Unclear` | Conditional or unclear case that requires further investigation |

Add separate rows for multiple issues of a single type: `3.1a`, `3.1b`, and so on.

For violations, provide a clear explanation of the issue and a possible solution. For findings, provide a clear explanation of the potential issue and a recommendation for further review. For unclear cases, provide a clear explanation of the ambiguity and a recommendation for further investigation. Also include filename, and either function name or a line number for each issue.

If a violation needs a longer explanation, mark it clearly in the table and add a detailed note below the Status Table.

Record the review date and include build and test reports when available.

---

## Report

**Review date:** 2026-12-08

**Build report:** Not run; no build command was available in this session.  
**Test report:** Not run; no test target or test files were present in the repository listing.

| ID | Status | File and location | Explanation and recommendation |
| :--- | :--- | :--- | :--- |
| 1.1a | Finding | `src/file_handler.c`, `read_api_key` | `fgets` can fill the buffer without reading the full key, but the function accepts that truncated value as success. Detect whether the input exceeded the buffer and return an error rather than accepting a partial credential. |
| 1.1b | Finding | `src/file_handler.c`, `read_api_key` | An empty key is accepted as success. Confirm whether an empty credential is valid; otherwise reject it at this input boundary. |
| 1.2a | Violation | `src/file_handler.c`, `read_api_key` | When `fgets` fails, the result of `fclose(file)` is discarded. Check and handle the close result, or explicitly document why a close failure is safe to ignore on this error path. |
| 1.2b | Finding | `src/file_handler.c`, `read_api_key` | `perror` is used for argument validation and read failures. For cases where `errno` may not describe the failure, such as end-of-file, the resulting message may be misleading. Consider reporting the failure using an error source that matches the actual condition. |
| 1.2c | Finding | `src/main.c`, `main` | The API key is printed to standard output. Review whether exposing the credential in console output is intended; avoid printing it if it is unnecessary. |

No findings were identified for 1.3, 2.1, 2.2, 2.3, 3.1, 3.2, or 3.3 in the reviewed source.
