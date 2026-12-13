# Standards Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-13 23:58:56 +02:00  
**Reviewed files**: src/tcp_client.c, src/http_client.c, src/api_key_handler.c, inc/tcp_client.h, inc/http_client.h, inc/api_key_handler.h  

**Coding standard**: 3. All loops must have a fixed upper-bound  
**Location**: src/tcp_client.c, tls_read() and tls_write()  
**Issue**: Both functions wrap their logic in an unbounded for (;) loop with no fixed upper bound.  
**Improvements**: Remove the loop and return the recv() or send() result directly, keeping the existing error checks.  

**Coding standard**: 7. Simple control flow  
**Location**: src/tcp_client.c, tls_read() and tls_write()  
**Issue**: The for (;) loop always returns on its first iteration, so it never repeats and only obscures the control flow.  
**Improvements**: Replace the loop with straight-line code that performs the check, the call, and a single return.  

**Coding standard**: 8. Avoid excessive nesting  
**Location**: src/tcp_client.c, receive_data()  
**Issue**: Nesting reaches about six levels (while, if res > 0, if headers_received, if is_chunked, if missing_data, and so on).  
**Improvements**: Extract header handling, chunk parsing, and end-of-data verification into helper functions and use early continue or return statements.  

**Coding standard**: 9. Data objects must be declared in the smallest possible scope  
**Location**: src/tcp_client.c, receive_data()  
**Issue**: The variables separator, line_break, and zero_chunk are declared at the top of the function but are only used inside the read loop.  
**Improvements**: Move these declarations into the loop body or just before their first use.  

**Coding standard**: 1. Return values must be checked and handled appropriately  
**Location**: src/tcp_client.c, initialize_winsock()  
**Issue**: When WSAStartup() succeeds but the version check fails, the function returns -1 without calling WSACleanup(), leaving Winsock initialized.  
**Improvements**: Call WSACleanup() before returning -1 in the version mismatch branch.  

**Coding standard**: 2. Parameters must be validated in public functions  
**Location**: src/tcp_client.c, receive_data()  
**Issue**: Only tcp_client is validated at entry; fact_buffer, identifier_buffer, and source_buffer are not checked until parse_payload() runs after the network read.  
**Improvements**: Validate all pointer parameters at function entry, before any I/O takes place.  
