/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "tcp_client.h"

/** */
int compose_http_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size);

/** */
int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked);

/** */
int parse_payload(char *payload, char *fact_buffer, char *identifier_buffer, char *source_buffer);

/** */
int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload);

/** */
int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end);

#endif // HTTP_CLIENT_H
