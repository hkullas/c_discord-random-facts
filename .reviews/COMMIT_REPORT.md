# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-09 19:52:07 +02:00  
**Reviewed files**: .tools/tcp_echo_server.py, inc/tcp_client.h, src/main.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:71  
**Description**: send_message treats any successful send call as sending the full message, but TCP send may accept fewer bytes than requested.  
**Impact**: The peer can receive a truncated message while this function reports success.  
**Recommendation**: Continue sending the remaining bytes until the complete message is sent, and handle errors during that loop.  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:99  
**Description**: receive_data returns after one recv call, which can return only the currently available portion of a TCP stream rather than a complete message.  
**Impact**: Callers can treat a partial response as complete, losing the rest of the response or mishandling subsequent data.  
**Recommendation**: Read according to the protocol's framing rules and preserve any bytes belonging to subsequent messages.  

**Classification**: FINDING  
**Location**: src/tcp_client.c:99  
**Description**: A buffer_size of 1 passes validation, then recv is called with a length of zero and its zero result is reported as a closed connection.  
**Impact**: A valid input size is misreported as a remote disconnect.  
**Recommendation**: Reject sizes too small to receive data and terminate it, or handle this case explicitly.
