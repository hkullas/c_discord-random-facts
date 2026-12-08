# Standards Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-08 23:39:10 +02:00  
**Reviewed files**: src/file_handler.c, src/main.c, src/tcp_client.c, inc/file_handler.h, inc/tcp_client.h  

**Coding standard**: Return values must be checked and handled appropriately  
**Location**: src/main.c:27, src/main.c:35; src/file_handler.c:51-52, src/file_handler.c:75-82  
**Issue**: Cleanup and file-close return values are discarded on error paths, so failures in wiping the API key or closing the file are not reported or propagated.  
**Improvements**: Check these return values and report or propagate cleanup failures while preserving the original operation error.
