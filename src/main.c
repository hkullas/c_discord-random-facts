#include <stdio.h>

#include "file_handler.h"

// NOTE: Currently just dealing with dummy data and testing things,
// so no reason to do any review per 3CAN on this function at the moment.
int main() {
    char api_key[API_KEY_SIZE];
    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "Failed to read API key\n");
        return 1;
    }

    (void)printf("API Key: %s\n", api_key);
    return 0;
}
