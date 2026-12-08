# Standards Report  

Repository: hkullas/c_discord-random-facts  
Date and time: 2026-12-08 21:31:05 +02:00  
Reviewed files: src/tcp_client.c, src/main.c, src/file_handler.c, inc/tcp_client.h, inc/file_handler.h  

Coding standard: Return values must be checked and handled appropriately  
Issue: read_api_key ignores fclose and cleanup_api_key results on error paths. main ignores cleanup results after API-key reading or connection setup fails. setup_tcp_connection and create_and_connect_to_socket ignore WSACleanup results.  
Improvements: Check and handle each cleanup and close result, including on error paths.  

Coding standard: All loops must have a fixed upper-bound  
Issue: cleanup_api_key uses the caller-provided size as its loop bound, with no fixed maximum validated by the function.  
Improvements: Enforce a fixed maximum buffer size or otherwise ensure the loop bound is capped.  

Coding standard: No dynamic memory allocation after initialization  
Issue: create_and_connect_to_socket calls getaddrinfo, which allocates the address list at runtime.  
Improvements: Avoid runtime allocation for address resolution, or revise the initialization design so address resolution occurs during initialization.  