#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define API_KEY_SIZE 128U

/**
 * Reads the API key from a file and stores it in the provided char array.
 * @param[out] char *api_key: pointer to a char array where the API key will be stored
 * @param[in] size_t size: size of the char array
 * @return: 0 on success, -1 on error
 */
int read_api_key(char *api_key, size_t size);

#endif
