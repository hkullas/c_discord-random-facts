/**
 * @file main.c
 * @brief Entry point for the application.
 */

#include <stdio.h>
#include <stdlib.h>

#include "file_handler.h"
#include "tcp_client.h"

static int cleanup(char *api_key, size_t api_key_size);

/**
 * @brief Main function of the application.
 *
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error.
 */
int main(void) {

    // API key

    char api_key[API_KEY_SIZE];

    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to read API key\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key));
        return EXIT_FAILURE;
    }

    // TCP client

    if (setup_tcp_connection("127.0.0.1", "8000") != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set up TCP connection\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key));
        return EXIT_FAILURE;
    }

    // Cleanup

    if (cleanup(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to do a full clean up\n", __FILE__, __LINE__);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

/** */
static int cleanup(char *api_key, size_t api_key_size) {
    if (api_key != NULL && api_key_size > 0U) {
        if (cleanup_api_key(api_key, api_key_size) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up API key\n", __FILE__, __LINE__);
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}
