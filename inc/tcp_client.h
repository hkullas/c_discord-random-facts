/**
 * @file tcp_client.h
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define DEFAULT_ADDRESS "127.0.0.1"
#define DEFAULT_PORT "8000"

#define SOCKET_TIMEOUT 20000U

#define MAX_RECEIVE_SIZE 4096U
#define MAX_RECV_PAYLOAD_SIZE 2048U

#include <stdbool.h>
#include <stddef.h>

#include <bearssl.h>
#include <winsock2.h>

#include "bearssl_ssl.h"
#include "bearssl_x509.h"

#include "json_handler.h"

/** */
typedef struct tcp_client {
    const char *address;
    const char *port;
    SOCKET socket;
    bool is_connected;
    br_ssl_client_context ssl_ctx;
    br_x509_minimal_context x509_ctx;
    unsigned char io_buffer[BR_SSL_BUFSIZE_BIDI];
    br_sslio_context io_ctx;
    bool is_tls_initialized;
    bool is_shutting_down;
} tcp_client_t;

/** */
int setup_tcp_connection(struct tcp_client *tcp_client);

/** */
int prepare_and_send_message(struct tcp_client *tcp_client, const char *api_key, const char *subject, char identifiers[][MAX_IDENTIFIER_SIZE + 2U], size_t identifiers_size);

/** */
int receive_data(struct tcp_client *tcp_client, char *fact_buffer, char *identifier_buffer, char *source_buffer);

/** */
int cleanup_tcp_client(struct tcp_client *tcp_client);

#endif
