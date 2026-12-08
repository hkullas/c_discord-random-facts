# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-08 23:38:03 +02:00  
**Reviewed files**: src/main.c, src/tcp_client.c  

**Classification**: FINDING  
**Location**: src/tcp_client.c:133  
**Description**: The getaddrinfo failure path no longer calls WSACleanup, unlike the previous implementation.  
**Impact**: Winsock remains initialized when hostname resolution fails, leaking the initialized Winsock resource.  
**Recommendation**: Call WSACleanup before returning from this failure path.
