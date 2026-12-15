# Commit Report

**Repository**: hkullas/c_discord-random-facts  
**Date and time**: 2026-12-15 14:13 +02:00  
**Reviewed files**: inc/file_handler.h, src/file_handler.c, src/http_client.c, src/json_handler.c

**Entry**: 1  
**Classification**: VIOLATION  
**Location**: src/file_handler.c:118-130  
**Description**: When the identifiers file is missing, get_fact_identifiers creates it in "w" mode, writes "\n", and then continues into the read loop using the same write-only stream. Reading from it fails, so the ferror branch returns -1.  
**Impact**: On a fresh setup, get_fact_identifiers fails on the first run, so no fact can be requested.  
**Recommendation**: Close the newly created file and reopen it in "r" mode, or open it in a mode that allows both reading and writing and rewind it before reading.

**Entry**: 2  
**Classification**: VIOLATION  
**Location**: src/file_handler.c:153-154  
**Description**: For a blank line, the new `continue` advances the loop index while identifiers[i] still holds "\n". The "\n" is never cleared or overwritten, and the file created by the new code contains exactly such a line. compose_http_request (src/http_client.c:127) now loops to identifiers_size and only stops on '\0', so "\n" is sent as an identifier.  
**Impact**: A "\n" identifier is included in the API request, and it can also leave gaps in the identifier list.  
**Recommendation**: When a blank line is read, read the next line into the same slot instead of advancing the index, so the slot is not left holding "\n".

**Entry**: 3  
**Classification**: FINDING  
**Location**: src/file_handler.c:218-221  
**Description**: write_fact_identifiers deletes IDENTIFIERS_FILE before renaming TEMP_IDENTIFIERS_FILE over it. The temporary-file approach is meant to keep the old contents until the new ones are complete, but there is a window where neither file exists.  
**Impact**: If the process stops or rename fails after remove succeeds, the stored identifiers are lost.  
**Recommendation**: Replace the file in a single operation, such as MoveFileEx with MOVEFILE_REPLACE_EXISTING on Windows, instead of remove followed by rename.

**Entry**: 4  
**Classification**: INCONCLUSIVE  
**Location**: src/http_client.c:127  
**Description**: The loop bound changed from MAX_IDENTIFIERS to identifiers_size. The array declaration and the caller's size are outside the git diff, so it cannot be confirmed that identifiers_size never exceeds the array's dimension.  
**Impact**: If identifiers_size is larger than the array, the loop reads out of bounds.  
**Recommendation**: Confirm at the call site that the array holds at least identifiers_size entries.
