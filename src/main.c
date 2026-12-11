/**
 * @file main.c
 */

#include <stdio.h>
#include <stdlib.h>

#include "file_handler.h"
#include "tcp_client.h"
#include "http_client.h"

static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client);

/**
 * @brief Entry point of the application.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] argc Number of command-line arguments.
 * @param[in] argv Array of command-line argument strings.
 *
 * @return EXIT_SUCCESS on success, EXIT_FAILURE on error.
 */
int main(void) {

    // Initialization

    char api_key[API_KEY_SIZE];

    tcp_client_t tcp_client = {
        .address = DEFAULT_ADDRESS,
        .port = DEFAULT_PORT
    };

    // Get API key

    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to read API key\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    // Setup TCP client

    if (setup_tcp_connection(&tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set up TCP connection\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    // Send TCP message

    const char *subject = "Space exploration"; // TODO: Temporary value, replace with actual subject (= user input)

    if (prepare_and_send_message(&tcp_client, api_key, subject) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to prepare and/or send message\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    // Receive data

    char fact_buffer[MAX_FACT_SIZE];
    char identifier_buffer[MAX_IDENTIFIER_SIZE];
    char source_buffer[MAX_SOURCE_SIZE];

    if (receive_data(&tcp_client, fact_buffer, (int)sizeof(fact_buffer), identifier_buffer, (int)sizeof(identifier_buffer), source_buffer, (int)sizeof(source_buffer)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to receive data\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    (void)fprintf(stdout, "Fact: %s\nIdentifier: %s\nSource: %s\n", fact_buffer, identifier_buffer, source_buffer);

    // Cleanup

    if (cleanup(api_key, sizeof(api_key), &tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to do a full clean up\n", __FILE__, __LINE__);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

/**
 * @brief Cleans up resources used by the application.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] api_key Pointer to a char array containing the API key.
 * @param[in] api_key_size Size of the API key in bytes.
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 *
 * @return 0 on success, -1 on error.
 */
static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client) {
    int res = 0;

    // TCP client cleanup

    if (tcp_client != NULL) {
        if (cleanup_tcp_client(tcp_client) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up TCP client\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    // WSA cleanup

    WSACleanup();

    // API key cleanup

    if (api_key != NULL && api_key_size > 0U) {
        if (cleanup_api_key(api_key, api_key_size) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up API key\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    return res;
}
