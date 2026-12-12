# Standards Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-12 14:12:41 +02:00  
**Reviewed files**: inc/file_handler.h, inc/http_client.h, inc/tcp_client.h, src/file_handler.c, src/http_client.c, src/tcp_client.c  

**Coding standard**: All loops must have a fixed upper-bound  
**Location**: src/http_client.c:123, src/http_client.c:151  
**Issue**: The loops in parse_headers and parse_chunks stop only when they find a delimiter. Neither loop enforces a fixed maximum number of iterations, so their bounds depend on input data.  
**Improvements**: Track an explicit input length or remaining-byte count and stop at a fixed limit derived from the receive-buffer capacity.
