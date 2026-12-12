/**
 * @file main.c
 */

/*
 * THE ENTIRETY OF THIS FILE IS JUST A PROOF OF CONCEPT UNTIL I HAVE THE FEATURES TESTED OUT AND FULLY WORKING.
 * THIS FILE DOES NOT NEED TO BE CHECKED OR REVIEWED.
 */

#include <stdio.h>
#include <stdlib.h>

#include <winsock2.h>

#include "file_handler.h"
#include "tcp_client.h"
#include "http_client.h"

static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client);

/** */
int main(void) {
    char api_key[API_KEY_SIZE];

    tcp_client_t tcp_client = {
        .address = DEFAULT_ADDRESS,
        .port = DEFAULT_PORT
    };

    if (read_api_key(api_key, sizeof(api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to read API key\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    if (setup_tcp_connection(&tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set up TCP connection\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    const char *subject = "Space exploration"; // TODO: Temporary value, replace with actual subject (= user input)

    if (prepare_and_send_message(&tcp_client, api_key, subject) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to prepare and/or send message\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    char fact_buffer[MAX_FACT_SIZE] = {0};
    char identifier_buffer[MAX_IDENTIFIER_SIZE] = {0};
    char source_buffer[MAX_SOURCE_SIZE] = {0};

    if (receive_data(&tcp_client, fact_buffer, identifier_buffer, source_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to receive data\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    (void)fprintf(stdout, "Fact: %s\nIdentifier: %s\nSource: %s\n", fact_buffer, identifier_buffer, source_buffer);

    if (cleanup(api_key, sizeof(api_key), &tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to do a full clean up\n", __FILE__, __LINE__);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

/** */
static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client) {
    int res = 0;

    if (tcp_client != NULL) {
        if (cleanup_tcp_client(tcp_client) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up TCP client\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    WSACleanup();

    if (api_key != NULL && api_key_size > 0U) {
        if (cleanup_api_key(api_key, api_key_size) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up API key\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    return res;
}
