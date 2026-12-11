# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-11 18:09:35 +02:00  
**Reviewed files**: inc/file_handler.h, inc/http_client.h, inc/tcp_client.h, src/file_handler.c, src/http_client.c, src/main.c, src/tcp_client.c  

**Classification**: VIOLATION  
**Location**: src/tcp_client.c:204  
**Description**: The return value from `parse_payload` is discarded, and `receive_data` returns success regardless of whether JSON parsing failed.  
**Impact**: The caller can treat an invalid or incomplete response as successful and print output buffers that were not populated.  
**Recommendation**: Propagate the `parse_payload` failure from `receive_data` instead of discarding it.  

**Classification**: VIOLATION  
**Location**: src/http_client.c:252  
**Description**: The loop applies `jsoneq` to every token, including string values, and assumes the following token is the matching field’s value. A value equal to `fact`, `identifier`, or `source` can be misread as a key and cause access beyond the parsed token list.  
**Impact**: Valid JSON can produce incorrect field values or an out-of-bounds token read.  
**Recommendation**: Traverse object key/value pairs and their token structure explicitly, and validate each matched value’s type.  

**Classification**: VIOLATION  
**Location**: src/http_client.c:279  
**Description**: Required-field presence is checked by reading the first byte of each output buffer, but the buffers supplied by `main` are uninitialized and remain so when a field is missing.  
**Impact**: Parsing a valid object missing a required field reads indeterminate data and may incorrectly report success or failure.  
**Recommendation**: Track field presence with initialized flags and initialize output buffers before using them.  

**Classification**: FINDING  
**Location**: src/http_client.c:222  
**Description**: `parse_payload` checks `payload` but does not validate the output-buffer pointers or their sizes before passing them to `snprintf`.  
**Impact**: A null output pointer can cause an invalid write, and a negative size converted to `size_t` can permit an out-of-bounds write.  
**Recommendation**: Validate all output pointers and require positive buffer sizes before parsing or formatting.
