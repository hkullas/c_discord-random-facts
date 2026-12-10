/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "tcp_client.h"

/**
 * @brief Creates an HTTP request for the specified TCP client.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[in] api_key Pointer to a char array containing the API key.
 * @param[in] subject Pointer to a char array containing the subject.
 * @param[out] request Pointer to a char array where the HTTP request will be stored.
 * @param[in,out] request_size Pointer to an integer where the size of the HTTP request will be stored.
 *
 * @return 0 on success, -1 on error.
 */
int create_http_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size);

#endif // HTTP_CLIENT_H
