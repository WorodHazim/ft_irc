#!/usr/bin/env python3
import os
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SERVER = os.path.join(ROOT, "ircserv")
PORT = 16667
PASSWORD = "pass123"


def recv_available(sock, timeout=0.5):
    sock.settimeout(timeout)
    chunks = []
    while True:
        try:
            data = sock.recv(4096)
        except socket.timeout:
            break
        if not data:
            break
        chunks.append(data)
        if len(data) < 4096:
            # Give queued replies a tiny chance to arrive together.
            time.sleep(0.03)
    return b"".join(chunks).decode("utf-8", errors="replace")


def send_line(sock, line):
    sock.sendall((line + "\r\n").encode())


def wait_for_text(sock, expected, timeout=2.0):
    deadline = time.time() + timeout
    collected = ""
    while time.time() < deadline:
        collected += recv_available(sock, 0.15)
        if expected in collected:
            return collected
    raise AssertionError("Expected %r, received %r" % (expected, collected))


def connect_client():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(2)
    sock.connect(("127.0.0.1", PORT))
    return sock


def register(sock, nick, fragmented=False):
    payload = (
        "PASS %s\r\nNICK %s\r\nUSER %s 0 * :%s User\r\n"
        % (PASSWORD, nick, nick, nick)
    ).encode()
    if fragmented:
        split_points = [4, 11, 23, len(payload)]
        start = 0
        for end in split_points:
            sock.sendall(payload[start:end])
            start = end
            time.sleep(0.05)
    else:
        sock.sendall(payload)
    wait_for_text(sock, " 001 %s " % nick)


def main():
    subprocess.check_call(["make", "-C", ROOT], stdout=subprocess.DEVNULL)
    server = subprocess.Popen(
        [SERVER, str(PORT), PASSWORD],
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )

    clients = []
    try:
        time.sleep(0.25)
        if server.poll() is not None:
            out, err = server.communicate(timeout=1)
            raise RuntimeError("Server exited early:\n%s\n%s" % (out, err))

        maram = connect_client()
        hiba = connect_client()
        worod = connect_client()
        clients.extend([maram, hiba, worod])

        register(maram, "maram", fragmented=True)
        register(hiba, "hiba")
        register(worod, "worod")

        send_line(maram, "JOIN #team")
        wait_for_text(maram, " JOIN :#team")

        send_line(hiba, "JOIN #team")
        wait_for_text(hiba, " 366 hiba #team ")
        wait_for_text(maram, ":hiba!hiba@localhost JOIN :#team")

        send_line(maram, "PRIVMSG #team :hello team")
        wait_for_text(hiba, "PRIVMSG #team :hello team")

        send_line(maram, "MODE #team +i")
        wait_for_text(hiba, "MODE #team +i")

        send_line(worod, "JOIN #team")
        wait_for_text(worod, " 473 worod #team ")

        send_line(maram, "INVITE worod #team")
        wait_for_text(worod, "INVITE worod :#team")

        send_line(worod, "JOIN #team")
        wait_for_text(worod, " 366 worod #team ")

        send_line(maram, "KICK #team worod :test kick")
        wait_for_text(worod, "KICK #team worod :test kick")

        send_line(hiba, "NOTICE maram :notice works")
        wait_for_text(maram, "NOTICE maram :notice works")

        send_line(hiba, "QUIT :bye")
        wait_for_text(maram, ":hiba!hiba@localhost QUIT :bye")

        # The remaining client must still work after another client quits.
        send_line(maram, "PING :still-alive")
        wait_for_text(maram, "PONG :still-alive")

        print("PASS: networking, fragmented input, registration, channels,"
              " messaging, modes, invite, kick, notice, and quit")
        return 0
    finally:
        for client in clients:
            try:
                client.close()
            except OSError:
                pass
        server.terminate()
        try:
            server.wait(timeout=2)
        except subprocess.TimeoutExpired:
            server.kill()
            server.wait(timeout=2)

        stdout = server.stdout.read() if server.stdout else ""
        stderr = server.stderr.read() if server.stderr else ""
        if stdout:
            print("--- server stdout ---")
            print(stdout)
        if stderr:
            print("--- server stderr ---", file=sys.stderr)
            print(stderr, file=sys.stderr)


if __name__ == "__main__":
    sys.exit(main())
