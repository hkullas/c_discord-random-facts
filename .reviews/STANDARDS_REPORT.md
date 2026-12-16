# Standards Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-16 15:08:01 +02:00  
**Reviewed files**: src/main.c, src/file_handler.c, src/http_client.c, src/json_handler.c, src/tcp_client.c, src/websocket_client.c, inc/error_codes.h, inc/file_handler.h, inc/http_client.h, inc/json_handler.h, inc/tcp_client.h, inc/websocket_client.h

**Entry**: 1  
**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/main.c, function cleanup (strcmp checks)  
**Issue**: strcmp returns 0 on a match, but the condition treats a non-zero result as a match, so gemini_connected and discord_connected are updated for the wrong client.  
**Improvements**: Compare the result with 0 explicitly, and check each client ID with the correct equality test.

**Entry**: 2  
**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/main.c, function run (parse_payload failure branch)  
**Issue**: On parse failure the function returns -1 without cleaning up the API keys or TCP connections, and it does not return the ERR_UNKNOWN code used everywhere else.  
**Improvements**: Call the same cleanup sequence used by the other error branches and return ERR_UNKNOWN.

**Entry**: 3  
**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/main.c, function run (all error branches)  
**Issue**: The return values of cleanup() are discarded with (void) on every error path, so cleanup failures are silently ignored.  
**Improvements**: Check the cleanup result on error paths and report or combine it with the original error.

**Entry**: 4  
**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/tcp_client.c, function create_and_connect_to_socket (connect failure branch)  
**Issue**: The return value of closesocket() is discarded with (void) and never checked.  
**Improvements**: Check the closesocket() result and handle a failure the same way close_socket() does.

**Entry**: 5  
**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/file_handler.c, function get_fact_identifiers (fopen_s failure check)  
**Issue**: The code checks the global errno instead of the errno_t value returned by fopen_s, so the ENOENT check relies on errno state that fopen_s does not guarantee.  
**Improvements**: Store the return value of fopen_s and compare that value with ENOENT.

**Entry**: 6  
**Coding standard**: 6. Assertions are used to validate assumptions in private functions  
**Location**: src/main.c, function cleanup  
**Issue**: The private function has no assertions, and its comment explicitly skips parameter assertions.  
**Improvements**: Add assertions for the assumptions it relies on, such as the expected client ID values, or document why they are not needed.

**Entry**: 7  
**Coding standard**: 6. Assertions are used to validate assumptions in private functions  
**Location**: src/tcp_client.c, functions tls_read and tls_write  
**Issue**: The private BearSSL callbacks validate their inputs with runtime checks and messages but do not use assertions, unlike the other private functions in the same file.  
**Improvements**: Use assertions for the internal invariants, consistent with the rest of the module.

**Entry**: 8  
**Coding standard**: 6. Assertions are used to validate assumptions in private functions  
**Location**: src/json_handler.c, function jsoneq  
**Issue**: The private helper validates its pointers with runtime checks and prints errors instead of using assertions.  
**Improvements**: Replace the internal pointer checks with assertions, keeping public validation in parse_payload.
