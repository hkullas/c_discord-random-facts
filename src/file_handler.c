#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif

#include "file_handler.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

#define API_KEY_FILE ".secrets/api_key.txt"

int read_api_key(char *api_key, size_t size) {
    if (api_key == NULL || size == 0) {
        (void)fprintf(stderr, "%s:%d:%d Invalid arguments to read_api_key\n", __FILE__, __LINE__, errno);
        return -1;
    }

    FILE *file = fopen(API_KEY_FILE, "r");

    if (file == NULL) {
        (void)fprintf(stderr, "%s:%d:%d Error opening API key file\n", __FILE__, __LINE__, errno);
        return -1;
    }

    if (fgets(api_key, size, file) == NULL) {
        (void)fprintf(stderr, "%s:%d:%d Error reading API key from file\n", __FILE__, __LINE__, errno);
        (void)fclose(file);
        return -1;
    }

    size_t len = strlen(api_key);

    if (len > 0 && api_key[len - 1] == '\n') {
        api_key[len - 1] = '\0';
    }

    if (fclose(file) != 0) {
        (void)fprintf(stderr, "%s:%d:%d Error closing API key file\n", __FILE__, __LINE__, errno);
        return -1;
    }

    return 0;
}
