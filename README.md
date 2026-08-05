*This project has been created as part of the 42 curriculum by worodhazem, hiba, maram.*

# ft_irc

## Description

`ft_irc` is a C++98 IRC server that accepts multiple TCP clients through one non-blocking `poll()` event loop. It supports client registration, channels, private and channel messages, channel operators, and the mandatory operator commands and modes required by the project subject.

The merged architecture separates responsibilities:

- `Server`: sockets, non-blocking I/O, `poll()`, per-client input/output buffers, partial reads/writes, and connection cleanup.
- `Parser`: reconstructs complete lines and parses IRC prefix, command, and parameters.
- `ServerState`, `Client`, and `Channel`: maintain connected users and channel state.
- `CommandRouter`: dispatches parsed commands and produces outgoing messages without writing directly to sockets.

## Features

- IPv4 TCP server
- Multiple simultaneous clients
- One central `poll()` loop for listen, read, and write events
- Non-blocking listening and client sockets
- Partial packet aggregation and partial send handling
- Per-client input and output buffer limits
- Registration with `PASS`, `NICK`, and `USER`
- `PING` / `PONG`
- `JOIN`, `PART`, `QUIT`
- `PRIVMSG` and `NOTICE`
- `TOPIC`, `INVITE`, `KICK`
- Channel modes `i`, `t`, `k`, `o`, and `l`

## Instructions

Compile:

```bash
make
```

Run:

```bash
./ircserv <port> <password>
```

Example:

```bash
./ircserv 6667 pass123
```

Connect with netcat for protocol testing:

```bash
nc -C 127.0.0.1 6667
```

Then register:

```text
PASS pass123
NICK worod
USER worod 0 * :Worod Hazem
```

Clean build files:

```bash
make clean
make fclean
make re
```

## Testing

The `tests/integration_test.py` script starts the server, connects multiple clients, fragments registration data across TCP writes, joins a channel, sends channel messages, and checks operator behavior.

```bash
python3 tests/integration_test.py
```

## Resources

- The ft_irc project subject
- `man socket`, `man bind`, `man listen`, `man accept`
- `man poll`, `man recv`, `man send`, `man fcntl`
- RFC 1459 and RFC 2812 for IRC message structure and replies

AI was used to support code review, identify integration conflicts between branches, propose test cases, explain networking concepts, and assist with repetitive merge cleanup. The team remains responsible for understanding, reviewing, and validating all submitted code.
