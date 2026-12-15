# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-15 12:44 +02:00  
**Reviewed files**: inc/file_handler.h, inc/http_client.h, inc/tcp_client.h, src/file_handler.c, src/http_client.c, src/json_handler.c, src/main.c, src/tcp_client.c

**Entry**: 1  
**Classification**: VIOLATION  
**Location**: src/http_client.c:122  
**Description**: compose_http_request treats a failure of get_fact_identifiers as a hard error. get_fact_identifiers fails when the identifiers file does not exist, and write_fact_identifiers only creates that file after a successful run, so the first run always fails before the request is sent.  
**Impact**: The program cannot produce a fact on a fresh setup where the identifiers file is missing.  
**Recommendation**: Treat a missing identifiers file as an empty list, so that the request proceeds with no previous identifiers.

**Entry**: 2  
**Classification**: FINDING  
**Location**: src/http_client.c:127  
**Description**: The loop that builds previous_identifiers is bounded by MAX_IDENTIFIERS and ignores the identifiers_size parameter that the caller supplies.  
**Impact**: If a caller passes an array smaller than MAX_IDENTIFIERS, the loop reads out of bounds.  
**Recommendation**: Bound the loop by identifiers_size as well (use the smaller of the two values).

**Entry**: 3  
**Classification**: FINDING  
**Location**: src/file_handler.c:158  
**Description**: write_fact_identifiers opens the identifiers file in "w" mode, which truncates it, before it validates the identifiers. If validation fails (for example, a double quote is found), the function returns with the file already emptied or partially written.  
**Impact**: Previously stored identifiers are lost when a write fails.  
**Recommendation**: Validate all identifiers before opening the file, or write to a temporary file and rename it on success.

**Entry**: 4  
**Classification**: INCONCLUSIVE  
**Location**: src/file_handler.c:176  
**Description**: write_fact_identifiers rejects any identifier containing a double quote and returns an error, which makes main exit with failure. Whether the API can return such an identifier cannot be confirmed from the diff.  
**Impact**: A valid API response could make the program fail after the fact was already received.  
**Recommendation**: Confirm the identifier format returned by the API, or sanitize or escape the identifier instead of failing.
