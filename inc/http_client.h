/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

/* ===== INCLUDES ================================================== */

#include <stddef.h>

#include "json_handler.h"
#include "tcp_client.h"

/* ===== MACROS ================================================== */

#define MAX_REQUEST_SIZE 4096U
#define MAX_REQ_PAYLOAD_SIZE 2048U
#define MAX_SYSTEM_PROMPT_SIZE 2048U
#define MAX_USER_PROMPT_SIZE 256U
#define MAX_HOSTNAME_SIZE 128U
#define MAX_SUBJECT_SIZE 64U

#define MAX_HEADERS_COUNT 64U
#define MAX_CHUNKS_COUNT 64U
#define MAX_HEADER_SIZE 256U

/* PUBLIC PROTOTYPES ================================================== */

/** */
int compose_gemini_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size, char identifiers[][MAX_IDENTIFIER_SIZE + 2U], size_t identifiers_size);

/** */
int compose_discord_request(tcp_client_t *tcp_client, const char *api_key, const char *fact, const char *source, char *request, int *request_size);

/** */
int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked);

/** */
int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload);

/** */
int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end);

#endif // HTTP_CLIENT_H
