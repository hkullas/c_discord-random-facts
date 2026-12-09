#!/usr/bin/env python3

# Only for simple testing purposes. NOT intended for production use.
# It echoes back exactly what it receives (UTF-8 only!), prepended with the length of the entire framed reply in bytes and a semicolon.
# It treats each received chunk as a message, so if a message is split across multiple chunks, it will be echoed back in parts;
# or if multiple messages are received in a single chunk, they will be echoed back together.

import socket

HOST = "127.0.0.1"
PORT = 8000
MAX_BUFFER_SIZE = 1024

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

                        print("\n---")
                        # print(f"Length in bytes: {len(data)}")
                        # print(f"Bytes in hex: {data.hex(" ")}")
                        print(f"Received: {data.decode()}")

                        echo_len = len(str(len(data))) + 1 + len(data)
                        echo = f"{echo_len};{data.decode()}".encode()

                        client.sendall(echo)

                    print(f"\nDisconnected: {address}")
                print(f"\nListening on {HOST}:{PORT}")
        except KeyboardInterrupt:
            print("\nShutting down the server.")

if __name__ == "__main__":
    main()
