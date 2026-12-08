/**
 * @file tcp_client.h
 * @brief
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define DEFAULT_HOSTNAME "127.0.0.1"
#define DEFAULT_PORT "8000"

/**
 * @brief Sets up a TCP connection to the specified hostname and port.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] hostname The hostname to connect to.
 * @param[in] port The port to connect to.
 *
 * @return 0 on success, -1 on error.
 */
int setup_tcp_connection(const char *hostname, const char *port);

#endif
