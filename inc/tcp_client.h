/**
 * @file tcp_client.h
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define DEFAULT_ADDRESS "127.0.0.1"
#define DEFAULT_PORT "8000"

#define MAX_SEND_BUFFER_SIZE 2048
#define MIN_SEND_BUFFER_SIZE 16
#define MAX_RECV_BUFFER_SIZE 2048
#define MIN_RECV_BUFFER_SIZE 16

#include <stdbool.h>

#include <winsock2.h>

/**
 * @brief Structure representing a TCP socket connection.
 */
typedef struct tcp_client {
    const char *address; /**< Address of the server */
    const char *port; /**< Port number of the server */
    SOCKET socket; /**< Socket descriptor */
    bool is_connected; /**< Flag indicating whether the socket is connected */
} tcp_client_t;

/**
 * @brief Sets up a TCP connection to the specified address and port.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure containing the address and port.
 *
 * @return 0 on success, -1 on error.
 */
int setup_tcp_connection(struct tcp_client *tcp_client);

/**
 * @brief Sends a message over the TCP connection.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[in] api_key Pointer to a char array containing the API key.
 * @param[in] subject Pointer to a char array containing the subject.
 *
 * @return 0 on success, -1 on error.
 */
int prepare_and_send_message(struct tcp_client *tcp_client, const char *api_key, const char *subject);

/**
 * @brief Receives data from the TCP connection.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[out] recv_buffer Pointer to a buffer where the received data will be stored.
 * @param[in] recv_buffer_size Size of the buffer in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int receive_data(struct tcp_client *tcp_client, char *recv_buffer, int recv_buffer_size);

/**
 * @brief Cleans up the TCP client by closing the socket and resetting its state.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 *
 * @return 0 on success, -1 on error.
 */
int cleanup_tcp_client(struct tcp_client *tcp_client);

#endif
