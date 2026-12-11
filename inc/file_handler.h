/**
 * @file file_handler.h
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define API_KEY_SIZE 128U

/**
 * @brief Reads the API key from a file and stores it in the provided buffer.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] api_key Pointer to a char array where the API key will be stored.
 * @param[in] size Size of the api_key buffer in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int read_api_key(char *api_key, size_t size);

/**
 * @brief Cleans up the API key buffer by zeroing it out.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] api_key Pointer to a char array containing the API key.
 * @param[in] size Size of the api_key buffer in bytes.
 *
 * @return 0 on success, -1 on error.
 */
int cleanup_api_key(char *api_key, size_t size);

#endif
