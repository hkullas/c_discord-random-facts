/**
 * @file http_client.c
 */

#include "http_client.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <jsmn.h>

#include "tcp_client.h"

#define MAX_HOSTNAME_SIZE 128
#define MAX_USER_PROMPT_SIZE 64
#define MAX_STATUS_CODE_SIZE 4
#define MAX_STATUS_MESSAGE_SIZE 64
#define MAX_HEADER_COUNT 16
#define MIN_HEADER_COUNT 2
#define MAX_PAYLOAD_TOKENS 64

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

static int compose_hostname(char *hostname, const char *address, const char *port);
static int compose_user_prompt(char *user_prompt, const char *subject);
static int compose_payload(char *payload, int *payload_size, const char *user_prompt);

static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked);
static int validate_status_line(const char *header_line);

static int jsoneq(const char *json, jsmntok_t *tok, const char *s);

int compose_http_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size) {
    if (tcp_client == NULL || api_key == NULL || subject == NULL || request == NULL || request_size == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for compose_http_request\n", __FILE__, __LINE__);
        return -1;
    }
    else if (*request_size < MIN_SEND_BUFFER_SIZE || *request_size > MAX_SEND_BUFFER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Invalid message length for compose_http_request\n", __FILE__, __LINE__);
        return -1;
    }

    char hostname[MAX_HOSTNAME_SIZE];

    if (compose_hostname(hostname, tcp_client->address, tcp_client->port) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose header\n", __FILE__, __LINE__);
        return -1;
    }

    char user_prompt[MAX_USER_PROMPT_SIZE];

    if (compose_user_prompt(user_prompt, subject) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose header\n", __FILE__, __LINE__);
        return -1;
    }

    int payload_size = MAX_PAYLOAD_SIZE;
    char payload[MAX_PAYLOAD_SIZE];

    if (compose_payload(payload, &payload_size, user_prompt) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose payload\n", __FILE__, __LINE__);
        return -1;
    }

    *request_size = snprintf(NULL, 0, POST_REQUEST_TEMPLATE, hostname, api_key, payload_size, payload);

    if (*request_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate request size\n", __FILE__, __LINE__);
        return -1;
    }
    else if (*request_size >= MAX_SEND_BUFFER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Request size exceeds maximum allowed size\n", __FILE__, __LINE__);
        return -1;
    }

    if (snprintf(request, (size_t)(*request_size + 1), POST_REQUEST_TEMPLATE, hostname, api_key, payload_size, payload) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose HTTP request\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

int parse_headers(char **current_pos, const char *line_break, bool *is_json_response, bool *is_chunked) {
    if (current_pos == NULL || line_break == NULL || is_json_response == NULL || is_chunked == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_headers\n", __FILE__, __LINE__);
        return -1;
    }

    bool status_line_accepted = false;

    while (strncmp(*current_pos, line_break, strlen(line_break)) != 0) {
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
    }

    return 0;
}

int parse_chunks(char **current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end, char *payload) {
    if (current_pos == NULL || line_break == NULL || zero_chunk == NULL || missing_data == NULL || received_end == NULL || payload == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_chunks\n", __FILE__, __LINE__);
        return -1;
    }

    while (strncmp(*current_pos, zero_chunk, strlen(zero_chunk)) != 0) {
        char *size_line_end = strstr(*current_pos, line_break);

        if (size_line_end == NULL) {
            *missing_data = true;
            break;
        }

        *size_line_end = '\0';
        errno = 0;

        char *end;
        long chunk_size = strtol(*current_pos, &end, 16);

        if (end == *current_pos || *end != '\0' || errno == ERANGE || chunk_size < 0) {
            (void)fprintf(stderr, "%s:%d: Invalid chunk size: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        *size_line_end = '\r';

        char *chunk_data_start = size_line_end + strlen(line_break);
        size_t available_data = (size_t)(received_end - chunk_data_start);

        if (available_data < (size_t)chunk_size + (size_t)strlen(line_break)) {
            *missing_data = true;
            break;
        }
        else if (strncmp((size_line_end + strlen(line_break) + (size_t)chunk_size), line_break, strlen(line_break)) == 0) {
            *current_pos = size_line_end + strlen(line_break);
            (*current_pos)[(size_t)chunk_size] = '\0';

            size_t payload_len = strlen(payload);

            if (chunk_size >= (long)(MAX_PAYLOAD_SIZE - (int)payload_len)) {
                (void)fprintf(stderr, "%s:%d: Payload size exceeds maximum allowed size\n", __FILE__, __LINE__);
                return -1;
            }

            (void)memcpy((payload + payload_len), chunk_data_start, (size_t)chunk_size);
            payload_len += (size_t)chunk_size;
            payload[payload_len] = '\0';

            (*current_pos)[(size_t)chunk_size] = '\r';
            *current_pos += (size_t)chunk_size + strlen(line_break);
        }
        else {
            (void)fprintf(stderr, "%s:%d: Expected CRLF after chunk data but did not find it\n", __FILE__, __LINE__);
            return -1;
        }
    }

    return 0;
}

int parse_payload(char *payload, char *fact_buffer, int fact_buffer_size, char *identifier_buffer, int identifier_buffer_size, char *source_buffer, int source_buffer_size) {
    if (payload == NULL || fact_buffer == NULL || fact_buffer_size <= 0 || identifier_buffer == NULL || identifier_buffer_size <= 0 || source_buffer == NULL || source_buffer_size <= 0) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_payload\n", __FILE__, __LINE__);
        return -1;
    }

    // NOTE: There is not (or rather, should not be) any kind of formatting or escaping in the payload.

    jsmn_parser parser;
    jsmntok_t tokens[MAX_PAYLOAD_TOKENS];

    jsmn_init(&parser);

    int tok = jsmn_parse(&parser, payload, strlen(payload), tokens, MAX_PAYLOAD_TOKENS);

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

    // TODO: Need to find more robust and sophisticated way to handle this,
    // probably need to implement TLS first to see the actual payload from Gemini API.

    for (int i = 1; i < tok; i++) {
        if (jsoneq(payload, &tokens[i], "fact") == 0) {
            res = snprintf(fact_buffer, (size_t)fact_buffer_size, "%.*s", tokens[i + 1].end - tokens[i + 1].start, payload + tokens[i + 1].start);

            if (res < 0 || res >= fact_buffer_size) {
                (void)fprintf(stderr, "%s:%d: Failed to copy fact from JSON payload\n", __FILE__, __LINE__);
                return -1;
            }
        }
        else if (jsoneq(payload, &tokens[i], "identifier") == 0) {
            res = snprintf(identifier_buffer, (size_t)identifier_buffer_size, "%.*s", tokens[i + 1].end - tokens[i + 1].start, payload + tokens[i + 1].start);

            if (res < 0 || res >= identifier_buffer_size) {
                (void)fprintf(stderr, "%s:%d: Failed to copy identifier from JSON payload\n", __FILE__, __LINE__);
                return -1;
            }
        }
        else if (jsoneq(payload, &tokens[i], "source") == 0) {
            res = snprintf(source_buffer, (size_t)source_buffer_size, "%.*s", tokens[i + 1].end - tokens[i + 1].start, payload + tokens[i + 1].start);

            if (res < 0 || res >= source_buffer_size) {
                (void)fprintf(stderr, "%s:%d: Failed to copy source URL from JSON payload\n", __FILE__, __LINE__);
                return -1;
            }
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
        // (void)printf("End of payload\n");
    }
    else {
        (void)fprintf(stderr, "%s:%d: Expected end of payload but did not find it\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/**
 * @brief Composes the hostname for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[out] hostname Pointer to a char array where the hostname will be stored.
 * @param[in] address Pointer to a char array containing the server address.
 * @param[in] port Pointer to a char array containing the server port.
 *
 * @return 0 on success, -1 on error.
 */
static int compose_hostname(char *hostname, const char *address, const char *port) {
    assert(hostname != NULL);
    assert(address != NULL);
    assert(port != NULL);

    int hostname_size = snprintf(NULL, 0, "%s:%s", address, port);

    if (hostname_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate hostname size\n", __FILE__, __LINE__);
        return -1;
    }
    else if (hostname_size >= MAX_HOSTNAME_SIZE) {
        (void)fprintf(stderr, "%s:%d: Hostname size exceeds maximum allowed size\n", __FILE__, __LINE__);
        return -1;
    }

    if (snprintf(hostname, (size_t)(hostname_size + 1), "%s:%s", address, port) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose hostname\n", __FILE__, __LINE__);
        return -1;
    }

    assert(hostname != NULL);
    assert(strlen(hostname) == (strlen(address) + strlen(port) + 1));

    return 0;
}

/**
 * @brief Composes the user prompt for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[out] user_prompt Pointer to a char array where the user prompt will be stored.
 * @param[in] subject Pointer to a char array containing the subject for the fact.
 *
 * @return 0 on success, -1 on error.
 */
static int compose_user_prompt(char *user_prompt, const char *subject) {
    assert(user_prompt != NULL);
    assert(subject != NULL);

    int user_prompt_size = snprintf(NULL, 0, USER_PROMPT_TEMPLATE, subject);

    if (user_prompt_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate user prompt size\n", __FILE__, __LINE__);
        return -1;
    }
    else if (user_prompt_size >= MAX_USER_PROMPT_SIZE) {
        (void)fprintf(stderr, "%s:%d: User prompt size exceeds maximum allowed size\n", __FILE__, __LINE__);
        return -1;
    }

    if (snprintf(user_prompt, (size_t)(user_prompt_size + 1), USER_PROMPT_TEMPLATE, subject) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose user prompt\n", __FILE__, __LINE__);
        return -1;
    }

    assert(user_prompt != NULL);

    return 0;
}

/**
 * @brief Composes the payload for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[out] payload Pointer to a char array where the payload will be stored.
 * @param[out] payload_size Pointer to an integer where the size of the payload will be stored.
 * @param[in] user_prompt Pointer to a char array containing the user prompt.
 *
 * @return 0 on success, -1 on error.
 */
static int compose_payload(char *payload, int *payload_size, const char *user_prompt) {
    assert(payload != NULL);
    assert(user_prompt != NULL);

    *payload_size = snprintf(NULL, 0, PAYLOAD_TEMPLATE, SYSTEM_INSTRUCTION_TEMPLATE, user_prompt);

    if (*payload_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate payload size\n", __FILE__, __LINE__);
        return -1;
    }
    else if (*payload_size >= MAX_PAYLOAD_SIZE) {
        (void)fprintf(stderr, "%s:%d: Payload size exceeds maximum allowed size\n", __FILE__, __LINE__);
        return -1;
    }

    if (snprintf(payload, (size_t)(*payload_size + 1), PAYLOAD_TEMPLATE, SYSTEM_INSTRUCTION_TEMPLATE, user_prompt) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to compose payload\n", __FILE__, __LINE__);
        return -1;
    }

    assert(payload != NULL);
    assert(*payload_size == (int)strlen(payload));

    return 0;
}

/**
 * @brief Validates the HTTP header line.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] header_line Pointer to a char array containing the HTTP header line.
 * @param[in,out] status_line_accepted Pointer to a boolean indicating if the status line has been accepted.
 * @param[in,out] is_json_response Pointer to a boolean indicating if the response is in JSON format.
 * @param[in,out] is_chunked Pointer to a boolean indicating if the response uses chunked transfer encoding.
 *
 * @return 0 on success, -1 on error.
 */
static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked) {
    assert(header_line != NULL);

    if (header_line == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameter for validate_status_line\n", __FILE__, __LINE__);
        return -1;
    }

    // NOTE: HTTP/1.X status line is different from HTTP/2 status line;
    // so for now only HTTP/1.1 is supported.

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
    // TODO: Implement a ASCII case-insensitive comparison helper.
    // TODO: Also, whitespace is optional after colon.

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

/**
 * @brief Validates the HTTP status line.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] header_line Pointer to a char array containing the HTTP status line.
 *
 * @return 0 on success, -1 on error.
 */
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

/**
 * @brief Compares a JSON token with a string.
 *
 * @param[in] json Pointer to the JSON string.
 * @param[in] tok Pointer to the JSON token.
 * @param[in] s Pointer to the string to compare with the JSON token.
 *
 * @return 0 if the token matches the string, -1 otherwise.
 */
static int jsoneq(const char *json, jsmntok_t *tok, const char *s) {
    if (tok->type == JSMN_STRING && (int)strlen(s) == (tok->end - tok->start) && strncmp(json + tok->start, s, (size_t)(tok->end - tok->start)) == 0) {
        return 0;
    }

    return -1;
}
