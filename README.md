# Discord Bot for Random Facts

> This is not meant to be a production-ready product, but rather a learning project out of curiosity and experimentation.

A simple Discord bot written in C that asks, based on the user input, random facts from the Gemini API and sends them back to the Discord channel.

Previous facts are stored in a separate XML file to prevent Gemini offering the same facts about the same subject again.

### Status

1. Asks for a subject from the user via CLI
2. Composes a HTTP request
3. Sends it to the Gemini API
4. Parses the JSON response to separate the fact, identifier and source
5. And finally outputs those back to the CLI.

### Next

- Saving received identifiers (or facts as a whole?) to an XML file
- Fetching the identifiers from the XML file for every request
- Sending the identifiers to the Gemini API together with the subject

### Open

- What is the format for saving identifiers: XML, SQLite, JSON... ?
- How many facts will be stored?
- Can files be sent to the Gemini API?

## Purpose

The three main purposes of this project are:

1. to learn more about TCP (Winsock) and HTTP client implementations in C
2. to compare different review processes; periodic [repository reviews](.reviews/STANDARDS_REVIEW.md) and stricter [pre-commit reviews](.reviews/COMMIT_REVIEW.md)
3. to learn about TLS on the client side

## Standards

> Only repository-maintained source codes are reviewed per these standards.

Slightly altered version of [P10](https://spinroot.com/gerard/pdf/P10.pdf) is used as a coding guideline:

1. Return values must be checked and handled appropriately
2. Parameters must be validated in public functions
3. All loops must have a fixed upper-bound
4. No dynamic memory allocation after initialization
5. No recursive functions
6. Assertions are used to validate assumptions in private functions
7. Simple control flow
8. Avoid excessive nesting
9. Data objects must be declared in the smallest possible scope

## Research

- [TCP client](https://learn.microsoft.com/en-us/windows/win32/api/_winsock/)
- [HTTP client](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers)
- [C17](https://devdocs.io/c/)
- [CRT](https://learn.microsoft.com/en-us/cpp/c-runtime-library/c-run-time-library-reference?view=msvc-180)
- [BearSSL](https://www.bearssl.org/)
- [Gemini API](https://aistudio.google.com/docs?codelanguage=rest)
- [zserge/jsmn](https://github.com/zserge/jsmn)
- [mrvladus/xml.h](https://github.com/mrvladus/xml.h)
- [XML](https://www.w3schools.com/xml/default.asp)
- [Discord API](https://docs.discord.com/developers/reference)
- [CMake](https://cmake.org/documentation/)
- [Git](https://git-scm.com/doc)
- [Doxygen](https://www.doxygen.nl/manual/docblocks.html)
- [GCC](https://gcc.gnu.org/onlinedocs/gcc/Invoking-GCC.html)
- [clangd](https://clangd.llvm.org/config.html#diagnostics)

## Use of AI

GitHub Copilot is mainly used for research, documentation and other similar editorial tasks, as well as to perform code reviews.
