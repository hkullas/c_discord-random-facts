/**
 * @file tcp_client.c
 * @brief TCP client functionality.
 */

#include "tcp_client.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include <winsock2.h>
#include <ws2tcpip.h>

static int initialize_winsock(void);
static int create_and_connect_to_socket(struct tcp_client *tcp_client);
static int get_address_list(const char *hostname, const char *port, struct addrinfo **address_list);
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int set_socket_options(struct tcp_client *tcp_client);
static int close_socket(SOCKET socket_ctx);

int setup_tcp_connection(struct tcp_client *tcp_client) {
    if (tcp_client == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for setup_tcp_connection\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->is_connected == true) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is already connected\n", __FILE__, __LINE__, tcp_client->hostname);
        return -1;
    }

    // TODO: Does WSA need to be initialized only once per application?

    if (initialize_winsock() != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to initialize Winsock\n", __FILE__, __LINE__);
        return -1;
    }

    tcp_client->hostname = tcp_client->hostname != NULL ? tcp_client->hostname : DEFAULT_HOSTNAME;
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

int send_message(struct tcp_client *tcp_client, const char *message, int message_size) {
    if (tcp_client == NULL || message == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for send_message\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->hostname);
        return -1;
    }
    else if (message_size <= 0 || message_size > MAX_SEND_BUFFER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Invalid message length for send_message\n", __FILE__, __LINE__);
        return -1;
    }

    if (send(tcp_client->socket, message, message_size, 0) == SOCKET_ERROR) {
        (void)fprintf(stderr, "%s:%d: send failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    return 0;
}

int receive_data(struct tcp_client *tcp_client, char *buffer, int buffer_size) {
    if (tcp_client == NULL || buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for receive_data\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tcp_client->socket == INVALID_SOCKET || tcp_client->is_connected == false) {
        (void)fprintf(stderr, "%s:%d: TCP client (%s) is not connected\n", __FILE__, __LINE__, tcp_client->hostname);
        return -1;
    }
    else if (buffer_size <= 0 || buffer_size > MAX_RECV_BUFFER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Invalid buffer size for receive_data\n", __FILE__, __LINE__);
        return -1;
    }

    // TODO: Implement a proper loop to handle cases where
    //   1) the message is split across multiple chunks; or
    //   2) multiple messages are received in a single chunk.

    int res = 0;

    do {
        res = recv(tcp_client->socket, buffer, buffer_size - 1, 0);

        if (res > 0) {
            buffer[res] = '\0';
            return 0;
        }
        else if (res == 0) {
            (void)fprintf(stderr, "%s:%d: Connection closed by server\n", __FILE__, __LINE__);
            return -1;
        }
        else {
            (void)fprintf(stderr, "%s:%d: recv failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
            return -1;
        }
    }
    while (res > 0);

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
            (void)fprintf(stderr, "%s:%d: Failed to close socket for TCP client (%s)\n", __FILE__, __LINE__, tcp_client->hostname);
            res = -1;
        }
    }

    tcp_client->socket = INVALID_SOCKET;
    tcp_client->is_connected = false;

    return res;
}

/**
 * @brief Initializes Winsock for use in the application.
 *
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
 * @brief Creates and connects a socket for the specified TCP client.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure containing the hostname and port.
 *
 * @return 0 on success, -1 on error.
 */
static int create_and_connect_to_socket(struct tcp_client *tcp_client) {
    assert(tcp_client->hostname != NULL);
    assert(tcp_client->port != NULL);
    assert(tcp_client->socket == INVALID_SOCKET);
    assert(tcp_client->is_connected == false);

    struct addrinfo *address_list = NULL;

    if (get_address_list(tcp_client->hostname, tcp_client->port, &address_list) != 0) {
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

    return 0;
}

/**
 * @brief Retrieves the address list for the specified hostname and port.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] hostname The hostname to resolve.
 * @param[in] port The port to resolve.
 * @param[out] address_list Pointer to a struct addrinfo where the address list will be stored.
 *
 * @return 0 on success, -1 on error.
 */
static int get_address_list(const char *hostname, const char *port, struct addrinfo **address_list) {
    assert(hostname != NULL);
    assert(port != NULL);
    assert(*address_list == NULL);

    struct addrinfo options;

    ZeroMemory(&options, sizeof(options));

    options.ai_family = AF_UNSPEC;
    options.ai_socktype = SOCK_STREAM;
    options.ai_protocol = IPPROTO_TCP;

    int res = getaddrinfo(hostname, port, &options, address_list);

    if (res != 0) {
        (void)fprintf(stderr, "%s:%d: getaddrinfo failed: %d\n", __FILE__, __LINE__, WSAGetLastError());
        return -1;
    }

    return 0;
}

/**
 * @brief Creates a socket using the specified address information.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] current_addr Pointer to a struct addrinfo containing the address information.
 * @param[out] socket_ctx Pointer to a SOCKET where the created socket will be stored.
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

    return 0;
}

/**
 * @brief Connects to the server using the specified address information and socket.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] current_addr Pointer to a struct addrinfo containing the address information.
 * @param[in,out] socket_ctx Pointer to a SOCKET that will be used to connect to the server.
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

    return 0;
}

/**
 * @brief Sets socket options for the specified TCP client.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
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
 * @brief Closes the specified socket and cleans up resources.
 *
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
