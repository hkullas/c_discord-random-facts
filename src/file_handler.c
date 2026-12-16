/**
 * @file file_handler.c
 */

/* ===== INCLUDES ================================================== */

#include "file_handler.h"

#include <corecrt.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "json_handler.h"

/* ===== PUBLIC FUNCTIONS ================================================== */

int read_api_key(const char *api_key_file, char *api_key, size_t size) {
    if (api_key == NULL || size <= 1U || size > INT_MAX) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for read_api_key\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Open the file.

    FILE *file = NULL;

    if (fopen_s(&file, api_key_file, "rb") != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to open API key file: %s\n", __FILE__, __LINE__, api_key_file);
        return -1;
    }

    // =====
    // Read one char at a time to extract the API key.

    size_t i = 0;

    for (; i < size - 1U; i++) {
        int c = fgetc(file);

        if (c == EOF) {
            if (!feof(file)) {
                (void)fprintf(stderr, "%s:%d: Error reading API key file: %s\n", __FILE__, __LINE__, api_key_file);
                (void)fclose(file);
                (void)cleanup_api_key(api_key, size);
                return -1;
            }

            break;
        }

        // NOTE: API key is a single token; content after the first whitespace or NUL is intentionally ignored.
        if (isspace((unsigned char)c) || c == '\0') {
            break;
        }

        api_key[i] = (char)c;
    }

    api_key[i] = '\0';

    // =====
    // Make sure that we reached the end of line/file.

    if (i == size - 1U) {
        int next_c = fgetc(file);

        // NOTE: API key is a single token; content after the first whitespace or NUL is intentionally ignored.
        if (next_c != EOF && !isspace((unsigned char)next_c) && next_c != '\0') {
            (void)fprintf(stderr, "%s:%d: API key exceeds maximum length of %zu characters\n", __FILE__, __LINE__, size - 1U);
            (void)fclose(file);
            (void)cleanup_api_key(api_key, size);
            return -1;
        }
        else if (next_c == EOF && ferror(file)) {
            (void)fprintf(stderr, "%s:%d: Error reading API key file: %s\n", __FILE__, __LINE__, api_key_file);
            (void)fclose(file);
            (void)cleanup_api_key(api_key, size);
            return -1;
        }
    }

    // =====
    // Necessary cleanup and simple validation.

    if (fclose(file) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to close API key file: %s\n", __FILE__, __LINE__, api_key_file);
        (void)cleanup_api_key(api_key, size);
        return -1;
    }

    if (api_key[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: API key file is empty: %s\n", __FILE__, __LINE__, api_key_file);
        (void)cleanup_api_key(api_key, size);
        return -1;
    }

    return 0;
}

int cleanup_api_key(char *api_key, size_t size) {
    if (api_key == NULL || size == 0U) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for cleanup_api_key\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Erase API key from the memory.

    volatile unsigned char *volatile_api_key = (volatile unsigned char *)api_key;

    for (size_t i = 0; i < size; i++) {
        volatile_api_key[i] = '\0';
    }

    return 0;
}

int get_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size) {
    if (identifiers == NULL || identifiers_size == 0U) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for get_fact_identifiers\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Open the identifiers file, or create one if one did not already exist.

    FILE *file = NULL;
    bool file_created = false;

    errno_t res = fopen_s(&file, IDENTIFIERS_FILE, "r");

    if (res != 0) {
        if (res != ENOENT) {
            (void)fprintf(stderr, "%s:%d: Failed to open identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
            return -1;
        }

        if (fopen_s(&file, IDENTIFIERS_FILE, "w") != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to create identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
            return -1;
        }

        if (fprintf(file, "\n") < 0) {
            (void)fprintf(stderr, "%s:%d: Failed to write to identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
            (void)fclose(file);
            return -1;
        }

        if (fclose(file) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to close identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
            return -1;
        }

        file_created = true;
    }

    if (file_created == true) {
        if (fopen_s(&file, IDENTIFIERS_FILE, "r") != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to open identifiers file for reading: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
            return -1;
        }
    }

    // =====
    // Extract the identifiers into an array of strings.

    size_t current_index = 0;

    for (int i = 0; i < (int)identifiers_size; i++) {
        char temp_identifier[sizeof(identifiers[i])] = {0};

        if (fgets(temp_identifier, sizeof(identifiers[i]), file) == NULL) {
            if (feof(file)) {
                break;
            }
            else if (ferror(file)) {
                (void)fprintf(stderr, "%s:%d: Error reading identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
                (void)fclose(file);
                return -1;
            }
            else {
                (void)fprintf(stderr, "%s:%d: Unexpected error reading identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
                (void)fclose(file);
                return -1;
            }
        }

        size_t len = strlen(temp_identifier);

        if (temp_identifier[0] == '\0') {
            break;
        }
        else if (len == 1 && temp_identifier[0] == '\n') {
            continue;
        }
        else if (len > 0 && temp_identifier[len - 1] == '\n') {
            if (snprintf(identifiers[current_index], sizeof(identifiers[current_index]), "%s", temp_identifier) < 0) {
                (void)fprintf(stderr, "%s:%d: Failed to copy identifier to identifiers array\n", __FILE__, __LINE__);
                (void)fclose(file);
                return -1;
            }

            identifiers[current_index][len - 1] = '\0';
            current_index++;
        }
    }

    // =====
    // Necessary cleanup.

    if (fclose(file) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to close identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
        return -1;
    }

    return 0;
}

int write_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size, char *identifier_buffer) {
    if (identifiers == NULL || identifiers_size == 0U || identifier_buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for write_fact_identifiers\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Open the identifiers file and get the count from the array of strings.

    FILE *file = NULL;

    if (fopen_s(&file, TEMP_IDENTIFIERS_FILE, "w") != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to open identifiers file for writing: %s\n", __FILE__, __LINE__, TEMP_IDENTIFIERS_FILE);
        return -1;
    }

    int items = 0;

    for (int i = 0; i < (int)identifiers_size; i++) {
        if (identifiers[i][0] == '\0') {
            break;
        }

        items++;
    }

    // =====
    // Write the previous identifiers and the identifier from the latest fact response to a temporary file.

    const int start_index = items < (int)identifiers_size ? 0 : 1;

    for (int j = start_index; j < items; j++) {
        if (strchr(identifiers[j], '"') != NULL) {
            continue;
        }
        else if (fprintf(file, "%s\n", identifiers[j]) < 0) {
            (void)fprintf(stderr, "%s:%d: Failed to write identifier to identifiers file: %s\n", __FILE__, __LINE__, identifiers[j]);
            (void)fclose(file);
            return -1;
        }
    }

    if (strchr(identifier_buffer, '"') == NULL) {
        if (fprintf(file, "%s\n", identifier_buffer) < 0) {
            (void)fprintf(stderr, "%s:%d: Failed to write identifier to identifiers file: %s\n", __FILE__, __LINE__, identifier_buffer);
            (void)fclose(file);
            return -1;
        }
    }

    // =====
    // Necessary cleanup and remove-rename shenanigans.

    if (fclose(file) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to close identifiers file: %s\n", __FILE__, __LINE__, TEMP_IDENTIFIERS_FILE);
        return -1;
    }

    if (remove(IDENTIFIERS_FILE) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to remove identifiers file: %s\n", __FILE__, __LINE__, IDENTIFIERS_FILE);
        return -1;
    }

    if (rename(TEMP_IDENTIFIERS_FILE, IDENTIFIERS_FILE) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to rename temporary identifiers file to identifiers file: %s\n", __FILE__, __LINE__, TEMP_IDENTIFIERS_FILE);
        return -1;
    }

    return 0;
}
