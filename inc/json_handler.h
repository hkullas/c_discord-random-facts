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

/** */
int parse_payload(char *json, char *fact_buffer, char *identifier_buffer, char *source_buffer);

#endif // JSON_HANDLER_H
