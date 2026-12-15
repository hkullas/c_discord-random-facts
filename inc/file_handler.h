/**
 * @file file_handler.h
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#include "json_handler.h"

#define D_TOKEN_FILE ".secrets/d_token.txt"
#define G_API_KEY_FILE ".secrets/g_api_key.txt"
#define API_KEY_SIZE 128U

#define TEMP_IDENTIFIERS_FILE ".secrets/.temp_identifiers.txt"
#define IDENTIFIERS_FILE ".secrets/identifiers.txt"
#define MAX_IDENTIFIERS 10U

/** */
int read_api_key(char *api_key, size_t size);

/** */
int cleanup_api_key(char *api_key, size_t size);

/** */
int get_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size);

/** */
int write_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size, char *identifier_buffer);

#endif
