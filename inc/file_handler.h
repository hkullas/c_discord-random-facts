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
 * @brief Reads an API key from a file into a buffer, stopping at the first whitespace.
 * @param[in] api_key_file Path to the file containing the API key.
 * @param[out] api_key Buffer that receives the null-terminated API key.
 * @param[in] size Size of the api_key buffer in bytes.
 * @return 0 on success, -1 on failure.
 */
int read_api_key(const char *api_key_file, char *api_key, size_t size);

/**
 * @brief Securely erases the contents of an API key buffer.
 * @param[out] api_key Buffer whose contents are overwritten with zeros.
 * @param[in] size Size of the api_key buffer in bytes.
 * @return 0 on success, -1 on failure.
 */
int cleanup_api_key(char *api_key, size_t size);

/**
 * @brief Loads previously used fact identifiers from the identifiers file, creating the file if missing.
 * @param[out] identifiers Array that receives the identifiers, one per row.
 * @param[in] identifiers_size Number of rows in the identifiers array.
 * @return 0 on success, -1 on failure.
 */
int get_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size);

/**
 * @brief Saves the identifiers plus the new one to the identifiers file, dropping the oldest when full.
 * @param[in] identifiers Array of previously used identifiers, one per row.
 * @param[in] identifiers_size Number of rows in the identifiers array.
 * @param[in] identifier_buffer New identifier to add to the file.
 * @return 0 on success, -1 on failure.
 */
int write_fact_identifiers(char identifiers[][MAX_IDENTIFIER_SIZE + 2], size_t identifiers_size, char *identifier_buffer);

#endif
