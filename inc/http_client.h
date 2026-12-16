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

/**
 * @brief Composes an HTTP request asking Gemini for a fact about the subject, excluding previously used identifiers.
 * @param[in] tcp_client Client whose address and port form the request host.
 * @param[in] api_key Gemini API key.
 * @param[in] subject Subject the fact should be about.
 * @param[out] request Buffer that receives the composed HTTP request.
 * @param[out] request_size Receives the length of the composed request.
 * @param[out] identifiers Array that receives the previously used identifiers.
 * @param[in] identifiers_size Number of rows in the identifiers array.
 * @return 0 on success, -1 on failure.
 */
int compose_gemini_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size, char identifiers[][MAX_IDENTIFIER_SIZE + 2U], size_t identifiers_size);

/**
 * @brief Composes an HTTP request that posts a fact and its source to a Discord channel.
 * @param[in] tcp_client Client whose address and port form the request host.
 * @param[in] api_key Discord API key.
 * @param[in] fact Fact text to post.
 * @param[in] source Source of the fact.
 * @param[out] request Buffer that receives the composed HTTP request.
 * @param[out] request_size Receives the length of the composed request.
 * @return 0 on success, -1 on failure.
 */
int compose_discord_request(tcp_client_t *tcp_client, const char *api_key, const char *fact, const char *source, char *request, int *request_size);

/**
 * @brief Validates the HTTP headers of the received response and advances past them.
 * @param[in,out] current_pos Position in the response; advanced past the headers.
 * @param[in] line_break Line break sequence used by the headers.
 * @param[out] is_json_response Set to true if the response is JSON.
 * @param[out] is_chunked Set to true if the response uses chunked transfer encoding.
 * @return 0 on success, -1 on failure.
 */
int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked);

/**
 * @brief Decodes chunked transfer data from the response and appends it to the payload.
 * @param[in,out] current_pos Position in the response; advanced past the decoded chunks.
 * @param[in] line_break Line break sequence used by the chunks.
 * @param[in] zero_chunk Terminating zero-length chunk marker.
 * @param[out] missing_data Set to true if more data is needed before decoding can finish.
 * @param[in] received_end Pointer to the end of the received data.
 * @param[in,out] payload Buffer that receives the decoded data.
 * @return 0 on success, -1 on failure.
 */
int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload);

/**
 * @brief Checks that the received payload ends with the terminating zero-length chunk.
 * @param[in] current_pos Position in the response where the end should be.
 * @param[in] line_break Line break sequence used by the chunks.
 * @param[in] zero_chunk Terminating zero-length chunk marker.
 * @param[out] missing_data Set to true if the end has not been received yet.
 * @param[in] received_end Pointer to the end of the received data.
 * @return 0 if the end is valid or still incomplete, -1 if it is malformed.
 */
int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end);

#endif // HTTP_CLIENT_H
