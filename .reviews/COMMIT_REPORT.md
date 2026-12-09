# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-09 12:10:42 +02:00  
**Reviewed files**: inc/tcp_client.h, src/main.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:60  
**Description**: send_message ignores its message_length parameter and instead calculates the size with strlen(message).  
**Impact**: Messages may be truncated when the provided length is shorter than the string, or strlen may read beyond the supplied buffer when it is not NUL-terminated.  
**Recommendation**: Pass message_length to send and reject invalid lengths before sending.
