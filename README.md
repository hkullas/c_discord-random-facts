# Discord Bot for Random Facts

> _This is not meant to be a production-ready bot, but rather a learning project out of curiosity and experimentation._

A simple `Discord` bot written in `C` that asks random facts from the `Gemini API`, based on the user input, and sends them back to the Discord channel.

Previous facts are stored in a separate `XML` file to prevent Gemini offering the same facts about the same subject again.

## Purpose

The three main purposes of this project are:

1. to learn more about `TCP` (_Winsock_) and `HTTP` client implementations in C
2. to compare different `review processes`; periodic [repository reviews](.reviews/STANDARDS_REVIEW.md) and stricter [pre-commit reviews](.reviews/COMMIT_REVIEW.md)
3. to learn about `TLS` on the client side

## Standards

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

> _Only repository-maintained source codes are reviewed per these standards._

## Research

- [TCP client](https://learn.microsoft.com/en-us/windows/win32/api/_winsock/) _(Custom implementation)_
- [HTTP client](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers) _(Custom implementation)_
- [C17](https://devdocs.io/c/)
- [BearSSL](https://www.bearssl.org/)
- [Gemini API](https://aistudio.google.com/docs?codelanguage=rest)
- [jsmn](https://github.com/zserge/jsmn)
- [Discord API](https://docs.discord.com/developers/reference)
- [CMake](https://cmake.org/documentation/)
- [Cppcheck](https://www.cppcheck.com/manual)
- [Git](https://git-scm.com/doc)
- [Doxygen](https://www.doxygen.nl/manual/docblocks.html)

## Use of AI

`GitHub Copilot` is mainly used for research, documentation and other similar editorial tasks, as well as with code reviews.
