# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-10 09:12:37 +02:00  
**Reviewed files**: .tools/tcp_echo_server.py, CMakeLists.txt, inc/tcp_client.h, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: .tools/tcp_echo_server.py:49  
**Description**: The received bytes are decoded as Latin-1, then encoded with the default UTF-8 codec. Bytes above 0x7F therefore expand into multiple bytes, while `echo_len` is calculated from the original byte count. The echoed payload can be altered and its declared length no longer matches the transmitted payload.  
**Impact**: Clients relying on the echo protocol receive corrupted data or incorrect framing for non-ASCII bytes.  
**Recommendation**: Preserve the original bytes when building the echo response, or use a reversible single-byte encoding for both decoding and encoding.  
