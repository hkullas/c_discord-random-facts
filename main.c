#include <stdio.h>

#include "file_handler.h"

int main() {
    char api_key[256];
    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        fprintf(stderr, "Failed to read API key\n");
        return 1;
    }

    printf("API Key: %s\n", api_key);
    return 0;
}
