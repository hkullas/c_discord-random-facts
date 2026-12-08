#include <stdio.h>
#include <stdlib.h>

#include "file_handler.h"

int main() {
    char api_key[API_KEY_SIZE];

    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "Failed to read API key\n");
        return EXIT_FAILURE;
    }

    (void)printf("API Key: %s\n", api_key);

    if (cleanup_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "Failed to clean up API key\n");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
