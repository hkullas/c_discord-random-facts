/**
 * @file http_client.c
 */

/* ===== INCLUDES ================================================== */

#include "http_client.h"

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file_handler.h"
#include "json_handler.h"
#include "tcp_client.h"

/* ===== VARIABLES ================================================== */

// TODO: Find a better way to get/set the correct channel ID.
static const char CHANNEL_ID[] = "810118563851272242";

static const char G_POST_REQUEST_TEMPLATE[] =
    "POST /v1/models/gemini-3.1-flash-lite:generateContent HTTP/1.1\r\n"
    "Host: %s\r\n"
    "x-goog-api-key: %s\r\n"
    "Accept: application/json\r\n"
    "Connection: close\r\n"
    "Content-Length: %d\r\n"
    "Content-Type: application/json; charset=utf-8\r\n"
    "\r\n"
    "%s";

static const char G_PAYLOAD_TEMPLATE[] =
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

static const char G_SYSTEM_INSTRUCTION_TEMPLATE[] =
    "You are a fact generator. Provide one interesting fact of a chosen subject, written in 5 sentences. "
    "The fact must NOT be a common knowledge fact, and it must be true in current year. "
    "Write the fact as if you were a %s from %s telling it to a %s. Introduce yourself, say from which era you are from and tell the premise first before giving the fact. "
    "Rules: "
    "1. Create a 5-word identifier describing the fact using only lowercase letters and hyphens (e.g., five-word-identifier-describing-fact). "
    "2. If the user provides previous identifiers, choose a completely new fact that does not overlap with any of them. "
    "3. Provide a direct, valid URL to a credible source supporting the fact. "
    "4. Output everything on a single line, separated by spaces. "
    "5. Do not include line breaks, quotation marks, Markdown formatting, or any conversational filler. "
    "Previous identifiers separated by comma: %s";

static const char G_USER_PROMPT_TEMPLATE[] = "Generate a fact about the following subject: %s";

static const char *FACT_TELLERS[] = {
    "scientist", "historian", "journalist", "philosopher", "mathematician",
    "engineer", "artist", "musician", "chef", "explorer",
    "inventor", "author", "teacher", "athlete", "doctor",
    "architect", "programmer", "activist", "diplomat", "astronaut"
};

static const char *FACT_TIMES[] = {
    "19th century", "20th century", "21st century", "ancient times", "medieval times",
    "renaissance period", "industrial revolution", "modern era", "future era", "space age"
};

static const char *FACT_AUDIENCES[] = {
    "child", "teenager", "adult", "senior citizen", "student",
    "professional", "hobbyist", "beginner", "expert", "researcher",
    "traveler", "gamer", "reader", "writer", "thinker",
    "dreamer", "innovator", "visionary", "leader", "explorer"
};

static const char D_POST_REQUEST_TEMPLATE[] =
    "POST /api/v10/channels/%s/messages HTTP/1.1\r\n"
    "Host: %s\r\n"
    "Authorization: Bot %s\r\n"
    "User-Agent: DiscordBot (https://github.com/hkullas/c_discord-random-facts, 0.1)\r\n"
    "Content-Type: application/json\r\n"
    "Content-Length: %d\r\n"
    "Connection: close\r\n"
    "\r\n"
    "%s"; // {\"content\":\"%s [%s]\"}";

static const char D_PAYLOAD_TEMPLATE[] =
    "{"
        "\"content\":\"%s [%s]\""
    "}";

/* ===== PRIVATE PROTOTYPES ================================================== */

static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked);
static int validate_status_line(const char *header_line);

/* ===== PUBLIC FUNCTIONS ================================================== */

int compose_gemini_request(tcp_client_t *tcp_client, const char *api_key, const char *subject, char *request, int *request_size, char identifiers[][MAX_IDENTIFIER_SIZE + 2U], size_t identifiers_size) {
    if (tcp_client == NULL || api_key == NULL || subject == NULL || request == NULL || request_size == NULL || identifiers == NULL || identifiers_size == 0U) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for compose_gemini_request\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose hostname from the given address and port.

    char hostname[MAX_HOSTNAME_SIZE] = {0};
    size_t hostname_size = sizeof(hostname);
    int hostname_res = snprintf(hostname, hostname_size, "%s:%s", tcp_client->address, tcp_client->port);

    if (hostname_res < 0 || hostname_res >= (int)hostname_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose hostname\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose the user prompt that is send to Gemini as "the user".

    char user_prompt[MAX_USER_PROMPT_SIZE] = {0};
    size_t user_prompt_size = sizeof(user_prompt);
    int user_prompt_res = snprintf(user_prompt, user_prompt_size, G_USER_PROMPT_TEMPLATE, subject);

    if (user_prompt_res < 0 || user_prompt_res >= (int)user_prompt_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose user_prompt\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose the persona for the "fact teller".

    const char *fact_teller = FACT_TELLERS[rand() % (int)(sizeof(FACT_TELLERS) / sizeof(FACT_TELLERS[0]))];
    const char *fact_time = FACT_TIMES[rand() % (int)(sizeof(FACT_TIMES) / sizeof(FACT_TIMES[0]))];
    const char *fact_audience = FACT_AUDIENCES[rand() % (int)(sizeof(FACT_AUDIENCES) / sizeof(FACT_AUDIENCES[0]))];

    char previous_identifiers[MAX_IDENTIFIERS * (MAX_IDENTIFIER_SIZE + 2U)] = {0};
    size_t previous_identifiers_size = sizeof(previous_identifiers);

    if (get_fact_identifiers(identifiers, identifiers_size) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to get fact identifiers\n", __FILE__, __LINE__);
        return -1;
    }

    for (int i = 0; i < (int)identifiers_size; i++) {
        if (identifiers[i][0] == '\0') {
            break;
        }
        else if (i > 0) {
            if (strncat_s(previous_identifiers, previous_identifiers_size, ",", previous_identifiers_size - strlen(previous_identifiers) - 1) != 0) {
                (void)fprintf(stderr, "%s:%d: Failed to concatenate comma to previous_identifiers: %s\n", __FILE__, __LINE__, previous_identifiers);
                return -1;
            }
        }

        if (strncat_s(previous_identifiers, previous_identifiers_size, identifiers[i], sizeof(identifiers[i])) != 0) {
            (void)fprintf(stderr, "%s:%d: Failed to concatenate identifier to previous_identifiers: %s\n", __FILE__, __LINE__, previous_identifiers);
            return -1;
        }
    }

    // =====
    // Compose the system instructions based on the persona and rules for the Gemini.

    char system_prompt[MAX_SYSTEM_PROMPT_SIZE] = {0};
    size_t system_prompt_size = sizeof(system_prompt);
    int system_prompt_res = snprintf(system_prompt, system_prompt_size, G_SYSTEM_INSTRUCTION_TEMPLATE, fact_teller, fact_time, fact_audience, previous_identifiers);

    if (system_prompt_res < 0 || system_prompt_res >= (int)system_prompt_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose system_prompt\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose the payload from the user prompt and system instruction.

    char payload[MAX_REQ_PAYLOAD_SIZE] = {0};
    size_t payload_size = sizeof(payload);
    int payload_res = snprintf(payload, payload_size, G_PAYLOAD_TEMPLATE, system_prompt, user_prompt);

    if (payload_res < 0 || payload_res >= (int)payload_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose payload\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Finally, compose the entire request to be sent to Gemini.

    int request_res = snprintf(request, MAX_REQUEST_SIZE, G_POST_REQUEST_TEMPLATE, hostname, api_key, (int)strlen(payload), payload);

    if (request_res < 0 || request_res >= (int)MAX_REQUEST_SIZE) {
        (void)fprintf(stderr, "%s:%d: Failed to compose request\n", __FILE__, __LINE__);
        return -1;
    }

    *request_size = request_res;

    return 0;
}

int compose_discord_request(tcp_client_t *tcp_client, const char *api_key, const char *fact, const char *source, char *request, int *request_size) {
    if (tcp_client == NULL || api_key == NULL || fact == NULL || source == NULL || request == NULL || request_size == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for compose_discord_request\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose hostname from the given address and port.

    char hostname[MAX_HOSTNAME_SIZE] = {0};
    size_t hostname_size = sizeof(hostname);
    int hostname_res = snprintf(hostname, hostname_size, "%s:%s", tcp_client->address, tcp_client->port);

    if (hostname_res < 0 || hostname_res >= (int)hostname_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose hostname\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Compose the payload from the fact and source received from Gemini.

    char payload[MAX_REQ_PAYLOAD_SIZE] = {0};
    size_t payload_size = sizeof(payload);
    int payload_res = snprintf(payload, payload_size, D_PAYLOAD_TEMPLATE, fact, source);

    if (payload_res < 0 || payload_res >= (int)payload_size) {
        (void)fprintf(stderr, "%s:%d: Failed to compose payload\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Finally, compose the entire request to be sent to the correct Discord server/channel.

    int request_res = snprintf(request, MAX_REQUEST_SIZE, D_POST_REQUEST_TEMPLATE, CHANNEL_ID, hostname, api_key, (int)strlen(payload), payload);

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

    // =====
    // Parse all the headers once all of them have been received.

    size_t header_count = 0U;
    bool status_line_accepted = false;

    while (header_count < MAX_HEADERS_COUNT && strncmp(*current_pos, line_break, strlen(line_break)) != 0) {
        char *line_end = strstr(*current_pos, line_break);

        // NOTE: Make sure the end of the header line can be found before validating it, otherwise it is malformed.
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

    // =====
    // Per Coding Standards, all loops are limited so validate that all headers were received.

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

    // =====
    // Parse chunks individually as they are received.

    size_t chunks_count = 0;

    while (chunks_count < MAX_CHUNKS_COUNT && strncmp(*current_pos, zero_chunk, strlen(zero_chunk)) != 0) {
        char *size_line_end = strstr(*current_pos, line_break);

        // NOTE: If we are missing some of the chunk size, return early and wait for more data before proceeding.
        if (size_line_end == NULL) {
            *missing_data = true;
            break;
        }

        // =====
        // Get the expected size of the received chunk for later validation.

        *size_line_end = '\0';
        errno = 0;

        char *end;
        long chunk_size = strtol(*current_pos, &end, 16);

        if (chunk_size < 0) {
            (void)fprintf(stderr, "%s:%d: Invalid chunk size: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        if (end == *current_pos || *end != '\0' || errno == ERANGE) {
            (void)fprintf(stderr, "%s:%d: Failed to parse chunk size: %s\n", __FILE__, __LINE__, *current_pos);
            return -1;
        }

        size_t chunk_len = (size_t)chunk_size;

        // =====
        // Make sure we have the full chunk available to validate it.

        *size_line_end = '\r';

        char *chunk_data_start = size_line_end + strlen(line_break);
        size_t available_data = (size_t)(received_end - chunk_data_start);

        // NOTE: If we are missing data from this chunk, return early and wait for more before proceeding.
        if (available_data < chunk_len + (size_t)strlen(line_break)) {
            *missing_data = true;
            break;
        }
        else if (strncmp((size_line_end + strlen(line_break) + chunk_len), line_break, strlen(line_break)) == 0) {
            *current_pos = size_line_end + strlen(line_break);
            (*current_pos)[chunk_len] = '\0';

            size_t payload_len = strlen(payload);

            if (chunk_len >= (MAX_RECV_PAYLOAD_SIZE - payload_len)) {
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

    // =====
    // Per Coding Standards, all loops are limited so validate that all chunks were received.

    if (chunks_count == MAX_CHUNKS_COUNT && strncmp(*current_pos, zero_chunk, strlen(zero_chunk)) != 0) {
        (void)fprintf(stderr, "%s:%d: Exceeded maximum number of chunks (%d)\n", __FILE__, __LINE__, (int)MAX_CHUNKS_COUNT);
        return -1;
    }

    return 0;
}

int verify_end_of_data(const char *current_pos, const char *line_break, const char *zero_chunk, bool *missing_data, const char *received_end) {
    if (current_pos == NULL || line_break == NULL || zero_chunk == NULL || missing_data == NULL || received_end == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for verify_end_of_data\n", __FILE__, __LINE__);
        return -1;
    }

    // =====
    // Even though all headers and payload/chunks have been validated, make sure the end of the received data is not malformed.

    size_t available_data = (size_t)(received_end - current_pos);

    if (available_data < (size_t)(strlen(zero_chunk) + strlen(line_break))) {
        *missing_data = true;
    }
    else if (strncmp((current_pos + strlen(zero_chunk)), line_break, strlen(line_break)) == 0) {
        // NOTE: We could return 0 here, but for consistency with the rest of the code base, do nothing instead and return at the end.
    }
    else {
        (void)fprintf(stderr, "%s:%d: Expected end of payload but did not find it\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/* ===== PRIVATE FUNCTIONS ================================================== */

/**
 * @brief Validates one HTTP header line, accepting the status line first and then checking header fields.
 * @param[in] header_line Null-terminated header or status line to validate.
 * @param[in,out] status_line_accepted Set to true once the status line has been accepted.
 * @param[out] is_json_response Set to true if the response is JSON.
 * @param[out] is_chunked Set to true if the response uses chunked transfer encoding.
 * @return 0 if the line is valid, -1 otherwise.
 */
static int validate_header(const char *header_line, bool *status_line_accepted, bool *is_json_response, bool *is_chunked) {
    // NOTE: HTTP/1.X status line is different from HTTP/2 status line --> For now, only HTTP/1.1 is supported.

    assert(header_line != NULL);
    assert(status_line_accepted != NULL);
    assert(is_json_response != NULL);
    assert(is_chunked != NULL);

    // =====
    // NOTE: Validate the status line first as it should always be the first one.

    if (*status_line_accepted == false) {
        if (strchr(header_line, ':') != NULL) {
            (void)fprintf(stderr, "%s:%d: Expected status line but found header line: '%s'\n", __FILE__, __LINE__, header_line);
            return -1;
        }

        if (validate_status_line(header_line) != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid status line: '%s'\n", __FILE__, __LINE__, header_line);
            return -1;
        }

        *status_line_accepted = true;

        return 0;
    }

    // =====
    // Make sure all the other non-status header lines are initially valid.

    if (strchr(header_line, ':') == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid header line: '%s'\n", __FILE__, __LINE__, header_line);
        return -1;
    }
    else if (strlen(header_line) >= MAX_HEADER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Header line exceeds maximum length of %d characters: '%s'\n", __FILE__, __LINE__, (int)(MAX_HEADER_SIZE - 1), header_line);
        return -1;
    }

    // =====
    // Since header field names and values (that this program cares about) are case-insensitive, lowercase them.

    char lowercase_header_line[MAX_HEADER_SIZE] = {0};
    int current_char = 0;

    while (header_line[current_char] != '\0' && current_char < (int)(sizeof(lowercase_header_line) - 1)) {
        lowercase_header_line[current_char] = (char)tolower((unsigned char)header_line[current_char]);
        current_char++;
    }

    lowercase_header_line[current_char] = '\0';

    // =====
    // Split the header line into field name and value for separate validation.

    char *colon_pos = strchr(lowercase_header_line, ':');
    char *value_start_pos = NULL;
    char *value_end_pos = NULL;

    for (int i = 1; i < (int)strlen(colon_pos); i++) {
        if (isspace((unsigned char)colon_pos[i])) {
            continue;
        }
        else if (value_start_pos == NULL) {
            value_start_pos = (char *)(colon_pos + i);
        }

        value_end_pos = (char *)(colon_pos + i);
    }

    if (value_start_pos == NULL || value_end_pos == NULL) {
        (void)fprintf(stderr, "%s:%d: Failed to find value in header line: '%s'\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    value_end_pos[1] = '\0';

    const int value_len = (int)(value_end_pos - value_start_pos);

    // =====
    // Validate the header field values based on expected/necessary header field names (for this program).

    static const char *content_type = "content-type:";
    static const char *transfer_encoding = "transfer-encoding:";
    static const char *content_length = "content-length:";

    if (strncmp(lowercase_header_line, content_type, strlen(content_type)) == 0) {
        static const char *app_json = "application/json";
        static const char *app_json_utf8 = "application/json; charset=utf-8";
        const char *content_type_value = value_end_pos - value_len;

        if (strcmp(content_type_value, app_json) != 0 && strcmp(content_type_value, app_json_utf8) != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid Content-Type value: '%s'\n", __FILE__, __LINE__, content_type_value);
            return -1;
        }

        *is_json_response = true;
    }
    else if (strncmp(lowercase_header_line, transfer_encoding, strlen(transfer_encoding)) == 0) {
        static const char *chunked = "chunked";
        const char *transfer_encoding_value = value_end_pos - value_len;

        if (strcmp(transfer_encoding_value, chunked) != 0) {
            (void)fprintf(stderr, "%s:%d: Invalid Transfer-Encoding value: '%s'\n", __FILE__, __LINE__, transfer_encoding_value);
            return -1;
        }

        *is_chunked = true;
    }
    else if (strncmp(lowercase_header_line, content_length, strlen(content_length)) == 0) {
        (void)fprintf(stderr, "%s:%d: Content-Length header is not supported yet\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}

/**
 * @brief Validates that an HTTP status line is HTTP/1.1 with a 200 OK status code.
 * @param[in] header_line Null-terminated status line to validate.
 * @return 0 if the status line is valid, -1 otherwise.
 */
static int validate_status_line(const char *header_line) {
    // NOTE: HTTP/1.X status line is different from HTTP/2 status line --> For now, only HTTP/1.1 is supported.

    assert(header_line != NULL);

    // =====
    // Validate the HTTP version.

    static const char *http_version = "HTTP/1.1 ";

    if (strncmp(header_line, http_version, strlen(http_version)) != 0) {
        (void)fprintf(stderr, "%s:%d: Invalid HTTP version in status line: '%s'\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    // =====
    // Validate the status code.

    static const int status_code_ok = 200;
    static const int status_code_length = 3;
    const char *current_pos = header_line + strlen(http_version);

    errno = 0;

    char *end;
    long status_code = strtol(current_pos, &end, 10);

    if (end == current_pos || (end - current_pos) != status_code_length || *end != ' ' || errno == ERANGE || status_code < 0) {
        (void)fprintf(stderr, "%s:%d: Invalid status code in status line: '%s'\n", __FILE__, __LINE__, header_line);
        return -1;
    }

    if ((size_t)status_code != status_code_ok) {
        (void)fprintf(stderr, "%s:%d: Received non-200 status code: %ld: '%s'\n", __FILE__, __LINE__, status_code, current_pos);
        return -1;
    }

    current_pos = end + 1;

    return 0;
}
