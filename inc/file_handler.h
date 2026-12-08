/**
 * @file file_handler.h
 * @brief Handles reading and cleaning up the API keys from files.
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define API_KEY_SIZE 128U

/**
 * @brief Cleans up the API key by securely zeroing out the memory used to store it.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] api_key Buffer containing the API key to be cleaned up.
 * @param[in] size Size of the buffer in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int cleanup_api_key(char *api_key, size_t size);

/**
 * @brief Reads the API key from a file and stores it in the provided char array.
 *
 * If error occurs, an error message is printed to stderr.
 *
 * @param[out] api_key Pointer to a char array where the API key will be stored.
 * @param[in] size Size of the char array.
 *
 * @return 0 on success, -1 on error.
 */
int read_api_key(char *api_key, size_t size);

#endif
