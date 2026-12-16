/**
 * @file file_handler.h
 */

#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

/* ===== INCLUDES ================================================== */

#include <stddef.h>

#include "json_handler.h"

/* ===== MACROS ================================================== */

#define G_API_KEY_FILE ".secrets/g_api_key.txt"
#define D_API_KEY_FILE ".secrets/d_api_key.txt"
#define API_KEY_SIZE 128U

#define TEMP_IDENTIFIERS_FILE ".secrets/.temp_identifiers.txt"
#define IDENTIFIERS_FILE ".secrets/identifiers.txt"
#define MAX_IDENTIFIERS 10U

/* ===== PUBLIC PROTOTYPES ================================================== */

/**
 * @brief Reads an API key from a specified file into a provided buffer.
 * @param[in] api_key_file The path to the file containing the API key.
 * @param[out] api_key The buffer where the API key will be stored.
 * @param[in] size The size of the api_key buffer.
 * @return 0 on success, -1 on failure.
 */
int read_api_key(const char *api_key_file, char *api_key, size_t size);

/**
 * @brief Cleans up an API key buffer by securely erasing its contents.
 * @param[out] api_key The buffer containing the API key to be cleaned up.
 * @param[in] size The size of the api_key buffer.
 * @return 0 on success, -1 on failure.
 */
int cleanup_api_key(char *api_key, size_t size);

/**
 * @brief Retrieves fact identifiers from a specified file into a provided buffer.
 * @param[out] identifiers A 2D array where the fact identifiers will be stored.
 * @param[in] identifiers_size The number of identifiers to retrieve.
 * @return 0 on success, -1 on failure.
 */
int get_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size);

/**
 * @brief Writes fact identifiers to a specified file from a provided buffer.
 * @param[in] identifiers A 2D array containing the fact identifiers to be written.
 * @param[in] identifiers_size The number of identifiers to write.
 * @param[in] identifier_buffer A buffer containing the identifier to be added.
 * @return 0 on success, -1 on failure.
 */
int write_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size, char *identifier_buffer);

#endif
