#!/usr/bin/env python3
"""
tcp.py

Usage:
  # start server (listens and echoes back message)
  python tcp.py server --host 0.0.0.0 --port 12345

  # run client (send a single message, receive echo, exit)
  python tcp.py client --host 127.0.0.1 --port 12345
"""

import argparse
import socket
import threading
import sys

BUFFER_SIZE = 4096
ENC = 'utf-8'


def handle_tcp_client(conn: socket.socket, addr):
    """Handle a single TCP client: receive a message and echo it back."""
    try:
        data = conn.recv(BUFFER_SIZE)
        if not data:
            print(f"[{addr}] Connection closed by client (no data).")
            return
        msg = data.decode(ENC, errors='replace')
        print(f"[{addr}] Received: {msg!r}")
        # Echo the same message back
        conn.sendall(data)
        print(f"[{addr}] Echoed message back.")
    except Exception as e:
        print(f"[{addr}] Error: {e}")
    finally:
        try:
            conn.close()
        except Exception:
            pass
        print(f"[{addr}] Connection closed.")


def tcp_server(host: str, port: int):
    """Start TCP server that accepts connections and echoes a received message."""
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind((host, port))
        s.listen()
        print(f"[SERVER] TCP listening on {host}:{port} ... (Ctrl-C to stop)")
        try:
            while True:
                conn, addr = s.accept()
                print(f"[SERVER] Accepted connection from {addr}")
                t = threading.Thread(target=handle_tcp_client, args=(conn, addr), daemon=True)
                t.start()
        except KeyboardInterrupt:
            print("\n[SERVER] Shutting down.")
        except Exception as e:
            print(f"[SERVER] Error: {e}")


def tcp_client(host: str, port: int):
    """Connect to TCP server, read message from stdin, send it, and print the echo."""
    msg = input("Enter message to send: ")
    data = msg.encode(ENC)
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        try:
            s.connect((host, port))
            s.sendall(data)
            print(f"[CLIENT] Sent {len(data)} bytes to {host}:{port}")
            # wait for echo
            echo = s.recv(BUFFER_SIZE)
            if not echo:
                print("[CLIENT] No response (server closed connection).")
            else:
                print(f"[CLIENT] Received echo: {echo.decode(ENC, errors='replace')!r}")
        except ConnectionRefusedError:
            print(f"[CLIENT] Connection refused by {host}:{port}")
        except Exception as e:
            print(f"[CLIENT] Error: {e}")


def main():
    parser = argparse.ArgumentParser(description="TCP echo server/client (single file).")
    sub = parser.add_subparsers(dest='mode', required=True)

    sparser = sub.add_parser('server', help='Run as server')
    sparser.add_argument('--host', default='0.0.0.0', help='Host to bind (default 0.0.0.0)')
    sparser.add_argument('--port', type=int, default=12345, help='Port to bind (default 12345)')

    cparser = sub.add_parser('client', help='Run as client')
    cparser.add_argument('--host', required=True, help='Server host to connect to')
    cparser.add_argument('--port', type=int, required=True, help='Server port to connect to')

    args = parser.parse_args()

    if args.mode == 'server':
        tcp_server(args.host, args.port)
    elif args.mode == 'client':
        tcp_client(args.host, args.port)
    else:
        parser.print_help()


if __name__ == '__main__':
    main()
