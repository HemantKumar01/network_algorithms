#!/usr/bin/env python3
"""
udp.py

Usage:
  # start server (prints message and client address, replies with current time)
  python udp.py server --host 0.0.0.0 --port 12346

  # run client (send a message, wait for server's time reply)
  python udp.py client --host 127.0.0.1 --port 12346
"""

import argparse
import socket
import sys
from datetime import datetime

BUFFER_SIZE = 4096
ENC = "utf-8"
RECV_TIMEOUT = 5.0  # seconds


def udp_server(host: str, port: int):
    """UDP server: prints received message and address, replies with current time string."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind((host, port))
        print(f"[SERVER] UDP listening on {host}:{port} ... (Ctrl-C to stop)")
        try:
            while True:
                data, addr = s.recvfrom(BUFFER_SIZE)
                if not data:
                    continue
                msg = data.decode(ENC, errors="replace")
                print(f"[{addr}] Received: {msg!r}")
                # prepare current time
                now = datetime.now().isoformat(sep=" ", timespec="seconds")
                payload = now.encode(ENC)
                s.sendto(payload, addr)
                print(f"[SERVER] Sent current time {now!r} to {addr}")
        except KeyboardInterrupt:
            print("\n[SERVER] Shutting down.")
        except Exception as e:
            print(f"[SERVER] Error: {e}")


def udp_client(host: str, port: int):
    """UDP client: send a message (input) to server and wait for time response."""
    msg = input("Enter message to send: ")
    data = msg.encode(ENC)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.settimeout(RECV_TIMEOUT)
        try:
            s.sendto(data, (host, port))
            print(f"[CLIENT] Sent {len(data)} bytes to {host}:{port}")
            resp, addr = s.recvfrom(BUFFER_SIZE)
            print(
                f"[CLIENT] Received reply from {addr}: {resp.decode(ENC, errors='replace')!r}"
            )
        except socket.timeout:
            print(f"[CLIENT] No response within {RECV_TIMEOUT} seconds.")
        except Exception as e:
            print(f"[CLIENT] Error: {e}")


def main():
    parser = argparse.ArgumentParser(description="UDP server/client in one file.")
    sub = parser.add_subparsers(dest="mode", required=True)

    sparser = sub.add_parser("server", help="Run as server")
    sparser.add_argument(
        "--host", default="0.0.0.0", help="Host to bind (default 0.0.0.0)"
    )
    sparser.add_argument(
        "--port", type=int, default=12346, help="Port to bind (default 12346)"
    )

    cparser = sub.add_parser("client", help="Run as client")
    cparser.add_argument("--host", required=True, help="Server host to send to")
    cparser.add_argument(
        "--port", type=int, required=True, help="Server port to send to"
    )

    args = parser.parse_args()

    if args.mode == "server":
        udp_server(args.host, args.port)
    elif args.mode == "client":
        udp_client(args.host, args.port)
    else:
        parser.print_help()


if __name__ == "__main__":
    main()
