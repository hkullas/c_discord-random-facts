# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-16 14:59 +02:00  
**Reviewed files**: CMakeLists.txt, inc/file_handler.h, inc/http_client.h, inc/json_handler.h, inc/tcp_client.h, inc/websocket_client.h, src/file_handler.c, src/http_client.c, src/json_handler.c, src/main.c, src/tcp_client.c, src/websocket_client.c  

**Entry**: 1  
**Classification**: VIOLATION  
**Location**: src/main.c:296-301 (cleanup)  
**Description**: The `strcmp()` checks are inverted. `strcmp()` returns 0 on a match, so the flags are cleared for the wrong client and the `else if` branch never runs for the matching client.  
**Impact**: `gemini_connected` and `discord_connected` are wrong, so `wsa_cleanup()` can run while a socket is still in use or never run at all.  
**Recommendation**: Compare with `== 0` (or use `!strcmp(...)`) for each client ID, and use separate `if` checks so each flag is updated for its own client.

**Entry**: 2  
**Classification**: VIOLATION  
**Location**: src/tcp_client.c:187 (receive_data)  
**Description**: `current_pos` is now initialized to `payload_buffer`, but received bytes are still written to `recv_buffer`. The header and chunk parsing functions that advance `current_pos` read the empty output buffer instead of the received data.  
**Impact**: Responses are never parsed correctly, so the Gemini and Discord flows fail at runtime.  
**Recommendation**: Keep the parse cursor pointing into `recv_buffer`, and copy only the decoded payload into `payload_buffer`.

**Entry**: 3  
**Classification**: VIOLATION  
**Location**: src/tcp_client.c:163 (receive_data), src/main.c:185 and 237  
**Description**: `receive_data()` no longer receives the destination buffer size, but it writes the payload into `payload_buffer` up to the response length. The caller passes `MAX_RECV_PAYLOAD_SIZE` (2048) for Gemini and `MAX_RECEIVE_SIZE` (4096) for Discord, but the function cannot enforce either limit.  
**Impact**: A response larger than the destination buffer causes an out-of-bounds write.  
**Recommendation**: Pass the destination size into `receive_data()` and bound every write to it.

**Entry**: 4  
**Classification**: FINDING  
**Location**: src/main.c:198-200 (run)  
**Description**: When `parse_payload()` fails, the function returns `-1` without calling `cleanup()`. The API keys are not wiped, the TCP connections are not closed, and Winsock is not cleaned up. It also returns a different error value than the other failure paths, which return `ERR_UNKNOWN`.  
**Impact**: Secrets stay in memory and resources leak on this error path.  
**Recommendation**: Call the same cleanup sequence as the other error paths and return `ERR_UNKNOWN`.

**Entry**: 5  
**Classification**: FINDING  
**Location**: src/http_client.c:104-108 and 242 (compose_discord_request)  
**Description**: The `fact` and `source` values from Gemini are inserted into the Discord JSON without escaping quotes, backslashes, or control characters. The TODO in `main.c` already notes this need for validation.  
**Impact**: Model output containing `"` or `\` produces invalid JSON or changes the message content sent to Discord.  
**Recommendation**: Escape JSON special characters before composing the payload, or validate the fields as the TODO suggests.

**Entry**: 6  
**Classification**: INCONCLUSIVE  
**Location**: src/main.c:14 (include "error_codes.h")  
**Description**: `error_codes.h` is untracked and is not part of the git diff, so `APP_OK` and `ERR_UNKNOWN` cannot be verified from the diff.  
**Impact**: The commit will not build unless `inc/error_codes.h` is added to it.  
**Recommendation**: Confirm that `inc/error_codes.h` is included in the commit.
