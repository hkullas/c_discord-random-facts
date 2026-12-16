/**
 * @file json_handler.c
 */

/* ===== INCLUDES ================================================== */

#include "json_handler.h"

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include <jsmn.h>

/* ===== PRIVATE PROTOTYPES ================================================== */

static int jsoneq(const char *json, jsmntok_t *tok, const char *s);

/* ===== PUBLIC FUNCTIONS ================================================== */

int parse_payload(char *json, char *fact_buffer, char *identifier_buffer, char *source_buffer) {
    // TODO: A more sophisticated algorithm could be used here to make it generally more adoptable and useful.

    if (json == NULL || fact_buffer == NULL || identifier_buffer == NULL || source_buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_payload\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Setup to extract certain values from a JSON payload.

    static const int runs = 2;
    char text[MAX_TOKEN_SIZE] = {0};
    bool fact_found = false;

    jsmn_parser parser;
    jsmntok_t tokens[MAX_JSON_TOKENS] = {0};

    // =====
    // First run is to get the 'text' which contains JSON string.
    // Second run is to extract the fact, identifier and source values from the JSON string.

    for (int i = 0; i < runs; i++) {
        jsmn_init(&parser);

        int tok = jsmn_parse(&parser, json, strlen(json), tokens, MAX_JSON_TOKENS);

        // =====
        // Validate that initialization and parsing is ok.

        if (tok < 0) {
            (void)fprintf(stderr, "%s:%d: Expected token capacity (%d) reached in json:\n%s\n", __FILE__, __LINE__, (int)MAX_JSON_TOKENS, json);
            return -1;
        }
        else if (tok == 0) {
            (void)fprintf(stderr, "%s:%d: No tokens found in json:\n%s\n", __FILE__, __LINE__, json);
            return -1;
        }
        else if (tokens[0].type != JSMN_OBJECT) {
            (void)fprintf(stderr, "%s:%d: Expected JSON object at root of json:\n%s\n", __FILE__, __LINE__, json);
            return -1;
        }

        // =====
        // Loop the key-value pairs and find the match to extract the value(s).

        for (int j = 1; j < tok - 1; j++) {
            int token_size = tokens[j + 1].end - tokens[j + 1].start;
            char *token_str = json + tokens[j + 1].start;

            int res = 0;
            int max_res_size = MAX_TOKEN_SIZE;

            if (token_size <= 0) {
                (void)fprintf(stderr, "%s:%d: Invalid token in JSON json:\n%s\n", __FILE__, __LINE__, json);
                continue;
            }
            else if (fact_found == false && jsoneq(json, &tokens[j], "text") == 0) {
                if (token_size >= (int)MAX_TOKEN_SIZE) {
                    (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_TOKEN_SIZE - 1), json);
                    return -1;
                }

                res = snprintf(text, MAX_TOKEN_SIZE, "%.*s", token_size, token_str);
                max_res_size = (int)MAX_TOKEN_SIZE;
            }
            else if (jsoneq(json, &tokens[j], "fact") == 0) {
                if (token_size >= (int)MAX_FACT_SIZE) {
                    (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_FACT_SIZE - 1), json);
                    return -1;
                }

                res = snprintf(fact_buffer, MAX_FACT_SIZE, "%.*s", token_size, token_str);
                max_res_size = (int)MAX_FACT_SIZE;
            }
            else if (jsoneq(json, &tokens[j], "identifier") == 0) {
                if (token_size >= (int)MAX_IDENTIFIER_SIZE) {
                    (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_IDENTIFIER_SIZE - 1), json);
                    return -1;
                }

                res = snprintf(identifier_buffer, MAX_IDENTIFIER_SIZE, "%.*s", token_size, token_str);
                max_res_size = (int)MAX_IDENTIFIER_SIZE;
            }
            else if (jsoneq(json, &tokens[j], "source") == 0) {
                if (token_size >= (int)MAX_SOURCE_SIZE) {
                    (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_SOURCE_SIZE - 1), json);
                    return -1;
                }

                res = snprintf(source_buffer, MAX_SOURCE_SIZE, "%.*s", token_size, token_str);
                max_res_size = (int)MAX_SOURCE_SIZE;
            }

            if (res < 0 || res >= max_res_size) {
                (void)fprintf(stderr, "%s:%d: Failed to copy value from json:\n%s\n", __FILE__, __LINE__, json);
                return -1;
            }
            else if (fact_found == false && text[0] != '\0') {
                break;
            }
        }

        if (fact_found == true) {
            break;
        }

        int current_char = 0;

        // =====
        // Decode the "text" value to get rid of quotation marks and escaped newlines before passing it to jsmn parser.

        while (text[current_char] != '\0' && current_char < (int)(sizeof(text) - 1)) {
            if (text[current_char] == '\\' && text[current_char + 1] == '"') {
                memmove(&text[current_char], &text[current_char + 1], strlen(&text[current_char + 1]) + 1);
            }
            else if (text[current_char] == '\\' && text[current_char + 1] == 'n') {
                memmove(&text[current_char], &text[current_char + 2], strlen(&text[current_char + 2]) + 1);
            }

            current_char++;
        }

        text[current_char] = '\0';
        fact_found = true;
        json = text;
    }

    // =====
    // Validate that all the required information was successfully found and extracted.

    if (fact_buffer[0] == '\0' || identifier_buffer[0] == '\0' || source_buffer[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: Missing required fields in json:\n%s\n", __FILE__, __LINE__, json);
        return -1;
    }

    return 0;
}

/* ===== PRIVATE FUNCTIONS ================================================== */

/**
 * @brief Compares a JSON token's text with a string for equality.
 * @param[in] json JSON text the token refers to.
 * @param[in] tok Token to compare.
 * @param[in] s Null-terminated string to compare against.
 * @return 0 if the token is a string equal to s, -1 otherwise.
 */
static int jsoneq(const char *json, jsmntok_t *tok, const char *s) {
    // NOTE: This function is adapted from the jsmn library's example code.

    assert(json != NULL);
    assert(tok != NULL);
    assert(s != NULL);

    // =====
    // Try to match the current token to the key.

    if (tok->type == JSMN_STRING && (int)strlen(s) == (tok->end - tok->start) && strncmp(json + tok->start, s, (size_t)(tok->end - tok->start)) == 0) {
        return 0;
    }

    return -1;
}
