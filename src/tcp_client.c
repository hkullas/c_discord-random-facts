/**
 * @file tcp_client.c
 */

/* ===== INCLUDES ================================================== */

#include "tcp_client.h"

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <bearssl.h>
#include <minwinbase.h>
#include <minwindef.h>
#include <winerror.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include "bearssl_ssl.h"
#include "trust_anchors.h"

#include "http_client.h"

/* ===== PRIVATE PROTOTYPES ================================================== */

static int create_and_connect_to_socket(struct tcp_client *tcp_client);
static int get_address_list(const char *address, const char *port, struct addrinfo **address_list);
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int set_socket_options(struct tcp_client *tcp_client);
static int initialize_tls(struct tcp_client *tcp_client);

static int handle_read(int *received_bytes, int res, char *recv_buffer, bool *headers_received, char **current_pos, bool *is_json_response, bool *is_chunked, bool *missing_data, char *payload, bool *payload_received);

static int close_socket(SOCKET socket_ctx);

static int tls_read(void *ctx, unsigned char *buf, size_t len);
static int tls_write(void *ctx, const unsigned char *buf, size_t len);

/* ===== PUBLIC FUNCTIONS ================================================== */

int initialize_winsock(void) {

    // =====
    // Initialize and validate Winsock.

    WSADATA wsa_data;

    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        (void)fprintf(stderr, "%s:%d: WSAStartup failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    if (LOBYTE(wsa_data.wVersion) != 2 || HIBYTE(wsa_data.wVersion) != 2) {
        (void)fprintf(stderr, "%s:%d: Winsock version 2.2 is not supported\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int setup_tcp_connection(struct tcp_client *tcp_client) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for setup_tcp_connection\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->is_connected == true) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is already connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    // =====
    // Setup TCP client and connect.

    tcp_client->address = tcp_client->address != NULL ? tcp_client->address : DEFAULT_ADDRESS;
    tcp_client->port = tcp_client->port != NULL ? tcp_client->port : DEFAULT_PORT;
    tcp_client->socket = INVALID_SOCKET;
    tcp_client->is_tls_initialized = false;

    if (create_and_connect_to_socket(tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create and/or connect to socket\n", __FILE__, __LINE__);
        return -1;
    }

    if (set_socket_options(tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set socket options\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Handle TLS (initialization, handshake, etc.)

    if (initialize_tls(tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to initialize TLS context\n", __FILE__, __LINE__);
        return -1;
    }

    tcp_client->is_shutting_down = false;

    return 0;
}

int send_message(struct tcp_client *tcp_client, const char *request, int request_size) {
    if (tcp_client == NULL || request == NULL || request_size <= 0) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for send_message\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    // =====
    // Make sure all the intended bytes will be sent, whether in chunks or not.

    int res = 0;
    int sent_bytes = 0;

    while (sent_bytes < request_size) {
        // NOTE: Apparently could also just use br_sslio_write_all() which would handle the loop internally, but since I have already done this pre-TLS implementation...
        res = br_sslio_write(&tcp_client->io_ctx, (request + sent_bytes), (size_t)(request_size - sent_bytes));

        if (res > 0) {
            sent_bytes += res;
            continue;
        }
        else if (res == SOCKET_ERROR) {
            int error_code = WSAGetLastError();

            if (error_code == WSAETIMEDOUT) {
                (void)fprintf(stderr, "%s:%d: send timed out\n", __FILE__, __LINE__);
            }
            else {
                (void)fprintf(stderr, "%s:%d: send failed: %d\n", __FILE__, __LINE__, error_code);
            }

            return -1;
        }
        else {
            (void)fprintf(stderr, "%s:%d: An unexpected error occurred at send()\n", __FILE__, __LINE__);
            return -1;
        }
    }

    // =====
    // Validating before finalizing.

    if (sent_bytes != request_size) {
        (void)fprintf(stderr, "%s:%d: Sent bytes (%d) does not match request size (%d)\n", __FILE__, __LINE__, sent_bytes, request_size);
        return -1;
    }
    else if (br_sslio_flush(&tcp_client->io_ctx) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to flush SSL I/O buffer\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int receive_data(struct tcp_client *tcp_client, char *payload_buffer) {
    if (tcp_client == NULL || payload_buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for receive_data\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    // =====
    // Prepare for receiving response.

    char recv_buffer[MAX_RECEIVE_SIZE] = {0};
    int recv_buffer_size = (int)sizeof(recv_buffer);

    int received_bytes = 0;

    bool headers_received = false;
    bool payload_received = false;
    bool is_json_response = false;
    bool is_chunked = false;
    bool missing_data = false;

    char *current_pos = recv_buffer;

    // =====
    // Receive the full response before returning.

    while (received_bytes < recv_buffer_size) {
        if (recv_buffer_size - received_bytes == 1) {
            (void)fprintf(stderr, "%s:%d: Receive buffer is full\n", __FILE__, __LINE__);
            return -1;
        }

        // NOTE: Apparently could also just use br_sslio_read_all() which would handle the loop internally, but since I have already done this pre-TLS implementation...
        int res = br_sslio_read(&tcp_client->io_ctx, (recv_buffer + received_bytes), (size_t)(recv_buffer_size - received_bytes - 1));

        if (res > 0) {
            int handle_res = handle_read(&received_bytes, res, recv_buffer, &headers_received, &current_pos, &is_json_response, &is_chunked, &missing_data, payload_buffer, &payload_received);

            if (handle_res == 0) {
                break;
            }
            else if (handle_res == 1) {
                continue;
            }
            else {
                (void)fprintf(stderr, "%s:%d: Failed to handle received data\n", __FILE__, __LINE__);
                return -1;
            }
        }
        else if (res == 0) {
            (void)fprintf(stderr, "%s:%d: Connection closed by server\n", __FILE__, __LINE__);
            return -1;
        }
        else if (res == SOCKET_ERROR) {
            int wsa_error_code = WSAGetLastError();

            if (wsa_error_code == WSAETIMEDOUT) {
                (void)fprintf(stderr, "%s:%d: recv timed out\n", __FILE__, __LINE__);
                return -1;
            }
            else {
                (void)fprintf(stderr, "%s:%d: recv failed: %d\n", __FILE__, __LINE__, wsa_error_code);
                return -1;
            }
        }
        else {
            (void)fprintf(stderr, "%s:%d: An unexpected error occurred at recv()\n", __FILE__, __LINE__);
            return -1;
        }
    }

    return 0;
}

int cleanup_tcp_client(struct tcp_client *tcp_client) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for cleanup_tcp_client\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // First close the TLS securely.

    int res = 0;

    if (tcp_client->is_tls_initialized == true) {
        tcp_client->is_shutting_down = true;

        if (br_sslio_close(&tcp_client->io_ctx) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to close TLS I/O context for TCP client (%s)\n", __FILE__, __LINE__, tcp_client->address);
            res = -1;
        }

        if (br_ssl_engine_current_state(&tcp_client->ssl_ctx.eng) == BR_SSL_CLOSED) {
            int err = br_ssl_engine_last_error(&tcp_client->ssl_ctx.eng);

            if (err == 0) {
                (void)fprintf(stderr, "%s:%d: TLS socket closed\n", __FILE__, __LINE__);
            }
            else {
                (void)fprintf(stderr, "%s:%d: SSL error while closing TLS socket: %d\n", __FILE__, __LINE__, err);
                res = -1;
            }
        }
        else {
            (void)fprintf(stderr, "%s:%d: TLS socket closed without proper SSL termination\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    // =====
    // Then close the TCP socket itself (if need to).

    if (tcp_client->is_connected == true && tcp_client->socket != INVALID_SOCKET) {
        if (close_socket(tcp_client->socket) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to close socket for TCP client\n", __FILE__, __LINE__);
            res = -1;
        }
    }

    tcp_client->socket = INVALID_SOCKET;
    tcp_client->is_connected = false;

    return res;
}

/* ===== PRIVATE FUNCTIONS ================================================== */

/**
 * @brief Resolves the server address, creates a socket and connects it to the server.
 * @param[in,out] tcp_client Client whose socket and connection state are set on success.
 * @return 0 on success, -1 on failure.
 */
static int create_and_connect_to_socket(struct tcp_client *tcp_client) {
    assert(tcp_client->address != NULL);
    assert(tcp_client->port != NULL);
    assert(tcp_client->socket == INVALID_SOCKET);
    assert(tcp_client->is_connected == false);

    // =====
    // Get the full address list.

    struct addrinfo *address_list = NULL;

    if (get_address_list(tcp_client->address, tcp_client->port, &address_list) != 0) {
        freeaddrinfo(address_list);
        return -1;
    }

    // =====
    // Attempt to create the socket and connect to it.

    struct addrinfo *current_addr = address_list;
    SOCKET socket_ctx = INVALID_SOCKET;

    // TODO: Instead of trying only the first address, iterate through the list of addresses until a successful connection is made.
    if (create_socket(current_addr, &socket_ctx) != 0) {
        (void)closesocket(socket_ctx);
        socket_ctx = INVALID_SOCKET;
        freeaddrinfo(address_list);
        return -1;
    }

    if (connect_to_server(current_addr, &socket_ctx) != 0) {
        (void)closesocket(socket_ctx);
        socket_ctx = INVALID_SOCKET;
        freeaddrinfo(address_list);
        return -1;
    }

    // =====
    // Cleanups and validations/assertions.

    freeaddrinfo(address_list);

    tcp_client->socket = socket_ctx;
    tcp_client->is_connected = true;

    assert(tcp_client->address != NULL);
    assert(tcp_client->port != NULL);

    return 0;
}

/**
 * @brief Resolves the server hostname and port into a list of socket addresses.
 * @param[in] address Hostname or IP address of the server.
 * @param[in] port Port number of the server.
 * @param[out] address_list Receives the list of resolved addresses; free with freeaddrinfo().
 * @return 0 on success, -1 on failure.
 */
static int get_address_list(const char *address, const char *port, struct addrinfo **address_list) {
    assert(address != NULL);
    assert(port != NULL);
    assert(*address_list == NULL);

    // =====
    // Both IPv4 and IPv6 are supported, two-way connection & byte stream, (obviously) TCP protocol.

    struct addrinfo options;

    ZeroMemory(&options, sizeof(options));

    options.ai_family = AF_UNSPEC;
    options.ai_socktype = SOCK_STREAM;
    options.ai_protocol = IPPROTO_TCP;

    // =====
    // Get the actual addresses based on the provided hostname and port (default for TLS: 443).

    int res = getaddrinfo(address, port, &options, address_list);

    if (res != 0) {
        (void)fprintf(stderr, "%s:%d: getaddrinfo failed: %d\n", __FILE__, __LINE__, res);
        return -1;
    }

    assert(*address_list != NULL);

    return 0;
}

/**
 * @brief Creates a socket matching the family, type and protocol of an address.
 * @param[in] current_addr Address whose properties the socket is created with.
 * @param[out] socket_ctx Receives the newly created socket.
 * @return 0 on success, -1 on failure.
 */
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx) {
    assert(current_addr != NULL);
    assert(*socket_ctx == INVALID_SOCKET);

    // =====
    // Attempt to create the socket for the provided address.

    *socket_ctx = socket(current_addr->ai_family, current_addr->ai_socktype, current_addr->ai_protocol);

    if (*socket_ctx == INVALID_SOCKET) {
        (void)fprintf(stderr, "%s:%d: Error at socket(): %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    assert(*socket_ctx != INVALID_SOCKET);

    return 0;
}

/**
 * @brief Connects an existing socket to the given address.
 * @param[in] current_addr Address of the server to connect to.
 * @param[in] socket_ctx Socket to connect.
 * @return 0 on success, -1 on failure.
 */
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx) {
    assert(current_addr != NULL);
    assert(*socket_ctx != INVALID_SOCKET);

    // =====
    // Attempt to connect to the provided socket and address.

    int res = connect(*socket_ctx, current_addr->ai_addr, (int)current_addr->ai_addrlen);

    if (res == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: Unable to connect to server: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    assert(*socket_ctx != INVALID_SOCKET);

    return 0;
}

/**
 * @brief Sets the send and receive timeouts on the client's socket.
 * @param[in] tcp_client Client whose socket receives the timeout options.
 * @return 0 on success, -1 on failure.
 */
static int set_socket_options(struct tcp_client *tcp_client) {
    assert(tcp_client != NULL);
    assert(tcp_client->socket != INVALID_SOCKET);

    // =====
    // Only socket options (currnetly) needed are timeouts for both recv() and send().

    int timeout = SOCKET_TIMEOUT;

    if (setsockopt(tcp_client->socket, SOL_SOCKET, SO_SNDTIMEO, (const char *)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: setsockopt (%d) failed: %d\n", __FILE__, __LINE__, SO_SNDTIMEO, WSAGetLastError());
        return -1;
    }

    if (setsockopt(tcp_client->socket, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: setsockopt (%d) failed: %d\n", __FILE__, __LINE__, SO_RCVTIMEO, WSAGetLastError());
        return -1;
    }

    return 0;
}

/**
 * @brief Initializes the BearSSL client context and performs the TLS handshake.
 * @param[in,out] tcp_client Client whose TLS context and I/O state are set up.
 * @return 0 on success, -1 on failure.
 */
static int initialize_tls(struct tcp_client *tcp_client) {
    assert(tcp_client != NULL);
    assert(tcp_client->socket != INVALID_SOCKET);

    // =====
    // Full initialization of TLS via BearSSL.

    br_ssl_client_init_full(&tcp_client->ssl_ctx, &tcp_client->x509_ctx, TAs, TAs_NUM);
    br_ssl_engine_set_buffer(&tcp_client->ssl_ctx.eng, tcp_client->io_buffer, sizeof(tcp_client->io_buffer), 1);

    if (br_ssl_client_reset(&tcp_client->ssl_ctx, tcp_client->address, 0) != 1) {
        (void)fprintf(stderr, "%s:%d: Failed to reset SSL client context\n", __FILE__, __LINE__);
        return -1;
    }

    br_sslio_init(&tcp_client->io_ctx, &tcp_client->ssl_ctx.eng, tls_read, tcp_client, tls_write, tcp_client);

    if (br_sslio_flush(&tcp_client->io_ctx) != 0) {
        (void)fprintf(stderr, "%s:%d: TLS handshake, or BearSSL initialization, failed\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/**
 * @brief Processes one received chunk, parsing headers and payload once they are complete.
 * @param[in,out] received_bytes Total bytes received so far; increased by res.
 * @param[in] res Number of bytes in the newly received chunk.
 * @param[in,out] recv_buffer Buffer holding all received bytes; null-terminated after each chunk.
 * @param[in,out] headers_received Set to true once the headers have been parsed.
 * @param[in,out] current_pos Position in recv_buffer used while parsing.
 * @param[out] is_json_response Set to true if the response is JSON.
 * @param[out] is_chunked Set to true if the response uses chunked transfer encoding.
 * @param[out] missing_data Set to true if more data is needed to finish parsing.
 * @param[in,out] payload Buffer that receives the decoded payload.
 * @param[in,out] payload_received Set to true once the full payload has been received.
 * @return 0 when the response is complete, 1 if more data is needed, -1 on failure.
 */
static int handle_read(int *received_bytes, int res, char *recv_buffer, bool *headers_received, char **current_pos, bool *is_json_response, bool *is_chunked, bool *missing_data, char *payload, bool *payload_received) {
    assert(received_bytes != NULL);
    assert(res > 0);
    assert(recv_buffer != NULL);
    assert(headers_received != NULL);
    assert(current_pos != NULL);
    assert(is_json_response != NULL);
    assert(is_chunked != NULL);
    assert(missing_data != NULL);
    assert(payload != NULL);
    assert(payload_received != NULL);

    // =====
    // Prepare handling next chunk of data.

    static const char line_break[] = "\r\n";
    static const char zero_chunk[] = "0\r\n";

    *received_bytes += res;
    recv_buffer[*received_bytes] = '\0';

    // =====
    // Parse headers only after knowing for sure all of the headers have been received.

    if (*headers_received == false) {
        static const char separator[] = "\r\n\r\n";

        if (strstr(recv_buffer, separator) == NULL) {
            return 1;
        }

        *headers_received = true;
        *current_pos = recv_buffer;

        if (parse_headers(current_pos, line_break, is_json_response, is_chunked) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to parse HTTP headers\n", __FILE__, __LINE__);
            return -1;
        }

        *current_pos += strlen(line_break);
    }

    // =====
    // Parse payload/chunks only after not missing any crucial data in them anymore.

    const char *received_end = recv_buffer + *received_bytes;

    *missing_data = false;

    if (*headers_received == true) {
        if (*is_json_response == false) {
            (void)fprintf(stderr, "%s:%d: Received non-JSON response\n", __FILE__, __LINE__);
            return -1;
        }

        if (*is_chunked == true) {
            if (parse_chunks(current_pos, line_break, zero_chunk, missing_data, received_end, payload) != 0) {
                (void)fprintf(stderr, "%s:%d: Failed to parse HTTP payload chunks\n", __FILE__, __LINE__);
                return -1;
            }
        }
        else {
            (void)fprintf(stderr, "%s:%d: Non-chunked responses are not supported yet\n", __FILE__, __LINE__);
            return -1;
        }

        if (*missing_data == true) {
            return 1;
        }

        *payload_received = true;
    }

    // =====
    // As per proper and secure HTTP/1.1 client implementation, make sure that the end of the received data is also properly validated.

    if (*payload_received == true) {
        if (verify_end_of_data(*current_pos, line_break, zero_chunk, missing_data, received_end) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to verify end of HTTP payload\n", __FILE__, __LINE__);
            return -1;
        }

        if (*missing_data == true) {
            return 1;
        }

        return 0;
    }

    return 1;
}

/**
 * @brief Shuts down and closes a socket.
 * @param[in] socket_ctx Socket to shut down and close.
 * @return 0 on success, -1 on failure.
 */
static int close_socket(SOCKET socket_ctx) {
    assert(socket_ctx != INVALID_SOCKET);

    // =====
    // Shutdown/disconnect and close the socket.

    int res = 0;

    if (shutdown(socket_ctx, SD_BOTH) == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: shutdown failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        res = -1;
    }

    if (closesocket(socket_ctx) == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: closesocket failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        res = -1;
    }

    return res;
}

/**
 * @brief BearSSL callback that receives raw bytes from the socket.
 * @param[in] ctx Pointer to the tcp_client_t whose socket is read.
 * @param[out] buf Buffer that receives the bytes.
 * @param[in] len Maximum number of bytes to read.
 * @return Number of bytes read, or -1 on failure or closed connection.
 */
static int tls_read(void *ctx, unsigned char *buf, size_t len) {
    // NOTE: This function is adapted from the BearSSL library's example code.

    assert(ctx != NULL);
    assert(buf != NULL);
    assert(len > 0U);
    assert(len <= (size_t)INT_MAX);

    // =====
    // Callback for BearSSL to decrypt the data and to verify its integrity.

    tcp_client_t *tls_ctx = (tcp_client_t *)ctx;

    if (tls_ctx->socket == INVALID_SOCKET) {
        (void)fprintf(stderr, "%s:%d: Invalid socket for tls_read\n", __FILE__, __LINE__);
        return -1;
    }

    int rlen = recv(tls_ctx->socket, (char *)buf, (int)len, 0);

    if (rlen == SOCKET_ERROR) {
        if (tls_ctx->is_shutting_down == false) {
            (void)fprintf(stderr, "%s:%d: tls_read/recv failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        }

        return -1;
    }
    else if (rlen == 0) {
        if (tls_ctx->is_shutting_down == false) {
            (void)fprintf(stderr, "%s:%d: tls_read/recv: connection closed by server\n", __FILE__, __LINE__);
        }

        return -1;
    }

    return rlen;
}

/**
 * @brief BearSSL callback that sends raw bytes to the socket.
 * @param[in] ctx Pointer to the tcp_client_t whose socket is written to.
 * @param[in] buf Buffer holding the bytes to send.
 * @param[in] len Number of bytes to send.
 * @return Number of bytes sent, or -1 on failure.
 */
static int tls_write(void *ctx, const unsigned char *buf, size_t len) {
    // NOTE: This function is adapted from the BearSSL library's example code.

    assert(ctx != NULL);
    assert(buf != NULL);
    assert(len > 0U);
    assert(len <= (size_t)INT_MAX);

    // =====
    // Callback for BearSSL to encrypt the data and to generate an authentication tag.

    tcp_client_t *tls_ctx = (tcp_client_t *)ctx;

    if (tls_ctx->socket == INVALID_SOCKET) {
        (void)fprintf(stderr, "%s:%d: Invalid socket for tls_write\n", __FILE__, __LINE__);
        return -1;
    }

    int wlen = send(tls_ctx->socket, (const char *)buf, (int)len, 0);

    if (wlen == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: tls_write/send failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }
    else if (wlen == 0) {
        (void)fprintf(stderr, "%s:%d: An unexpected error occurred in tls_write/send\n", __FILE__, __LINE__);
        return -1;
    }

    return wlen;
}
