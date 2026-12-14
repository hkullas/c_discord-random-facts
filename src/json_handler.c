/**
 * @file json_handler.c
 */

#include "json_handler.h"

#include <stdio.h>
#include <string.h>

#include <jsmn.h>

static int jsoneq(const char *json, jsmntok_t *tok, const char *s);

int parse_payload(char *payload, char *fact_buffer, char *identifier_buffer, char *source_buffer) {
    if (payload == NULL || fact_buffer == NULL || identifier_buffer == NULL || source_buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_payload\n", __FILE__, __LINE__);
        return -1;
    }

    char text[MAX_TOKEN_SIZE] = {0};

    jsmn_parser parser;
    jsmntok_t tokens[MAX_JSON_TOKENS] = {0};

    jsmn_init(&parser);

    int tok = jsmn_parse(&parser, payload, strlen(payload), tokens, MAX_JSON_TOKENS);

    if (tok < 0) {
        (void)fprintf(stderr, "%s:%d: Expected token capacity (%d) reached in JSON payload:\n%s\n", __FILE__, __LINE__, (int)MAX_JSON_TOKENS, payload);
        return -1;
    }
    else if (tok == 0) {
        (void)fprintf(stderr, "%s:%d: No tokens found in JSON payload:\n%s\n", __FILE__, __LINE__, payload);
        return -1;
    }
    else if (tokens[0].type != JSMN_OBJECT) {
        (void)fprintf(stderr, "%s:%d: Expected JSON object at root of payload:\n%s\n", __FILE__, __LINE__, payload);
        return -1;
    }

    for (int i = 1; i < tok - 1; i++) {
        int token_size = tokens[i + 1].end - tokens[i + 1].start;
        char *token_str = payload + tokens[i + 1].start;

        int res = 0;

        if (token_size <= 0) {
            (void)fprintf(stderr, "%s:%d: Invalid token in JSON payload:\n%s\n", __FILE__, __LINE__, payload);
            continue;
        }

        if (jsoneq(payload, &tokens[i], "text") == 0) {
            if (token_size >= (int)MAX_TOKEN_SIZE) {
                (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_TOKEN_SIZE - 1), payload);
                return -1;
            }

            res = snprintf(text, MAX_TOKEN_SIZE, "%.*s", token_size, token_str);
        }

        if (res < 0 || res >= (int)MAX_TOKEN_SIZE) {
            (void)fprintf(stderr, "%s:%d: Failed to copy value from JSON payload:\n%s\n", __FILE__, __LINE__, payload);
            return -1;
        }

        if (text[0] != '\0') {
            break;
        }
    }

    int current_char = 0;

    while (text[current_char] != '\0' && current_char < (int)(sizeof(text) - 1)) {
        if (text[current_char] == '\\' && text[current_char + 1] == '"') {
            if (memmove(&text[current_char], &text[current_char + 1], strlen(&text[current_char + 1]) + 1) == NULL) {
                (void)fprintf(stderr, "%s:%d: Failed to decode text JSON string\n", __FILE__, __LINE__);
                return -1;
            }
        }
        else if (text[current_char] == '\\' && text[current_char + 1] == 'n') {
            if (memmove(&text[current_char], &text[current_char + 2], strlen(&text[current_char + 2]) + 1) == NULL) {
                (void)fprintf(stderr, "%s:%d: Failed to decode text JSON string\n", __FILE__, __LINE__);
                return -1;
            }
        }

        current_char++;
    }

    text[current_char] = '\0';

    // TODO: Unnecessary repetition from here to the end of the function; needs refactoring.

    jsmn_init(&parser);

    tok = jsmn_parse(&parser, text, strlen(text), tokens, MAX_JSON_TOKENS);

    if (tok < 0) {
        (void)fprintf(stderr, "%s:%d: Expected token capacity (%d) reached in JSON text:\n%s\n", __FILE__, __LINE__, (int)MAX_JSON_TOKENS, text);
        return -1;
    }
    else if (tok == 0) {
        (void)fprintf(stderr, "%s:%d: No tokens found in JSON text:\n%s\n", __FILE__, __LINE__, text);
        return -1;
    }
    else if (tokens[0].type != JSMN_OBJECT) {
        (void)fprintf(stderr, "%s:%d: Expected JSON object at root of text:\n%s\n", __FILE__, __LINE__, text);
        return -1;
    }

    for (int i = 1; i < tok - 1; i++) {
        int token_size = tokens[i + 1].end - tokens[i + 1].start;
        char *token_str = text + tokens[i + 1].start;

        int res = 0;
        int max_res_size = MAX_TOKEN_SIZE;

        if (token_size <= 0) {
            (void)fprintf(stderr, "%s:%d: Invalid token in JSON text:\n%s\n", __FILE__, __LINE__, text);
            continue;
        }

        if (jsoneq(text, &tokens[i], "fact") == 0) {
            if (token_size >= (int)MAX_FACT_SIZE) {
                (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_FACT_SIZE - 1), text);
                return -1;
            }

            res = snprintf(fact_buffer, MAX_FACT_SIZE, "%.*s", token_size, token_str);
            max_res_size = (int)MAX_FACT_SIZE;
        }
        else if (jsoneq(text, &tokens[i], "identifier") == 0) {
            if (token_size >= (int)MAX_IDENTIFIER_SIZE) {
                (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_IDENTIFIER_SIZE - 1), text);
                return -1;
            }

            res = snprintf(identifier_buffer, MAX_IDENTIFIER_SIZE, "%.*s", token_size, token_str);
            max_res_size = (int)MAX_IDENTIFIER_SIZE;
        }
        else if (jsoneq(text, &tokens[i], "source") == 0) {
            if (token_size >= (int)MAX_SOURCE_SIZE) {
                (void)fprintf(stderr, "%s:%d: Token exceeds maximum length of %d characters:\n%s\n", __FILE__, __LINE__, (int)(MAX_SOURCE_SIZE - 1), text);
                return -1;
            }

            res = snprintf(source_buffer, MAX_SOURCE_SIZE, "%.*s", token_size, token_str);
            max_res_size = (int)MAX_SOURCE_SIZE;
        }

        if (fact_buffer[0] != '\0' && identifier_buffer[0] != '\0' && source_buffer[0] != '\0') {
            break;
        }

        if (res < 0 || res >= max_res_size) {
            (void)fprintf(stderr, "%s:%d: Failed to copy value from JSON text:\n%s\n", __FILE__, __LINE__, text);
            return -1;
        }
    }

    if (fact_buffer[0] == '\0' || identifier_buffer[0] == '\0' || source_buffer[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: Missing required fields in JSON payload:\n%s\n", __FILE__, __LINE__, payload);
        return -1;
    }

    return 0;
}

/** */
static int jsoneq(const char *json, jsmntok_t *tok, const char *s) {
    // NOTE: This function is adapted from the jsmn library's example code.

    if (json == NULL || tok == NULL || s == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for jsoneq\n", __FILE__, __LINE__);
        return -1;
    }

    if (tok->type == JSMN_STRING && (int)strlen(s) == (tok->end - tok->start) && strncmp(json + tok->start, s, (size_t)(tok->end - tok->start)) == 0) {
        return 0;
    }

    return -1;
}
