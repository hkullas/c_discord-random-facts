/**
 * @file main.c
 */

/*
 * THE ENTIRETY OF THIS FILE IS JUST A TESTING GROUND
 * UNTIL I HAVE THE FEATURES TESTED OUT AND FULLY WORKING.
 *
 * THIS FILE DOES NOT NEED TO BE CHECKED OR REVIEWED.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include <winsock2.h>

#include "file_handler.h"
#include "tcp_client.h"
#include "json_handler.h"
#include "websocket_client.h"

static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client);

/** */
int main(void) {
    srand((unsigned int)time(NULL));

    char api_key[API_KEY_SIZE];

    tcp_client_t tcp_client = {
        .address = "generativelanguage.googleapis.com",
        .port = "443"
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

    char subject[64] = {0};

    if (printf("Give a subject: ") < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to prompt for subject\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    int get = scanf_s("%[^\n]", subject, (unsigned int)sizeof(subject));

    if (get != 1 || subject[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: Failed to read subject\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    char identifiers[MAX_IDENTIFIERS][MAX_IDENTIFIER_SIZE + 2U] = {0};
    size_t identifiers_size = sizeof(identifiers) / sizeof(identifiers[0]);

    if (prepare_and_send_message(&tcp_client, api_key, subject, identifiers, identifiers_size) != 0) {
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

    // (void)fprintf(stdout, "Fact: %s\n", fact_buffer);
    // (void)fprintf(stdout, "Identifier: %s\n", identifier_buffer);
    // (void)fprintf(stdout, "Source: %s\n", source_buffer);

    if (write_fact_identifiers(identifiers, identifiers_size, identifier_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to write fact identifiers\n", __FILE__, __LINE__);
        (void)cleanup(api_key, sizeof(api_key), &tcp_client);
        return EXIT_FAILURE;
    }

    (void)temp();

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
