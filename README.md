# Discord Bot for Random Facts

> This is not meant to be a production-ready product, but rather a learning project out of curiosity and experimentation.

A simple Discord bot written in C that asks, based on the user input, random facts from the Gemini API and sends them back to the Discord channel.

##### TODO

__WebSocket connection and for the bot to listen for commands in the Discord channel.__

## Purpose

The three main purposes of this project are:

1. to learn more about `TCP (Winsock)`, `HTTP/1.1` and `WebSocket` client implementations in C
2. to compare different review processes; periodic [repository reviews](.reviews/STANDARDS_REVIEW.md) and stricter [pre-commit reviews](.reviews/COMMIT_REVIEW.md)
3. to learn about `TLS` on the client side

## Standards

> Only repository-maintained source codes are reviewed per these standards.

Slightly altered version of [P10](https://spinroot.com/gerard/pdf/P10.pdf) is used as a coding guideline:

1. **Return values** must be **checked and handled** appropriately
2. **Parameters** must be **validated** in public functions
3. **All loops** must have a **fixed upper-bound**
4. **No dynamic memory allocation** after initialization
5. **No recursive functions**
6. **Assertions** are used to **validate assumptions** in private functions
7. **Simple control flow**
8. **Avoid excessive nesting**
9. **Data objects** must be **declared** in the **smallest possible scope**

## Research

#### Focus

- [TCP client (Winsock)](https://learn.microsoft.com/en-us/windows/win32/api/_winsock/)
  - [RFC 9293](https://www.rfc-editor.org/info/rfc9293/)
- [HTTP client](https://developer.mozilla.org/en-US/docs/Web/HTTP/Reference/Headers)
  - [RFC 9110](https://www.rfc-editor.org/info/rfc9110/)
  - [RFC 9112](https://www.rfc-editor.org/info/rfc9112/)
- [WebSocket client](https://developer.mozilla.org/en-US/docs/Web/API/WebSockets_API)
  - [RFC 6455](https://www.rfc-editor.org/info/rfc6455/)
  - [Protocol Upgrade](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Protocol_upgrade_mechanism)

#### Additional

- [TLS (BearSSL)](https://www.bearssl.org/)
- [JSON parser (zserge/jsmn)](https://github.com/zserge/jsmn)
- [Gemini API](https://aistudio.google.com/docs?codelanguage=rest)
- [Discord API](https://docs.discord.com/developers/reference)

#### General

- [C17](https://devdocs.io/c/)
  - [Microsoft CRT](https://learn.microsoft.com/en-us/cpp/c-runtime-library/c-run-time-library-reference?view=msvc-180)
- [CMake](https://cmake.org/documentation/)
- [GCC](https://gcc.gnu.org/onlinedocs/gcc/Invoking-GCC.html)
- [clangd](https://clangd.llvm.org/config.html#diagnostics)
- [Git](https://git-scm.com/doc)
- [Doxygen](https://www.doxygen.nl/manual/docblocks.html)

## Use of AI

GitHub Copilot is mainly used for research, documentation and other similar editorial tasks, as well as to perform code reviews.
