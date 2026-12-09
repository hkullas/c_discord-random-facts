# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-09 15:51:59 +02:00  
**Reviewed files**: inc/tcp_client.h, src/main.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:77  
**Description**: send_message treats any non-error send result as complete, without checking whether the returned byte count equals message_size.  
**Impact**: A successful partial send can be reported as success even though part of the message was not transmitted.  
**Recommendation**: Continue sending until all message bytes are sent, or return an error when the full message cannot be transmitted.  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:88-100  
**Description**: receive_data accepts buffer_size == 1, then calls recv with a length of zero and interprets its zero return value as the server closing the connection.  
**Impact**: A valid positive buffer size is misreported as a connection closure, even though no read was attempted.  
**Recommendation**: Reject sizes too small to hold data and a terminator, or handle this size explicitly before calling recv.
