/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "tcp_client.h"

#define MAX_REQUEST_SIZE 2048U
#define MAX_REQ_PAYLOAD_SIZE 1024U
#define MAX_USER_PROMPT_SIZE 128U
#define MAX_HOSTNAME_SIZE 64U

#define MAX_HEADERS_COUNT 64U
#define MAX_CHUNKS_COUNT 64U
#define MAX_HEADER_SIZE 256U

#define MAX_JSON_TOKENS 64U
#define MAX_TOKEN_SIZE 1024U
#define MAX_FACT_SIZE 512U
#define MAX_IDENTIFIER_SIZE 128U
#define MAX_SOURCE_SIZE 128U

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
