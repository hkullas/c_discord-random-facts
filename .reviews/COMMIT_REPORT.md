# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-11 14:28:10 +02:00  
**Reviewed files**: inc/http_client.h, src/http_client.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/http_client.c:194  
**Description**: `snprintf` uses `payload` as both its destination and a `%s` source. Overlapping source and destination makes the operation undefined in C.  
**Impact**: Chunk aggregation may corrupt or lose response data unpredictably.  
**Recommendation**: Append chunk data using a non-overlapping source and destination, tracking the current payload length.  

**Classification**: FINDING  
**Location**: src/http_client.c:194  
**Description**: The fixed `MAX_PAYLOAD_SIZE` output can truncate a larger body, and the `snprintf` return value is ignored.  
**Impact**: A response exceeding the buffer capacity is silently truncated, so the resulting JSON cannot be parsed correctly.  
**Recommendation**: Check the formatted length against remaining capacity and report an explicit error or provide sufficient storage.  

**Classification**: FINDING  
**Location**: src/http_client.c:401, 413  
**Description**: Recognized header names and values are matched case-sensitively, and the name comparisons require exactly `": "`; valid HTTP casing and optional whitespace variants are not recognized.  
**Impact**: A valid response using lowercase/mixed-case field names or different optional whitespace can be rejected as non-JSON or unsupported transfer encoding.  
**Recommendation**: Parse the field name up to the colon with ASCII case-insensitive comparison, then handle optional whitespace before validating the value.  

**Classification**: FINDING  
**Location**: src/http_client.c:157  
**Description**: `parse_chunks` validates its other pointer parameters but does not check `payload` for `NULL` before passing it to `snprintf`.  
**Impact**: A caller passing a null payload pointer can cause an invalid memory write.  
**Recommendation**: Reject a null `payload` pointer in the parameter validation.
