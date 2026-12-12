/**
 * @file http_client.c
 */

#include "http_client.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <jsmn.h>

#include "tcp_client.h"

static const char POST_REQUEST_TEMPLATE[] =
    "POST /v1/models/gemini-3.1-flash-lite:generateContent HTTP/1.1\r\n"
    "Host: %s\r\n"
    "x-goog-api-key: %s\r\n"
    "Accept: application/json\r\n"
    "Connection: close\r\n"
    "Content-Length: %d\r\n"
    "Content-Type: application/json; charset=utf-8\r\n"
    "\r\n"
    "%s";

static const char PAYLOAD_TEMPLATE[] =
    "{"
        "\"system_instruction\":{"
            "\"parts\":[{"
                "\"text\":\"%s\""
            "}]"
        "},"
        "\"contents\":[{"
            "\"parts\":[{"
                "\"text\":\"%s\""
            "}]"
        "}],"
        "\"generationConfig\":{"
            "\"responseMimeType\":\"application/json\","
            "\"responseSchema\":{"
                "\"type\":\"OBJECT\","
                "\"properties\":{"
                    "\"fact\":{\"type\":\"STRING\"},"
                    "\"identifier\":{\"type\":\"STRING\"},"
                    "\"source\":{\"type\":\"STRING\"}"
                "},"
                "\"required\":[\"fact\",\"identifier\",\"source\"]"
            "}"
        "}"
    "}";

static const char SYSTEM_INSTRUCTION_TEMPLATE[] =
    "You are a fact generator. Provide one interesting fact of a chosen subject, written in 3 to 5 sentences. "
    "Rules: "
    "1. Create a 5-word identifier describing the fact using only lowercase letters and hyphens (e.g., five-word-identifier-describing-fact). "
    "2. If the user provides previous identifiers, choose a completely new fact that does not overlap with any of them. "
    "3. Provide a direct, valid URL to a credible source supporting the fact. "
    "4. Output everything on a single line, separated by spaces. "
    "5. Do not include line breaks, quotation marks, Markdown formatting, or any conversational filler. ";

static const char USER_PROMPT_TEMPLATE[] = "Generate a fact about the following subject: %s";

static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked);
static int validate_status_line(const char *header_line);

static int jsoneq(const char *json, jsmntok_t *tok, const char *s);

int compose_http_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size) {
    if (tcp_client == NULL || api_key == NULL || subject == NULL || request == NULL || request_size == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for compose_http_request\n", __FILE__, __LINE__);
        return -1;
    }

    char hostname[MAX_HOSTNAME_SIZE] = {0};
    size_t hostname_size = sizeof(hostname);
    int hostname_res = snprintf(hostname, hostname_size, "%s:%s", tcp_client->address, tcp_client->port);

    if (hostname_res < 0 || hostname_res >= (int)hostname_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose hostname\n", __FILE__, __LINE__);
        return -1;
    }

    char user_prompt[MAX_USER_PROMPT_SIZE] = {0};
    size_t user_prompt_size = sizeof(user_prompt);
    int user_prompt_res = snprintf(user_prompt, user_prompt_size, USER_PROMPT_TEMPLATE, subject);

    if (user_prompt_res < 0 || user_prompt_res >= (int)user_prompt_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose user_prompt\n", __FILE__, __LINE__);
        return -1;
    }

    char payload[MAX_REQ_PAYLOAD_SIZE] = {0};
    size_t payload_size = sizeof(payload);
    int payload_res = snprintf(payload, payload_size, PAYLOAD_TEMPLATE, SYSTEM_INSTRUCTION_TEMPLATE, user_prompt);

    if (payload_res < 0 || payload_res >= (int)payload_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose payload\n", __FILE__, __LINE__);
        return -1;
    }

    int request_res = snprintf(request, MAX_REQUEST_SIZE, POST_REQUEST_TEMPLATE, hostname, api_key, (int)strlen(payload), payload);

    if (request_res < 0 || request_res >= (int)MAX_REQUEST_SIZE) {
        (void)fprintf(stderr, "%s:%d: Failed to compose request\n", __FILE__, __LINE__);
        return -1;
    }

    *request_size = request_res;

    return 0;
}

int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked) {
    if (current_pos == NULL || line_break == NULL || is_json_response == NULL || is_chunked == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_headers\n", __FILE__, __LINE__);
        return -1;
    }

    size_t header_count = 0U;
    bool status_line_accepted = false;

    while (header_count < MAX_HEADERS_COUNT && strncmp(*current_pos, line_break, strlen(line_break)) != 0) {
        char *line_end = strstr(*current_pos, line_break);

        if (line_end == NULL) {
            (void)fprintf(stderr, "%s:%d: Failed to find end of header line\n", __FILE__, __LINE__);
            return -1;
        }

        *line_end = '\0';

        if (validate_header(*current_pos, &status_line_accepted, is_json_response, is_chunked) != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid header line: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        *line_end = '\r';
        *current_pos = line_end + strlen(line_break);
        header_count++;
    }

    if (header_count == MAX_HEADERS_COUNT && strncmp(*current_pos, line_break, strlen(line_break)) != 0) {
        (void)fprintf(stderr, "%s:%d: Exceeded maximum number of headers (%d)\n", __FILE__, __LINE__, (int)MAX_HEADERS_COUNT);
        return -1;
    }

    return 0;
}

int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload) {
    if (current_pos == NULL || line_break == NULL || zero_chunk == NULL || missing_data == NULL || received_end == NULL || payload == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_chunks\n", __FILE__, __LINE__);
        return -1;
    }

    size_t chunks_count = 0;

    while (chunks_count < MAX_CHUNKS_COUNT && strncmp(*current_pos, zero_chunk, strlen(zero_chunk)) != 0) {
        char *size_line_end = strstr(*current_pos, line_break);

        if (size_line_end == NULL) {
            *missing_data = true;
            break;
        }

        *size_line_end = '\0';
        errno = 0;

        char *end;
        long chunk_size = strtol(*current_pos, &end, 16);

        if (chunk_size < 0) {
            (void)fprintf(stderr, "%s:%d: Invalid chunk size: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        size_t chunk_len = (size_t)chunk_size;

        if (end == *current_pos || *end != '\0' || errno == ERANGE) {
            (void)fprintf(stderr, "%s:%d: Invalid chunk size: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        *size_line_end = '\r';

        char *chunk_data_start = size_line_end + strlen(line_break);
        size_t available_data = (size_t)(received_end - chunk_data_start);

        if (available_data < chunk_len + (size_t)strlen(line_break)) {
            *missing_data = true;
            break;
        }
        else if (strncmp((size_line_end + strlen(line_break) + chunk_len), line_break, strlen(line_break)) == 0) {
            *current_pos = size_line_end + strlen(line_break);
            (*current_pos)[chunk_len] = '\0';

            size_t payload_len = strlen(payload);

            if (chunk_len >= (MAX_REQ_PAYLOAD_SIZE - payload_len)) {
                (void)fprintf(stderr, "%s:%d: Payload size exceeds maximum allowed size\n", __FILE__, __LINE__);
                return -1;
            }

            (void)memcpy((payload + payload_len), chunk_data_start, chunk_len);
            payload_len += chunk_len;
            payload[payload_len] = '\0';

            (*current_pos)[chunk_len] = '\r';
            *current_pos += chunk_len + strlen(line_break);
        }
        else {
            (void)fprintf(stderr, "%s:%d: Expected CRLF after chunk data but did not find it\n", __FILE__, __LINE__);
            return -1;
        }

        chunks_count++;
    }

    if (chunks_count == MAX_CHUNKS_COUNT && strncmp(*current_pos, zero_chunk, strlen(zero_chunk)) != 0) {
        (void)fprintf(stderr, "%s:%d: Exceeded maximum number of chunks (%d)\n", __FILE__, __LINE__, (int)MAX_CHUNKS_COUNT);
        return -1;
    }

    return 0;
}

int parse_payload(char *payload, char *fact_buffer, char *identifier_buffer, char *source_buffer) {
    if (payload == NULL || fact_buffer == NULL || identifier_buffer == NULL || source_buffer == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_payload\n", __FILE__, __LINE__);
        return -1;
    }

    // NOTE: There is not (or rather, should not be) any kind of formatting or escaping in the payload.

    jsmn_parser parser;
    jsmntok_t tokens[MAX_JSON_TOKENS];

    jsmn_init(&parser);

    int tok = jsmn_parse(&parser, payload, strlen(payload), tokens, MAX_JSON_TOKENS);

    if (tok < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to parse JSON payload: %d\n", __FILE__, __LINE__, tok);
        return -1;
    }
    else if (tok == 0) {
        (void)fprintf(stderr, "%s:%d: No tokens found in JSON payload\n", __FILE__, __LINE__);
        return -1;
    }
    else if (tokens[0].type != JSMN_OBJECT) {
        (void)fprintf(stderr, "%s:%d: Expected JSON object at root of payload\n", __FILE__, __LINE__);
        return -1;
    }

    int res = 0;

    // TODO: Maybe need to find more robust and sophisticated way to handle this?
    // Need to implement TLS/BearSSL first to make sure this is working properly for this use case.

    // TODO: Also, maybe need to move the for loop into a helper function to avoid deep nesting and improve readability?

    for (int i = 1; i < tok - 1; i++) {
        int token_size = tokens[i + 1].end - tokens[i + 1].start;
        char *token_str = payload + tokens[i + 1].start;

        res = 0;

        if (token_size <= 0) {
            (void)fprintf(stderr, "%s:%d: Invalid token in JSON payload\n", __FILE__, __LINE__);
            continue;
        }

        if (jsoneq(payload, &tokens[i], "fact") == 0) {
            if (token_size >= (int)MAX_FACT_SIZE) {
                (void)fprintf(stderr, "%s:%d: Fact exceeds maximum length of %d characters\n", __FILE__, __LINE__, (int)(MAX_FACT_SIZE - 1));
                return -1;
            }

            res = snprintf(fact_buffer, MAX_FACT_SIZE, "%.*s", token_size, token_str);
        }
        else if (jsoneq(payload, &tokens[i], "identifier") == 0) {
            if (token_size >= (int)MAX_IDENTIFIER_SIZE) {
                (void)fprintf(stderr, "%s:%d: Identifier exceeds maximum length of %d characters\n", __FILE__, __LINE__, (int)(MAX_IDENTIFIER_SIZE - 1));
                return -1;
            }

            res = snprintf(identifier_buffer, MAX_IDENTIFIER_SIZE, "%.*s", token_size, token_str);
        }
        else if (jsoneq(payload, &tokens[i], "source") == 0) {
            if (token_size >= (int)MAX_SOURCE_SIZE) {
                (void)fprintf(stderr, "%s:%d: Source exceeds maximum length of %d characters\n", __FILE__, __LINE__, (int)(MAX_SOURCE_SIZE - 1));
                return -1;
            }

            res = snprintf(source_buffer, MAX_SOURCE_SIZE, "%.*s", token_size, token_str);
        }

        if (res < 0 || res >= (int)MAX_TOKEN_SIZE) {
            (void)fprintf(stderr, "%s:%d: Failed to copy value from JSON payload\n", __FILE__, __LINE__);
            return -1;
        }
    }

    if (fact_buffer[0] == '\0' || identifier_buffer[0] == '\0' || source_buffer[0] == '\0') {
        (void)fprintf(stderr, "%s:%d: Missing required fields in JSON payload\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end) {
    if (current_pos == NULL || line_break == NULL || zero_chunk == NULL || missing_data == NULL || received_end == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for verify_end_of_data\n", __FILE__, __LINE__);
        return -1;
    }

    size_t available_data = (size_t)(received_end - current_pos);

    if (available_data < (size_t)(strlen(zero_chunk) + strlen(line_break))) {
        *missing_data = true;
    }
    else if (strncmp((current_pos + strlen(zero_chunk)), line_break, strlen(line_break)) == 0) {
        // NOTE: We could return 0 here,
        // but for consistency with the rest of the code base, do nothing instead and return at the end.
    }
    else {
        (void)fprintf(stderr, "%s:%d: Expected end of payload but did not find it\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/** */
static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked) {
    assert(header_line != NULL);

    if (header_line == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameter for validate_status_line\n", __FILE__, __LINE__);
        return -1;
    }

    // NOTE: HTTP/1.X status line is different from HTTP/2 status line, so for now only HTTP/1.1 is supported.

    if (*status_line_accepted == false) {
        if (strchr(header_line, ':') == NULL) {
            if (validate_status_line(header_line) != 0) {
                (void)fprintf(stderr, "%s:%d: Invalid status line: %s\n", __FILE__, __LINE__, header_line);
                return -1;
            }

            *status_line_accepted = true;

            return 0;
        }
        else {
            (void)fprintf(stderr, "%s:%d: Expected status line but found header line: %s\n", __FILE__, __LINE__, header_line);
            return -1;
        }
    }

    // NOTE: "In HTTP/1.X, a header is a case-insensitive name followed by a colon, then optional whitespace which will be ignored,  [...]"
    // TODO: Maybe need to implement ASCII case-insensitive comparison helper and whitespace handling for more robust header validation?

    if (strchr(header_line, ':') == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid header line: %s\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    const char *content_type = "Content-Type: ";
    const char *transfer_encoding = "Transfer-Encoding: ";
    const char *content_length = "Content-Length: ";

    if (strncmp(header_line, content_type, strlen(content_type)) == 0) {
        const char *content_type_value = header_line + strlen(content_type);
        const char *app_json = "application/json";
        const char *app_json_utf8 = "application/json; charset=utf-8";

        if (strcmp(content_type_value, app_json) != 0 && strcmp(content_type_value, app_json_utf8) != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid Content-Type value: %s\n", __FILE__, __LINE__, content_type_value);
            return -1;
        }

        *is_json_response = true;
    }
    else if (strncmp(header_line, transfer_encoding, strlen(transfer_encoding)) == 0) {
        const char *transfer_encoding_value = header_line + strlen(transfer_encoding);

        if (strcmp(transfer_encoding_value, "chunked") != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid Transfer-Encoding value: %s\n", __FILE__, __LINE__, transfer_encoding_value);
            return -1;
        }

        *is_chunked = true;
    }
    else if (strncmp(header_line, content_length, strlen(content_length)) == 0) {
        (void)fprintf(stderr, "%s:%d: Content-Length header is not supported yet\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/** */
static int validate_status_line(const char *header_line) {
    assert(header_line != NULL);

    const char *http_version = "HTTP/1.1 ";

    if (strncmp(header_line, http_version, strlen(http_version)) != 0) {
        (void)fprintf(stderr, "%s:%d: Invalid HTTP version in status line: %s\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    const char *current_pos = header_line + strlen(http_version);
    const int status_code_length = 3;

    errno = 0;

    char *end;
    long status_code = strtol(current_pos, &end, 10);

    if (end == current_pos || (end - current_pos) != status_code_length || *end != ' ' || errno == ERANGE || status_code < 0) {
        (void)fprintf(stderr, "%s:%d: Invalid status code in status line: %s\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    if ((size_t)status_code != 200) {
        (void)fprintf(stderr, "%s:%d: Received non-200 status code: %ld: %s\n", __FILE__, __LINE__, status_code, current_pos);
        return -1;
    }

    current_pos = end + 1;

    return 0;
}

/** */
static int jsoneq(const char *json, jsmntok_t *tok, const char *s) {
    if (tok->type == JSMN_STRING && (int)strlen(s) == (tok->end - tok->start) && strncmp(json + tok->start, s, (size_t)(tok->end - tok->start)) == 0) {
        return 0;
    }

    return -1;
}
