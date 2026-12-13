/**
 * @file api_key_handler.h
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define API_KEY_FILE ".secrets/api_key.txt"
#define API_KEY_SIZE 128U

/** */
int read_api_key(char *api_key, size_t size);

/** */
int cleanup_api_key(char *api_key, size_t size);

#endif
