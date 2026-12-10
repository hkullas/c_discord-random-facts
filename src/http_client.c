/**
 * @file http_client.h
 */

#include "http_client.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "tcp_client.h"

#define MAX_HOSTNAME_SIZE 128
#define MAX_USER_PROMPT_SIZE 64
#define MAX_PAYLOAD_SIZE 1024
#define MAX_STATUS_CODE_SIZE 4
#define MAX_STATUS_MESSAGE_SIZE 64
#define MAX_HEADER_COUNT 16
#define MIN_HEADER_COUNT 2

static const char POST_REQUEST_TEMPLATE[] =
    "HTTP/1.1 200 OK\r\n"
    // "POST /v1/models/gemini-3.1-flash-lite:generateContent HTTP/1.1\r\n"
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
                    "\"source_url\":{\"type\":\"STRING\"}"
                "},"
                "\"required\":[\"fact\",\"identifier\",\"source_url\"]"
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

static int parse_headers(char *response);
static int validate_status_line(void);
static int validate_header(void);
static int parse_payload(void);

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

int parse_http_response(char *response) {
    if (response == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for parse_http_response\n", __FILE__, __LINE__);
        return -1;
    }

    char separator[] = "\r\n\r\n";
    char *payload = strstr(response, separator) + strlen(separator);

    if (payload == NULL) {
        (void)fprintf(stderr, "%s:%d: Failed to find payload separator in HTTP response\n", __FILE__, __LINE__);
        return -1;
    }

    if (parse_headers(response) != 0) {
        (void)fprintf(stderr, "%s:%d: Failed to parse HTTP headers\n", __FILE__, __LINE__);
        return -1;
    }

    // TODO: Parse the payload to extract the fact, identifier, and source URL
    (void)parse_payload();

    return 0;
}

/**
 * @brief Creates the hostname for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] hostname Pointer to a char array where the hostname will be stored.
 * @param[in] address Pointer to a char array containing the address.
 * @param[in] port Pointer to a char array containing the port.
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
 * @brief Creates the user prompt for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] user_prompt Pointer to a char array where the user prompt will be stored.
 * @param[in] subject Pointer to a char array containing the subject.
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
 * @brief Creates the payload for the HTTP request.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in,out] payload Pointer to a char array where the payload will be stored.
 * @param[in,out] payload_size Pointer to an integer where the size of the payload will be stored.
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
 * @brief Parses the HTTP headers from the response.
 * If error occurs, an error message is printed to stderr.
 *
 * @param[in] response Pointer to a char array containing the HTTP response.
 *
 * @return 0 on success, -1 on error.
 */
static int parse_headers(char *response) {
    assert(response != NULL);

    if (strncmp(response, "HTTP", 4) != 0) {
        (void)fprintf(stderr, "%s:%d: Invalid HTTP status line:\n%s\n", __FILE__, __LINE__, response);
        return -1;
    }

    char *status_code = strstr(response, " ") + 1;

    status_code[MAX_STATUS_CODE_SIZE - 1] = '\0';
    response = status_code + strlen(status_code) + 1;

    char *status_message = response;
    char *headers = strchr(response, '\r');

    if (headers == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid HTTP response:\n%s\n", __FILE__, __LINE__, response);
        return -1;
    }

    char line_end[] = "\r\n";

    *headers = '\0';
    headers = headers + strlen(line_end);

    if (strcmp(status_code, "200") != 0) {
        (void)fprintf(stderr, "%s:%d: HTTP request failed: %s: %s\n", __FILE__, __LINE__, status_code, status_message);
        return -1;
    }

    int header_line = 1;

    while (strncmp(headers, line_end, 2) != 0 && header_line < MAX_HEADER_COUNT) {
        //

        headers = strstr(headers, line_end) + strlen(line_end);

        header_line++;
    }

    return 0;
}

/** */
static int validate_status_line(void) {
    //

    return 0;
}

/** */
static int validate_header(void) {
    //

    return 0;
}

/** */
static int parse_payload(void) {
    //

    return 0;
}
