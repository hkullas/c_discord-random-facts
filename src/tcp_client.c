/**
 * @file tcp_client.c
 * @brief
 */

#include "tcp_client.h"

#include <assert.h>
#include <stdio.h>

#include <winsock2.h>
#include <ws2tcpip.h>

static int initialize_winsock(void);
static int create_and_connect_to_socket(const char *hostname, const char *port);
static int get_address_list(const char *hostname, const char *port, struct addrinfo **address_list);
static int create_socket(struct addrinfo *current_addr, SOCKET *socket_ctx);
static int connect_to_server(struct addrinfo *current_addr, SOCKET *socket_ctx);

int setup_tcp_connection(const char *hostname, const char *port) {
    if (hostname == NULL || port == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for setup_tcp_connection\n", __FILE__, __LINE__);
        return -1;
    }

    if (initialize_winsock() != 0) {
        WSACleanup();
        return -1;
    }

    if (create_and_connect_to_socket(hostname, port) != 0) {
        WSACleanup();
        return -1;
    }

    return 0;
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
 * @brief Creates a socket and connects to the specified hostname and port.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] hostname The hostname to connect to.
 * @param[in] port The port to connect to.
 *
 * @return 0 on success, -1 on error.
 */
static int create_and_connect_to_socket(const char *hostname, const char *port) {
    assert(hostname != NULL);
    assert(port != NULL);

    struct addrinfo *address_list = NULL;

    if (get_address_list(hostname, port, &address_list) != 0) {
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
