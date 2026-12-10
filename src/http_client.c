/**
 * @file http_client.h
 */

#include "http_client.h"

#include <stdio.h>
#include <string.h>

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

static const char USER_PROMPT_TEMPLATE[] =
    "Generate a fact about the following subject: %s.";

int create_http_request(tcp_client_t *tcp_client, char *request, int *request_size) {
    if (tcp_client == NULL || request == NULL || request_size == NULL) {
        (void)fprintf(stderr, "%s:%d: Invalid parameters for create_http_request\n", __FILE__, __LINE__);
        return -1;
    }
    else if (*request_size < MIN_SEND_BUFFER_SIZE || *request_size > MAX_SEND_BUFFER_SIZE) {
        (void)fprintf(stderr, "%s:%d: Invalid message length for create_http_request\n", __FILE__, __LINE__);
        return -1;
    }

    // TODO: Move header related snprintf functions into a separate static function
    // ->

    int hostname_size = snprintf(NULL, 0, "%s:%s", tcp_client->hostname, tcp_client->port);

    if (hostname_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate hostname size\n", __FILE__, __LINE__);
        return -1;
    }

    char hostname[hostname_size + 1];

    if (snprintf(hostname, sizeof(hostname), "%s:%s", tcp_client->hostname, tcp_client->port) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create hostname\n", __FILE__, __LINE__);
        return -1;
    }

    const char *api_key = "YOUR_API_KEY"; // NOTE: Temporary value, replace with actual API key

    // <-
    // TODO: Move header related snprintf functions into a separate static function

    // TODO: Move payload related snprintf functions into a separate static function
    // ->

    const char *subject = "Space exploration"; // NOTE: Temporary value, replace with actual subject (= user input)

    int payload_size = snprintf(NULL, 0, PAYLOAD_TEMPLATE, SYSTEM_INSTRUCTION_TEMPLATE, USER_PROMPT_TEMPLATE);

    if (payload_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate payload size\n", __FILE__, __LINE__);
        return -1;
    }

    char payload[payload_size + 1];

    if (snprintf(payload, sizeof(payload), PAYLOAD_TEMPLATE, SYSTEM_INSTRUCTION_TEMPLATE, USER_PROMPT_TEMPLATE) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create payload\n", __FILE__, __LINE__);
        return -1;
    }

    // <-
    // TODO: Move payload related snprintf functions into a separate static function

    *request_size = snprintf(NULL, 0, POST_REQUEST_TEMPLATE, hostname, api_key, payload_size, payload);

    if (*request_size < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to calculate request size\n", __FILE__, __LINE__);
        return -1;
    }

    if (snprintf(request, (size_t)*request_size, POST_REQUEST_TEMPLATE, hostname, api_key, payload_size, payload) < 0) {
        (void)fprintf(stderr, "%s:%d: Failed to create HTTP request\n", __FILE__, __LINE__);
        return -1;
    }

    return 0;
}
