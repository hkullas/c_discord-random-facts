# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-14 22:29 +02:00  
**Reviewed files**: inc/http_client.h, inc/json_handler.h, src/file_handler.c, src/http_client.c, src/json_handler.c, src/main.c, src/tcp_client.c

**Entry**: 1  
**Classification**: FINDING  
**Location**: src/json_handler.c:112-118  
**Description**: The escaped newline (\n) decoding step in parse_payload is commented out, so escape sequences in the fact text are no longer decoded.  
**Impact**: Facts may contain literal backslash-n sequences instead of line breaks.  
**Recommendation**: Restore the decoding step, or remove the commented-out code and document that escape sequences are intentionally kept.

**Entry**: 2  
**Classification**: FINDING  
**Location**: src/json_handler.c:62  
**Description**: On the second parsing pass, json points to the text buffer. If the inner JSON contains a "text" key, snprintf writes into text while token_str reads from the same memory, which is an overlapping access.  
**Impact**: Undefined behavior and a possibly corrupted fact.  
**Recommendation**: Skip the "text" key during the second pass (for example, check fact_found) or copy the source to a separate buffer before writing.

**Entry**: 3  
**Classification**: FINDING  
**Location**: src/http_client.c:131  
**Description**: previous_identifiers is hardcoded to an empty string and the READ step exists only as a TODO comment, so the system prompt always receives an empty identifier list.  
**Impact**: The rule to avoid repeating previous identifiers is never applied.  
**Recommendation**: Implement reading the identifier file before composing the system prompt, or document the feature as incomplete.
