/**
 * @file tcp_client.h
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

/* ===== INCLUDES ================================================== */

#include <stdbool.h>
#include <stddef.h>

#include <bearssl.h>
#include <winsock2.h>

#include "bearssl_ssl.h"
#include "bearssl_x509.h"

/* ===== MACROS ================================================== */

#define DEFAULT_ADDRESS "127.0.0.1"
#define DEFAULT_PORT "8000"

#define SOCKET_TIMEOUT 20000U

#define MAX_RECEIVE_SIZE 4096U
#define MAX_RECV_PAYLOAD_SIZE 2048U

/* ===== STRUCTS ================================================== */

/**
 * @brief Structure representing a TCP client with optional TLS support.
 */
typedef struct tcp_client {
    const char *id; /** < Unique identifier for the TCP client. > */
    const char *address; /** < IP address of the TCP server. > */
    const char *port; /** < Port number of the TCP server. > */
    SOCKET socket; /** < Socket descriptor. > */
    bool is_connected; /** < Connection status. > */
    br_ssl_client_context ssl_ctx; /** < SSL context for TLS connections. > */
    br_x509_minimal_context x509_ctx; /** < X.509 context for TLS connections. > */
    unsigned char io_buffer[BR_SSL_BUFSIZE_BIDI]; /** < I/O buffer for TLS connections. > */
    br_sslio_context io_ctx; /** < I/O context for TLS connections. > */
    bool is_tls_initialized; /** < TLS initialization status. > */
    bool is_shutting_down; /** < Shutdown status. > */
} tcp_client_t;

/* ===== PUBLIC PROTOTYPES ================================================== */

/**
 * @brief Initializes Winsock 2.2 for network communication.
 * @return 0 on success, -1 on failure.
 */
int initialize_winsock(void);

/**
 * @brief Connects the client's socket to the server and performs the TLS handshake.
 * @param[in,out] tcp_client Client to connect; its socket and TLS state are set up.
 * @return 0 on success, -1 on failure.
 */
int setup_tcp_connection(struct tcp_client *tcp_client);

/**
 * @brief Sends a request over the TLS connection.
 * @param[in,out] tcp_client Connected client whose TLS I/O state is updated.
 * @param[in] request Buffer containing the request to send.
 * @param[in] request_size Number of bytes in the request.
 * @return 0 on success, -1 on failure.
 */
int send_message(struct tcp_client *tcp_client, const char *request, int request_size);

/**
 * @brief Receives the full HTTP response from the TLS connection.
 * @param[in,out] tcp_client Connected client whose TLS I/O state is updated.
 * @param[out] payload_buffer Buffer that receives the decoded response payload.
 * @return 0 on success, -1 on failure.
 */
int receive_data(struct tcp_client *tcp_client, char *payload_buffer);

/**
 * @brief Closes the TLS session and socket of the TCP client.
 * @param[in,out] tcp_client Client whose connection state is reset.
 * @return 0 on success, -1 on failure.
 */
int cleanup_tcp_client(struct tcp_client *tcp_client);

#endif
