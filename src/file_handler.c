/**
 * @file file_handler.c
 * @brief Handles reading and cleaning up the API keys from files.
 */

#include "file_handler.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define API_KEY_FILE ".secrets/api_key.txt"

int cleanup_api_key(char *api_key, size_t size) {
    if (api_key == NULL || size == 0U) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for cleanup_api_key\n", __FILE__, __LINE__);
        return -1;
    }

    volatile unsigned char *volatile_api_key = (volatile unsigned char *)api_key;

    for (size_t i = 0; i < size; i++) {
        volatile_api_key[i] = '\0';
    }

    return 0;
}

int read_api_key(char *api_key, size_t size) {
    if (api_key == NULL || size <= 1U || size > INT_MAX) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for read_api_key\n", __FILE__, __LINE__);
        return -1;
    }

    FILE *file = NULL;

    if (fopen_s(&file, API_KEY_FILE, "rb") != 0 || file == NULL) {
        (void)fprintf(stderr, "%s:%d: Failed to open API key file: %s\n", __FILE__, __LINE__, API_KEY_FILE);
        return -1;
    }

    size_t i = 0;

    for (; i < size - 1U; i++) {
        int c = fgetc(file);

        if (c == EOF) {
            if (!feof(file)) {
                (void)fprintf(stderr, "%s:%d: Error reading API key file: %s\n", __FILE__, __LINE__, API_KEY_FILE);
                (void)fclose(file);
                (void)cleanup_api_key(api_key, size);
                return -1;
            }

            break;
        }

        // NOTE: API key is a single token; content after the first whitespace or NUL is intentionally ignored
        if (isspace((unsigned char)c) || c == '\0') {
            break;
        }

        api_key[i] = (char)c;
    }

    api_key[i] = '\0';

    if (i == size - 1U) {
        int next_c = fgetc(file);

        // NOTE: API key is a single token; content after the first whitespace or NUL is intentionally ignored
        if (next_c != EOF && !isspace((unsigned char)next_c) && next_c != '\0') {
            (void)fprintf(stderr, "%s:%d: API key exceeds maximum length of %zu characters\n", __FILE__, __LINE__, size - 1U);
            (void)fclose(file);
            (void)cleanup_api_key(api_key, size);
            return -1;
        }
        else if (next_c == EOF && ferror(file)) {
            (void)fprintf(stderr, "%s:%d: Error reading API key file: %s\n", __FILE__, __LINE__, API_KEY_FILE);
            (void)fclose(file);
            (void)cleanup_api_key(api_key, size);
            return -1;
        }
    }

    if (fclose(file) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to close API key file: %s\n", __FILE__, __LINE__, API_KEY_FILE);
        (void)cleanup_api_key(api_key, size);
        return -1;
    }

    if (api_key[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: API key file is empty: %s\n", __FILE__, __LINE__, API_KEY_FILE);
        (void)cleanup_api_key(api_key, size);
        return -1;
    }

    return 0;
}
