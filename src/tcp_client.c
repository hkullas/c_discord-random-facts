/**
 * @file tcp_client.c
 */

#include "tcp_client.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include <string.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include "http_client.h"

static int initialize_winsock(void);
static int create_and_connect_to_socket(struct tcp_client *tcp_client);
static int get_address_list(const char *address, const char *port, struct addrinfo **address_list);
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int set_socket_options(struct tcp_client *tcp_client);

static int send_message(struct tcp_client *tcp_client, const char *request, int request_size);

static int close_socket(SOCKET socket_ctx);

int setup_tcp_connection(struct tcp_client *tcp_client) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for setup_tcp_connection\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->is_connected == true) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is already connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    // SEEK: Does WSA need to be initialized only once per application,
    // even if there were multiple TCP clients?

    if (initialize_winsock() != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to initialize Winsock\n", __FILE__, __LINE__);
        return -1;
    }

    tcp_client->address = tcp_client->address != NULL ? tcp_client->address : DEFAULT_ADDRESS;
    tcp_client->port = tcp_client->port != NULL ? tcp_client->port : DEFAULT_PORT;
    tcp_client->socket = INVALID_SOCKET;

    if (create_and_connect_to_socket(tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create and/or connect to socket\n", __FILE__, __LINE__);
        return -1;
    }

    if (set_socket_options(tcp_client) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to set socket options\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int prepare_and_send_message(struct tcp_client *tcp_client, const char *api_key, const char *subject) {
    if (tcp_client == NULL || api_key == NULL || subject == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for prepare_and_send_message\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    int request_size = MAX_SEND_BUFFER_SIZE;
    char request[request_size];

    if (compose_http_request(tcp_client, api_key, subject, request, &request_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create HTTP request\n", __FILE__, __LINE__);
        return -1;
    }

    if (send_message(tcp_client, request, request_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to send message\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int receive_data(struct tcp_client *tcp_client, char *fact_buffer, int fact_buffer_size, char *identifier_buffer, int identifier_buffer_size, char *source_buffer, int source_buffer_size) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for receive_data\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->address);
        return -1;
    }

    char recv_buffer[MAX_RECV_BUFFER_SIZE];
    int recv_buffer_size = (int)sizeof(recv_buffer);

    int received_bytes = 0;

    bool headers_received = false;
    bool payload_received = false;
    bool is_json_response = false;
    bool is_chunked = false;
    bool missing_data = false;

    char *current_pos = NULL;

    char separator[] = "\r\n\r\n";
    char line_break[] = "\r\n";
    char zero_chunk[] = "0\r\n";

    char payload[MAX_PAYLOAD_SIZE] = {0};

    while (received_bytes < recv_buffer_size) {
        int res = recv(tcp_client->socket, (recv_buffer + received_bytes), (recv_buffer_size - received_bytes - 1), 0);

        if (res > 0) {
            received_bytes += res;
            recv_buffer[received_bytes] = '\0';

            if (headers_received == false) {
                char *headers_end = strstr(recv_buffer, separator);

                if (headers_end != NULL) {
                    headers_received = true;
                    current_pos = recv_buffer;

                    if (parse_headers(&current_pos, line_break, &is_json_response, &is_chunked) != 0) {
                        (void)fprintf(stderr, "%s:%d: Failed to parse HTTP headers\n", __FILE__, __LINE__);
                        return -1;
                    }

                    current_pos += strlen(line_break);
                }
            }

            const char *received_end = recv_buffer + received_bytes;

            missing_data = false;

            if (headers_received == true) {
                if (is_json_response == false) {
                    (void)fprintf(stderr, "%s:%d: Received non-JSON response\n", __FILE__, __LINE__);
                    return -1;
                }

                if (is_chunked == true) {
                    if (parse_chunks(&current_pos, line_break, zero_chunk, &missing_data, received_end, payload) != 0) {
                        (void)fprintf(stderr, "%s:%d: Failed to parse HTTP payload chunks\n", __FILE__, __LINE__);
                        return -1;
                    }
                }
                else {
                    (void)fprintf(stderr, "%s:%d: Non-chunked responses are not supported yet\n", __FILE__, __LINE__);
                    return -1;
                }

                if (missing_data == true) {
                    continue;
                }

                payload_received = true;
            }

            if (payload_received == true) {
                if (verify_end_of_data(current_pos, line_break, zero_chunk, &missing_data, received_end) != 0) {
                    (void)fprintf(stderr, "%s:%d: Failed to verify end of HTTP payload\n", __FILE__, __LINE__);
                    return -1;
                }

                if (missing_data == true) {
                    continue;
                }

                break;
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

    if (parse_payload(payload, fact_buffer, fact_buffer_size, identifier_buffer, identifier_buffer_size, source_buffer, source_buffer_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to parse HTTP payload\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int cleanup_tcp_client(struct tcp_client *tcp_client) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for cleanup_tcp_client\n", __FILE__, __LINE__);
        return -1;
    }

    int res = 0;

    if (tcp_client->is_connected == true && tcp_client->socket != INVALID_SOCKET) {
        if (close_socket(tcp_client->socket) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to close socket for TCP client (%s)\n", __FILE__, __LINE__, tcp_client->address);
            res = -1;
        }
    }

    tcp_client->socket = INVALID_SOCKET;
    tcp_client->is_connected = false;

    return res;
}

/**
 * @brief Initializes Winsock for the application.
 * If error occurs, an error message is printed to stderr.
 *
 * @return 0 on success, -1 on error.
 */
static int initialize_winsock(void) {
    WSADATA wsaData;
    int res = WSAStartup(MAKEWORD(2, 2), &wsaData);

    if (res != 0) {
        (void)fprintf(stderr, "%s:%d: WSAStartup failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    return 0;
}

/**
 * @brief Creates a socket and connects to the server for the specified TCP client.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 *
 * @return 0 on success, -1 on error.
 */
static int create_and_connect_to_socket(struct tcp_client *tcp_client) {
    assert(tcp_client->address != NULL);
    assert(tcp_client->port != NULL);
    assert(tcp_client->socket == INVALID_SOCKET);
    assert(tcp_client->is_connected == false);

    struct addrinfo *address_list = NULL;

    if (get_address_list(tcp_client->address, tcp_client->port, &address_list) != 0) {
        freeaddrinfo(address_list);
        return -1;
    }

    struct addrinfo *current_addr = address_list;
    SOCKET socket_ctx = INVALID_SOCKET;

    if (create_socket(current_addr, &socket_ctx) != 0) {
        freeaddrinfo(address_list);
        return -1;
    }

    if (connect_to_server(current_addr, &socket_ctx) != 0) {
        (void)closesocket(socket_ctx);
        socket_ctx = INVALID_SOCKET;
        freeaddrinfo(address_list);
        return -1;
    }

    freeaddrinfo(address_list);

    tcp_client->socket = socket_ctx;
    tcp_client->is_connected = true;

    assert(tcp_client->address != NULL);
    assert(tcp_client->port != NULL);

    return 0;
}

/**
 * @brief Retrieves the address list for the specified address and port.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] address Pointer to a char array containing the address.
 * @param[in] port Pointer to a char array containing the port.
 * @param[out] address_list Pointer to a pointer to a struct addrinfo where the address list will be stored.
 *
 * @return 0 on success, -1 on error.
 */
static int get_address_list(const char *address, const char *port, struct addrinfo **address_list) {
    assert(address != NULL);
    assert(port != NULL);
    assert(*address_list == NULL);

    struct addrinfo options;

    ZeroMemory(&options, sizeof(options));

    options.ai_family = AF_UNSPEC;
    options.ai_socktype = SOCK_STREAM;
    options.ai_protocol = IPPROTO_TCP;

    int res = getaddrinfo(address, port, &options, address_list);

    if (res != 0) {
        (void)fprintf(stderr, "%s:%d: getaddrinfo failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    assert(*address_list != NULL);

    return 0;
}

/**
 * @brief Creates a socket for the specified address information.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] current_addr Pointer to a struct addrinfo containing the address information.
 * @param[in,out] socket_ctx Pointer to a SOCKET that will be used to create the socket.
 *
 * @return 0 on success, -1 on error.
 */
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx) {
    assert(current_addr != NULL);
    assert(*socket_ctx == INVALID_SOCKET);

    *socket_ctx = socket(current_addr->ai_family, current_addr->ai_socktype, current_addr->ai_protocol);

    if (*socket_ctx == INVALID_SOCKET) {
        (void)fprintf(stderr, "%s:%d: Error at socket(): %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    assert(*socket_ctx != INVALID_SOCKET);

    return 0;
}

/**
 * @brief Connects to the server using the specified socket and address information.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] current_addr Pointer to a struct addrinfo containing the address information.
 * @param[in] socket_ctx Pointer to a SOCKET that will be used to connect to the server.
 *
 * @return 0 on success, -1 on error.
 */
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx) {
    assert(current_addr != NULL);
    assert(*socket_ctx != INVALID_SOCKET);

    int res = connect(*socket_ctx, current_addr->ai_addr, (int)current_addr->ai_addrlen);

    if (res == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: Unable to connect to server: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    // TODO: Instead of trying only the first address, iterate through the list of addresses until a successful connection is made.

    assert(*socket_ctx != INVALID_SOCKET);

    return 0;
}

/**
 * @brief Sets socket options for the specified TCP client.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 *
 * @return 0 on success, -1 on error.
 */
static int set_socket_options(struct tcp_client *tcp_client) {
    assert(tcp_client != NULL);
    assert(tcp_client->socket != INVALID_SOCKET);

    int timeout = 5000;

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
 * @brief Sends a message over the TCP connection for the specified TCP client.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[in] request Pointer to a char array containing the message to be sent.
 * @param[in] request_size Size of the message to be sent in bytes.
 *
 * @return 0 on success, -1 on error.
 */
static int send_message(struct tcp_client *tcp_client, const char *request, int request_size) {
    assert(tcp_client != NULL);
    assert(request != NULL);
    assert(request_size >= MIN_RECV_BUFFER_SIZE && request_size <= MAX_SEND_BUFFER_SIZE);

    int res = 0;
    int sent_bytes = 0;

    while (sent_bytes < request_size) {
        res = send(tcp_client->socket, (request + sent_bytes), (request_size - sent_bytes), 0);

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

    if (sent_bytes != request_size) {
        (void)fprintf(stderr, "%s:%d: Sent bytes (%d) does not match request size (%d)\n", __FILE__, __LINE__, sent_bytes, request_size);
        return -1;
    }

    return 0;
}

/**
 * @brief Closes the specified socket.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] socket_ctx The socket to be closed.
 *
 * @return 0 on success, -1 on error.
 */
static int close_socket(SOCKET socket_ctx) {
    assert(socket_ctx != INVALID_SOCKET);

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
