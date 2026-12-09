/**
 * @file tcp_client.h
 * @brief
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define DEFAULT_HOSTNAME "127.0.0.1"
#define DEFAULT_PORT "8000"

#include <stdbool.h>

#include <winsock2.h>

/**
 * @brief Structure representing a TCP socket connection.
 */
typedef struct tcp_client {
    const char *hostname; /**< Hostname (IP address) of the server */
    const char *port; /**< Port number of the server */
    SOCKET socket; /**< Socket descriptor */
    bool is_connected; /**< Flag indicating whether the socket is connected */
} tcp_client_t;

/**
 * @brief Sets up a TCP connection to the specified hostname and port.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure containing the hostname and port.
 *
 * @return 0 on success, -1 on error.
 */
int setup_tcp_connection(struct tcp_client *tcp_client);

/**
 * @brief Sends a message over the TCP connection.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[in] message Pointer to the message to be sent.
 * @param[in] message_length Length of the message in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int send_message(struct tcp_client *tcp_client, const char *message, int message_length);

/**
 * @brief Cleans up the TCP client by closing the socket and resetting its state.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 *
 * @return 0 on success, -1 on error.
 */
int cleanup_tcp_client(struct tcp_client *tcp_client);

#endif
