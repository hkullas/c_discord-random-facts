/**
 * @file tcp_client.h
 */

#ifndef TCP_CLIENT_H
#define TCP_CLIENT_H

#define DEFAULT_ADDRESS "127.0.0.1"
#define DEFAULT_PORT "8000"

#define MAX_RECEIVE_SIZE 2048U
#define MAX_RECV_PAYLOAD_SIZE 1024U

#include <stdbool.h>

#include <winsock2.h>

/** */
typedef struct tcp_client {
    const char *address;
    const char *port;
    SOCKET socket;
    bool is_connected;
} tcp_client_t;

/** */
int setup_tcp_connection(struct tcp_client *tcp_client);

/** */
int prepare_and_send_message(struct tcp_client *tcp_client, const char *api_key, const char *subject);

/** */
int receive_data(struct tcp_client *tcp_client, char *fact_buffer, char *identifier_buffer, char *source_buffer);

/** */
int cleanup_tcp_client(struct tcp_client *tcp_client);

#endif
