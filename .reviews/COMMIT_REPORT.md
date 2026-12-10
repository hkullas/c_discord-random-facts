# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-10 14:55:11 +02:00  
**Reviewed files**: .tools/tcp_echo_server.py, inc/http_client.h, inc/tcp_client.h, src/file_handler.c, src/http_client.c, src/main.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/http_client.c:136, src/http_client.c:165, src/http_client.c:194  
**Description**: The hostname, user-prompt, and payload size checks allow values exactly equal to their buffer capacities, then call snprintf with size + 1. At those boundaries, each call can write one byte past its corresponding stack buffer.  
**Impact**: A sufficiently long address/port, subject, or formatted payload can cause stack memory corruption.  
**Recommendation**: Reject sizes that leave no room for the terminator, or size each buffer to include that terminator.  

**Classification**: VIOLATION  
**Location**: src/http_client.c:108  
**Description**: The request length is calculated as the number of characters, but the same value is passed as snprintf's destination capacity. This truncates the final request character and writes a terminator in its place. The capacity also is not checked against the caller's fixed 2048-byte request buffer, so a sufficiently long API key can make snprintf write beyond that buffer.  
**Impact**: Requests can be malformed, and long API keys can cause a stack buffer overflow.  
**Recommendation**: Pass and validate the actual destination capacity, ensure the full request plus terminator fits, and send only the formatted character count.  

**Classification**: FINDING  
**Location**: .tools/tcp_echo_server.py:46  
**Description**: Replacing Latin-1 decoding with the default UTF-8 decoder causes decoding to raise an exception when received bytes are not valid UTF-8.  
**Impact**: A non-UTF-8 message can stop the echo handler instead of being echoed.  
**Recommendation**: Preserve arbitrary bytes when echoing, or explicitly handle invalid UTF-8 input.  
