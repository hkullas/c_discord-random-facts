/**
 * @file main.c
 */

/* ===== INCLUDES ================================================== */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <winsock2.h>

#include "error_codes.h"
#include "file_handler.h"
#include "tcp_client.h"
#include "http_client.h"
#include "json_handler.h"
#include "websocket_client.h"

/* ===== VARIABLES ================================================== */

static const char GEMINI[] = "GEMINI";
static const char DISCORD[] = "DISCORD";

static bool wsa_initialized = false;
static bool gemini_connected = false;
static bool discord_connected = false;

/* ===== PRIVATE PROTOTYPES ================================================== */

static int run(void);
static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client);
static void wsa_cleanup(void);

/* ===== PUBLIC FUNCTIONS ================================================== */

/**
 * @brief Entry point of the program.
 * @return Exit status code.
 */
int main(void) {

    // =====
    // Run the program.

    int app = run();

    // TODO: Cascading error returns -- this should be the only place where an error code and message is written into stderr.
    if (app != APP_OK) {
        (void)fprintf(stderr, "%s:%d: An error occurred while running the program\n", __FILE__, __LINE__);
    }

    return app;
}

/* ===== PRIVATE FUNCTIONS ================================================== */

/**
 * @brief Runs the main logic of the program.
 * @return Exit status code.
 */
static int run(void) {

    // =====
    // Setup the program.

    time_t t = time(NULL);

    if (t == (time_t)(-1)) {
        (void)fprintf(stderr, "%s:%d: Failed to get the current calendar time\n", __FILE__, __LINE__);
        return ERR_UNKNOWN;
    }

    srand((unsigned int)t);

    if (initialize_winsock() != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to initialize Winsock\n", __FILE__, __LINE__);
        return ERR_UNKNOWN;
    }

    wsa_initialized = true;

    // =====
    // Setup Gemini connection.

    char g_api_key[API_KEY_SIZE];

    tcp_client_t gemini_client = {
        .id = GEMINI,
        .address = "generativelanguage.googleapis.com",
        .port = "443"
    };

    if (read_api_key(G_API_KEY_FILE, g_api_key, sizeof(g_api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to read API key\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        return ERR_UNKNOWN;
    }

    if (setup_tcp_connection(&gemini_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set up TCP connection\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        return ERR_UNKNOWN;
    }

    gemini_connected = true;

    // =====
    // Setup Discord connection.

    char d_api_key[API_KEY_SIZE];

    tcp_client_t discord_client = {
        .id = DISCORD,
        .address = "discord.com",
        .port = "443"
    };

    if (read_api_key(D_API_KEY_FILE, d_api_key, sizeof(d_api_key)) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to read API key\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    if (setup_tcp_connection(&discord_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set up TCP connection\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // TODO: Placeholder for the upcoming WebSocket connection to Discord...
    (void)temp();

    discord_connected = true;

    // =====
    // Get subject from the user.

    char subject[MAX_SUBJECT_SIZE] = {0};

    if (printf("Give a subject: ") < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to prompt for subject\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    int get_subject = scanf_s("%[^\n]", subject, (unsigned int)sizeof(subject));

    if (get_subject != 1 || subject[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: Failed to read subject\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // =====
    // Compose and send request to Gemini.

    char request[MAX_REQUEST_SIZE] = {0};
    int request_size = (int)sizeof(request);
    char identifiers[MAX_IDENTIFIERS][MAX_IDENTIFIER_SIZE + 2U] = {0};
    size_t identifiers_size = sizeof(identifiers) / sizeof(identifiers[0]);

    if (compose_gemini_request(&gemini_client, g_api_key, subject, request, &request_size, identifiers, identifiers_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create HTTP request\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // (void)printf("Sending to: %s\n", gemini_client.id);
    // (void)printf("Sending %d bytes\n", request_size);
    // (void)printf("Sending data:\n%s\n", request);

    if (send_message(&gemini_client, request, request_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to send message\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // =====
    // Receive response from Gemini and parse the payload.

    char payload_buffer[MAX_RECV_PAYLOAD_SIZE] = {0};

    if (receive_data(&gemini_client, payload_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to receive data\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // (void)fprintf(stdout, "Payload: %s\n", payload_buffer);

    char fact_buffer[MAX_FACT_SIZE] = {0};
    char identifier_buffer[MAX_IDENTIFIER_SIZE] = {0};
    char source_buffer[MAX_SOURCE_SIZE] = {0};

    if (parse_payload(payload_buffer, fact_buffer, identifier_buffer, source_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to parse HTTP payload\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // TODO: Validate the received data (fact, identifier, source) before proceeding -- e.g. replace all " with ', remove newlines, etc.
    // (void)fprintf(stdout, "Fact: %s\n", fact_buffer);
    // (void)fprintf(stdout, "Identifier: %s\n", identifier_buffer);
    // (void)fprintf(stdout, "Source: %s\n", source_buffer);

    // =====
    // Compose and send request to Discord.

    char message[MAX_REQUEST_SIZE] = {0};
    int message_size = (int)sizeof(message);

    if (compose_discord_request(&discord_client, d_api_key, fact_buffer, source_buffer, message, &message_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create HTTP request\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // (void)printf("Sending to: %s\n", discord_client.id);
    // (void)printf("Sending %d bytes\n", request_size);
    // (void)printf("Sending data:\n%s\n", request);

    if (send_message(&discord_client, message, message_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to send message\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // =====
    // Receive response from Discord.

    char response_buffer[MAX_RECEIVE_SIZE] = {0};

    if (receive_data(&discord_client, response_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to receive data\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // (void)fprintf(stdout, "Response: %s\n", response_buffer);

    // =====
    // Update fact identifiers.

    if (write_fact_identifiers(identifiers, identifiers_size, identifier_buffer) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to write fact identifiers\n", __FILE__, __LINE__);
        (void)cleanup(g_api_key, sizeof(g_api_key), &gemini_client);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    // =====
    // Perform cleanup.

    if (cleanup(g_api_key, sizeof(g_api_key), &gemini_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to do a cleanup for %s\n", __FILE__, __LINE__, gemini_client.id);
        (void)cleanup(d_api_key, sizeof(d_api_key), &discord_client);
        return ERR_UNKNOWN;
    }

    if (cleanup(d_api_key, sizeof(d_api_key), &discord_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to do a cleanup for %s\n", __FILE__, __LINE__, discord_client.id);
        return ERR_UNKNOWN;
    }

    if (wsa_initialized == true) {
        wsa_cleanup();
    }

    return APP_OK;
}

/**
 * @brief Cleans up the TCP client and erases the API key, then shuts down Winsock once no clients remain connected.
 * @param[in,out] api_key Pointer to the API key buffer; its contents are erased.
 * @param[in] api_key_size Size of the API key buffer.
 * @param[in,out] tcp_client Pointer to the TCP client structure; its connection state is reset.
 * @return 0 on success, -1 on failure.
 */
static int cleanup(char *api_key, size_t api_key_size, struct tcp_client *tcp_client) {
    assert(api_key != NULL);
    assert(api_key_size > 0U);
    assert(tcp_client != NULL);

    int res = 0;

    // =====
    // Cleanup TCP sockets (including TLS info) and API keys.

    if (tcp_client != NULL) {
        if (cleanup_tcp_client(tcp_client) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up TCP client\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    if (api_key != NULL && api_key_size > 0U) {
        if (cleanup_api_key(api_key, api_key_size) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to clean up API key\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    // =====
    // Do the WSA cleanup only after all TCP sockets have been closed.

    if (tcp_client != NULL && strcmp(tcp_client->id, GEMINI) == 0) {
        gemini_connected = false;
    }
    else if (tcp_client != NULL && strcmp(tcp_client->id, DISCORD) == 0) {
        discord_connected = false;
    }

    if (gemini_connected == false && discord_connected == false) {
        wsa_cleanup();
    }

    return res;
}

/**
 * @brief Shuts down Winsock and marks it as uninitialized.
 */
static void wsa_cleanup(void) {
    // NOTE: No harm done even if this has been called before, so no need for assertions.

    WSACleanup();
    wsa_initialized = false;
}
