# Merge Report

## Sources merged

- Worod: non-blocking TCP server, one central `poll()` loop, client acceptance, per-client input/output buffers, partial read/write handling, buffer limits, and connection cleanup.
- Hiba: IRC line aggregation and parser (`Message`, `Parser::extractLine`, `Parser::parseLine`, command normalization).
- Maram: client/channel/server state, command routing, numeric replies, registration, messaging, channel operations, and modes.

## Conflicts resolved

- Removed empty duplicate `Server`, `CommandHandler`, and `main` files from Hiba's branch.
- Kept one parser implementation and moved it into the common `include/` and `src/` layout.
- Chose Maram's state-based `Client`/`Channel` model instead of Hiba's direct-socket broadcasting model, because all writes must go through the server's `poll()`/output-buffer layer.
- Removed direct socket writes from channel logic.
- Connected accepted file descriptors to `ServerState` and routed parsed `Message` objects through `CommandRouter`.
- Converted command results into queued per-client output handled through `POLLOUT`.
- Added cleanup for explicit `QUIT`, unexpected disconnects, read/write errors, and buffer-limit violations.
- Added case-insensitive nickname and channel lookup.
- Added minimal `CAP` support and a welcome/MOTD sequence for standard IRC client compatibility.
- Added `NOTICE` and combined channel mode parsing.
- Cleaned duplicate methods, duplicate assignments, headers, naming, indentation, and Makefile paths.

## Validation completed

- Builds with `c++ -Wall -Wextra -Werror -std=c++98`.
- A second `make` performs no relinking.
- Exactly one `poll()` call exists.
- `recv()` and `send()` are only called from `Server.cpp` after poll events.
- All `fcntl()` calls use the macOS-authorized form: `fcntl(fd, F_SETFL, O_NONBLOCK)`.
- Integration tests passed for fragmented input, registration, channels, private/channel messaging, invite, kick, topic, modes, notice, and quit.
- Edge-case tests passed for authentication errors, duplicate case-insensitive nicknames, combined modes, key/user-limit enforcement, unexpected disconnect cleanup, and input-buffer protection.
- AddressSanitizer and UndefinedBehaviorSanitizer test runs completed without reported memory or undefined-behavior errors.

## Before final 42 submission

- Confirm the exact three 42 logins in the first README line.
- Run the tests once on the team's target macOS/Linux evaluation machine.
- Test with the team's chosen reference IRC client and record its name in the README.
- Every team member should be able to explain the code they submit.
