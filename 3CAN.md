# 3CAN Coding Standards
A slightly modified version of a `Power of 10` coding standard. The original can be found at: [P10.pdf](https://spinroot.com/gerard/pdf/P10.pdf)

## :one: Correctness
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

## :two: Avoidability
> _Avoid these practices when a simpler approach works. Make exceptions when they serve a clear purpose._

### 2.1. Avoid unnecessary runtime allocation
Reuse storage or allocate up front where practical. Keep avoidable allocations out of loops and performance-critical paths.

### 2.2. Avoid unnecessary recursion
Prefer iteration when it is equally clear. Bound the depth when using recursion.

### 2.3. Avoid hidden side effects
Keep side effects aligned with the function’s purpose. Use the function’s name or documentation to indicate when it modifies shared or external state.

## :three: Normality
> _These rules keep code easy to read and maintain. Use them to make each statement and execution path easy to follow._

### 3.1. No hidden control flow
Make exits, jumps, and error paths easy to see. Avoid constructs that transfer control in ways the reader cannot infer at the point of use.

### 3.2. No excessive nesting
Aim for at most three levels of nesting. Use early exits or extract focused helpers when they improve clarity.

### 3.3. No multiple statements per line
Write one statement or declaration per line. Move assignments and other state changes out of conditions.

---

#### :ok: Good practices
Build with a strict practical compiler, linker, and analysis options. Treat errors, warnings, and anomalies as issues to resolve, not as acceptable build output.

Write unit tests for all code. Use a test framework that supports automated testing and continuous integration.

Document code with comments that explain _why_ it exists, not _what_ it does. Use a consistent style for formatting and naming.

#### :information_source: Exceptions to Sections 2 and 3
If code requires an exception to any guideline in Section 2 (Avoidance) or Section 3 (Normality), clearly state the exception in a comment that explicitly references the relevant guideline. Include a brief explanation of why the exception is necessary and how it maintains overall code quality.

---

## :repeat: Review process
> _Be **strict**; "Better safe than sorry" is important part of this process._

Review the repository-maintained source files against the guidelines (Sections 1, 2 and 3). AI may identify issues but must not correct or modify the code; all findings must be reviewed manually by a human.

Provide the report as a table inside a codeblock which can be copied into a markdown file.

Use these statuses:

| **Status** | **Description** |
| :--- | :--- |
| `Violation` | A clear violation was found |
| `Finding` | A potential issue was found that should be reviewed |
| `Unclear` | Conditional or unclear case that requires further investigation |

Add separate rows for multiple issues of a single type: `3.1a`, `3.1b`, and so on.

For violations, provide a clear explanation of the issue and a possible solution. For findings, provide a clear explanation of the potential issue and a recommendation for further review. For unclear cases, provide a clear explanation of the ambiguity and a recommendation for further investigation.

Also include filename, and either (preferably) a line number or (if multi-part) a function name for each issue.

---

## :signal_strength: Report

| ID | Status | File and location | Explanation and recommendation |
| :--- | :--- | :--- | :--- |
| 1.1a | Violation | `src/file_handler.c:26`, `read_api_key` | `fgets` accepts truncated input when the API-key line exceeds the buffer. Detect missing newline or otherwise reject oversized input instead of treating partial data as a valid key. |
| 1.1b | Finding | `src/file_handler.c:34-36`, `read_api_key` | A line containing only a newline is accepted as a successful empty API key. Confirm whether empty credentials are valid; otherwise reject them at the file-input boundary. |
| 1.1c | Finding | `src/main.c:12`, `main` | The API key is printed to standard output. Review whether exposing this credential is necessary and avoid printing it if it is not. |
| 1.2a | Finding | `src/file_handler.c:15`, `src/file_handler.c:22`, `src/file_handler.c:27`, `src/file_handler.c:39`, `read_api_key` | `errno` is reported for invalid arguments and `fgets` failure even when it may be stale or unrelated to the actual failure. Report errors based on the operation’s documented result, and use `errno` only where it is meaningful. |
| 1.2b | Violation | `src/main.c:8`, `main` | The return value of `fprintf` is ignored. Handle or explicitly justify output failures so diagnostics are not silently lost. |
| 1.2c | Violation | `src/main.c:12`, `main` | The return value of `printf` is ignored. Handle output errors or explicitly discard the result only when failure cannot affect program correctness. |
