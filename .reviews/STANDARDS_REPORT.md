# Standards Report

Repository: hkullas/c_discord-random-facts
Date and time: 2026-12-08 21:25:19 +02:00
Reviewed files: src/tcp_client.c, src/main.c, src/file_handler.c, inc/tcp_client.h, inc/file_handler.h

Coding standard: Return values must be checked and handled appropriately
Issue: read_api_key ignores the results of fclose and cleanup_api_key on several error paths. main also ignores cleanup's result after API-key reading or connection setup fails.
Improvements: Check and handle each cleanup and close result, including on error paths.

Coding standard: No dynamic memory allocation after initialization
Issue: create_and_connect_to_socket calls getaddrinfo, which allocates the address list at runtime.
Improvements: Avoid runtime allocation for address resolution, or revise the initialization design so address resolution occurs during initialization.