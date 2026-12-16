# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-16 15:31:16 +02:00  
**Reviewed files**: src/tcp_client.c  

**Entry**: 1  
**Classification**: FINDING  
**Location**: src/http_client.c:242 (compose_discord_request)  
**Description**: The `fact` and `source` values from Gemini are inserted into the Discord JSON template without escaping quotes, backslashes, or control characters. The TODO in `main.c` already notes the need for validation.  
**Impact**: Model output containing `"` or `\` produces invalid JSON or changes the message content sent to Discord.  
**Recommendation**: Escape JSON special characters before composing the payload, or validate the fields as the TODO suggests.
