/**
 * @file json_handler.h
 */

#ifndef JSON_HANDLER_H
#define JSON_HANDLER_H

/* ===== MACROS ================================================== */

#define MAX_JSON_TOKENS 64U
#define MAX_TOKEN_SIZE 2048U
#define MAX_FACT_SIZE 1024U
#define MAX_IDENTIFIER_SIZE 128U
#define MAX_SOURCE_SIZE 128U

/* ===== PUBLIC PROTOTYPES ================================================== */

/**
 * @brief Extracts the fact, identifier and source values from a JSON payload's text field.
 * @param[in] json Null-terminated JSON payload to parse.
 * @param[out] fact_buffer Buffer that receives the fact.
 * @param[out] identifier_buffer Buffer that receives the identifier.
 * @param[out] source_buffer Buffer that receives the source.
 * @return 0 on success, -1 on failure.
 */
int parse_payload(char *json, char *fact_buffer, char *identifier_buffer, char *source_buffer);

#endif // JSON_HANDLER_H
