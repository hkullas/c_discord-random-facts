#!/usr/bin/env python3

# Only for simple testing purposes. NOT intended for production use.
# It replies, to all messages it receives, with the same chunked response.

import socket

HOST = "127.0.0.1"
PORT = 8000
MAX_BUFFER_SIZE = 4096

REPLY = \
    b"HTTP/1.1 200 OK\r\n" \
    b"Content-Type: application/json\r\n" \
    b"Transfer-Encoding: chunked\r\n" \
    b"\r\n" \
    b"38\r\n" \
    b"{\"fact\": \"The moon has moonquakes.\", \"identifier\": \"moon\r\n" \
    b"3d\r\n" \
    b"quakes\", \"source\": \"https://www.nasa.gov/feature/moonquakes\"}\r\n" \
    b"0\r\n" \
    b"\r\n"

def main():
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.settimeout(1.0)
        server.bind((HOST, PORT))
        server.listen()

        print(f"Listening on {HOST}:{PORT}")

        try:
            while True:
                try:
                    client, address = server.accept()
                except TimeoutError:
                    continue

                with client:
                    print(f"Connected: {address}")

                    while True:
                        try:
                            data = client.recv(MAX_BUFFER_SIZE)
                        except TimeoutError:
                            continue
                        except ConnectionAbortedError:
                            break

                        if not data:
                            break

                        client.sendall(REPLY)

                    print(f"Disconnected: {address}")
                print(f"Listening on {HOST}:{PORT}")
        except KeyboardInterrupt:
            print("Shutting down the server.")

if __name__ == "__main__":
    main()
