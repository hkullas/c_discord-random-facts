/**
 * @file http_client.h
 */

#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include "tcp_client.h"

#define MAX_PAYLOAD_SIZE 1024
#define MAX_FACT_SIZE 512
#define MAX_IDENTIFIER_SIZE 64
#define MAX_SOURCE_SIZE 256

/**
 * @brief Composes an HTTP request for the specified TCP client, API key, and subject.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] tcp_client Pointer to a tcp_client_t structure representing the TCP connection.
 * @param[in] api_key Pointer to a char array containing the API key.
 * @param[in] subject Pointer to a char array containing the subject.
 * @param[out] request Pointer to a char array where the composed HTTP request will be stored.
 * @param[in,out] request_size Pointer to an integer where the size of the composed HTTP request will be stored.
 *
 * @return 0 on success, -1 on error.
 */
int compose_http_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size);

/**
 * @brief Parses the HTTP headers from the received data.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] current_pos Pointer to a pointer to the current position in the received data buffer.
 * @param[in] line_break Pointer to a char array containing the line break sequence.
 * @param[in,out] is_json_response Pointer to a boolean indicating whether the response is in JSON format.
 * @param[in,out] is_chunked Pointer to a boolean indicating whether the response uses chunked transfer encoding.
 *
 * @return 0 on success, -1 on error.
 */
int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked);

/**
 * @brief Parses the HTTP payload from the received data.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] payload Pointer to a char array containing the HTTP payload.
 * @param[out] fact_buffer Pointer to a char array where the parsed fact will be stored.
 * @param[in] fact_buffer_size Size of the fact_buffer in bytes.
 * @param[out] identifier_buffer Pointer to a char array where the parsed identifier will be stored.
 * @param[in] identifier_buffer_size Size of the identifier_buffer in bytes.
 * @param[out] source_buffer Pointer to a char array where the parsed source will be stored.
 * @param[in] source_buffer_size Size of the source_buffer in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int parse_payload(char *payload, char *fact_buffer, int fact_buffer_size, char *identifier_buffer, int identifier_buffer_size, char *source_buffer, int source_buffer_size);

/**
 * @brief Parses the HTTP payload from the received data using chunked transfer encoding.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] current_pos Pointer to a pointer to the current position in the received data buffer.
 * @param[in] line_break Pointer to a char array containing the line break sequence.
 * @param[in] zero_chunk Pointer to a char array containing the zero chunk sequence.
 * @param[in,out] missing_data Pointer to a boolean indicating whether more data is expected.
 * @param[in] received_end Pointer to the end of the received data buffer.
 * @param[in,out] payload Pointer to a char array where the parsed payload will be stored.
 *
 * @return 0 on success, -1 on error.
 */
int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload);

/**
 * @brief Verifies the end of the HTTP payload in the received data.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] current_pos Pointer to the current position in the received data buffer.
 * @param[in] line_break Pointer to a char array containing the line break sequence.
 * @param[in] zero_chunk Pointer to a char array containing the zero chunk sequence.
 * @param[in,out] missing_data Pointer to a boolean indicating whether more data is expected.
 * @param[in] received_end Pointer to the end of the received data buffer.
 *
 * @return 0 on success, -1 on error.
 */
int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end);

#endif // HTTP_CLIENT_H
