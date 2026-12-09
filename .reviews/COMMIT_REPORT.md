# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-09 19:56:36 +02:00  
**Reviewed files**: src/tcp_client.c  

~~**Classification**: VIOLATION~~  
~~**Location**: src/tcp_client.c:126~~  
~~**Description**: The receive loop's condition continues only when expected_size is less than received_bytes. Once the length prefix is parsed, a fragmented response with bytes still outstanding exits the loop early.~~  
~~**Impact**: Valid responses split across TCP reads are rejected as incomplete.~~  
~~**Recommendation**: Continue receiving while received_bytes is less than expected_size, subject to the buffer capacity.~~
