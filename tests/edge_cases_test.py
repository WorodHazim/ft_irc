#!/usr/bin/env python3
import os
import socket
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SERVER = os.path.join(ROOT, "ircserv")
PORT = 16668
PASSWORD = "pass123"


def recv_available(sock, timeout=0.2):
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
    return b"".join(chunks).decode("utf-8", errors="replace")


def wait_for(sock, expected, timeout=2.0):
    deadline = time.time() + timeout
    data = ""
    while time.time() < deadline:
        data += recv_available(sock)
        if expected in data:
            return data
    raise AssertionError("Expected %r, got %r" % (expected, data))


def send_line(sock, line):
    sock.sendall((line + "\r\n").encode())


def connect():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.settimeout(2)
    sock.connect(("127.0.0.1", PORT))
    return sock


def register(sock, nick):
    sock.sendall((
        "PASS %s\r\nNICK %s\r\nUSER %s 0 * :%s User\r\n"
        % (PASSWORD, nick, nick, nick)
    ).encode())
    wait_for(sock, " 376 %s " % nick)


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

        guest = connect()
        clients.append(guest)
        send_line(guest, "CAP LS 302")
        wait_for(guest, " CAP * LS :")
        send_line(guest, "JOIN #nope")
        wait_for(guest, " 451 * ")
        send_line(guest, "PASS wrong")
        wait_for(guest, " 464 * ")
        guest.close()
        clients.remove(guest)

        owner = connect()
        member = connect()
        third = connect()
        clients.extend([owner, member, third])
        register(owner, "Owner")
        register(member, "Member")
        register(third, "Third")

        duplicate = connect()
        clients.append(duplicate)
        send_line(duplicate, "PASS pass123")
        send_line(duplicate, "NICK owner")
        wait_for(duplicate, " 433 * owner ")
        duplicate.close()
        clients.remove(duplicate)

        send_line(owner, "JOIN #Modes")
        wait_for(owner, " 366 Owner #Modes ")
        send_line(member, "JOIN #modes")
        wait_for(member, " 366 Member #Modes ")
        wait_for(owner, ":Member!Member@localhost JOIN :#Modes")

        send_line(owner, "MODE #modes +it")
        wait_for(member, "MODE #Modes +it")

        send_line(member, "TOPIC #modes :blocked")
        wait_for(member, " 482 Member #Modes ")

        send_line(owner, "MODE #modes +o Member")
        wait_for(member, "MODE #Modes +o Member")
        send_line(member, "TOPIC #MODES :allowed")
        wait_for(owner, "TOPIC #Modes :allowed")

        send_line(owner, "MODE #modes -i+kl secret 2")
        wait_for(member, "MODE #Modes -i+kl secret 2")

        send_line(third, "JOIN #modes wrong")
        wait_for(third, " 475 Third #Modes ")
        send_line(third, "JOIN #modes secret")
        wait_for(third, " 471 Third #Modes ")

        send_line(owner, "MODE #modes")
        mode_reply = wait_for(owner, " 324 Owner #Modes ")
        if "+tkl" not in mode_reply or "secret 2" not in mode_reply:
            raise AssertionError("Unexpected MODE query reply: %r" % mode_reply)

        send_line(owner, "PRIVMSG member :case insensitive nick")
        wait_for(member, "PRIVMSG Member :case insensitive nick")

        # Unexpected socket close should be broadcast as QUIT.
        member.close()
        clients.remove(member)
        wait_for(owner, "QUIT :Connection closed")

        # Input-buffer abuse disconnects only that client.
        abuser = connect()
        clients.append(abuser)
        register(abuser, "Abuser")
        abuser.sendall(b"A" * 9000)
        time.sleep(0.4)
        try:
            abuser.sendall(b"more")
            closed = (abuser.recv(1) == b"")
        except OSError:
            closed = True
        if not closed:
            raise AssertionError("Oversized input client was not disconnected")
        abuser.close()
        clients.remove(abuser)

        send_line(owner, "PING :alive-after-abuse")
        wait_for(owner, "PONG :alive-after-abuse")

        print("PASS: registration errors, CAP, case-insensitive names, combined"
              " modes, topic permissions, key/limit modes, disconnect cleanup,"
              " and input-buffer protection")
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
