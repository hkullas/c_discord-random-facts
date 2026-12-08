# Discord Bot for Random Facts

A simple Discord bot written in C that fetches random facts from the Gemini API, based on the user input, and sends them back to the Discord channel.

## Purpose

The main purpose of this project is to learn more about TCP and HTTP client implementations in C.

## Standards

Slightly altered version of [P10](https://spinroot.com/gerard/pdf/P10.pdf) is used as a coding guideline:

1. Simple control flow
2. All loops must have a fixed upper-bound
3. No dynamic memory allocation after initialization
4. Avoid excessive nesting
5. Assertions are used to validate assumptions in private functions
6. Data objects must be declared in the smallest possible scope
7. Return values must be checked and handled appropriately
8. Parameters must be validated in public functions
9. No recursive functions

## Documentation

- [TCP client](https://learn.microsoft.com/en-us/windows/win32/api/_winsock/) _(Custom implementation)_
- [HTTP client](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers) _(Custom implementation)_
- [C17](https://devdocs.io/c/)
- [BearSSL](https://www.bearssl.org/)
- [Gemini API](https://aistudio.google.com/docs?codelanguage=rest)
- [jsmn](https://github.com/zserge/jsmn)
- [Discord API](https://docs.discord.com/developers/reference)
- [SQLite](https://www.sqlite.org/docs.html)
- [CMake](https://cmake.org/documentation/)
- [Git](https://git-scm.com/doc)
- [Doxygen](https://www.doxygen.nl/manual/docblocks.html)

## Use of AI

AI (GitHub Copilot) is mainly used for research, documentation and code reviews.
