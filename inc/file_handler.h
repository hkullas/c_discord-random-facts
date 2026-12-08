#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define API_KEY_SIZE 128U

/**
 * Cleans up the API key by securely zeroing out the memory used to store it. If error occurs, an error message is printed to stderr.
 * @param[out] api_key buffer containing the API key to be cleaned up
 * @param[in] size size of the buffer in bytes
 * @return 0 on success, -1 on error
 */
int cleanup_api_key(char *api_key, size_t size);

/**
 * Reads the API key from a file and stores it in the provided char array. If error occurs, an error message is printed to stderr.
 * @param[out] api_key pointer to a char array where the API key will be stored
 * @param[in] size size of the char array
 * @return 0 on success, -1 on error
 */
int read_api_key(char *api_key, size_t size);

#endif
