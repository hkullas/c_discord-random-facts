/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "tcp_client.h"

/** */
int create_http_request(tcp_client_t *tcp_client, char *request, int *request_size);

#endif // HTTP_CLIENT_H
