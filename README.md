# Pub-Sub System using TCP and `poll()`

## Overview
This project implements a strict Publisher-Subscriber messaging model over persistent TCP connections.
A single **Broker** process concurrently handles multiple clients using `poll()`, including:
- 2 Publishers (`PUB1`, `PUB2`)
- 3 Subscribers (`SUB1`, `SUB2`, `SUB3`)

The Broker receives publisher messages, parses them, and forwards each message only to subscribers that match hard-coded topic routing rules.

## Architecture
- **Broker (`broker.c`)**
  - Runs a TCP server on port `8080`
  - Uses `poll()` to multiplex I/O across connected sockets
  - Registers clients through an `INIT:<CLIENT_ID>` handshake
  - Routes messages based on fixed topic-to-subscriber mapping

- **Publisher (`publisher.c`)**
  - Connects to broker at `127.0.0.1:8080`
  - Sends initialization handshake once
  - Sends periodic topic messages in a strict, deterministic schedule

- **Subscriber (`subscriber.c`)**
  - Connects to broker at `127.0.0.1:8080`
  - Sends initialization handshake once
  - Continuously receives and prints routed messages

## Requirements
- OS: Linux/Unix-like system (POSIX sockets + `poll()`)
- Compiler: `gcc`
- Network: localhost (`127.0.0.1`)

## Build Instructions
From the project directory, compile all three programs:

```bash
gcc broker.c -o broker
gcc publisher.c -o publisher
gcc subscriber.c -o subscriber
```

## Run Instructions
Use **6 terminals** total:
- 1 for Broker
- 3 for Subscribers
- 2 for Publishers

### 1) Start Broker (Terminal 1)
```bash
./broker
```

### 2) Start Subscribers (Terminals 2, 3, 4)
```bash
./subscriber SUB1
./subscriber SUB2
./subscriber SUB3
```

### 3) Start Publishers (Terminals 5, 6)
```bash
./publisher PUB1
./publisher PUB2
```

Run both publishers around the same time. Internal timing logic enforces an alternating schedule.

## Message Protocol
All messages are newline-delimited (`\n`) to safely handle TCP stream framing.

### Handshake (Client -> Broker)
Each client must register immediately after connection:

```text
INIT:<CLIENT_ID>\n
```

Examples:
- `INIT:PUB1\n`
- `INIT:SUB3\n`

### Publisher Payload (Publisher -> Broker)
Format:

```text
<publisher_id>:<topic>:<message_content>\n
```

Examples:
- `PUB1:sports:vkohli\n`
- `PUB1:weather:rainy\n`
- `PUB2:technology:cricket\n`

### Forwarded Payload (Broker -> Subscriber)
Broker strips publisher ID and forwards:

```text
<topic>:<message_content>\n
```

Examples:
- `sports:vkohli\n`
- `technology:cricket\n`

## Topic Routing Rules (Hard-Coded)
The broker forwards based on the topic:

- `sports` -> `SUB1`, `SUB3`
- `weather` -> `SUB1`
- `technology` -> `SUB2`, `SUB3`

## Publisher Timing Behavior
The publishers implement a repeating 10-second cycle with a 5-second offset:

- **PUB1** (every 10 seconds):
  - `PUB1:sports:vkohli`
  - `PUB1:weather:rainy`

- **PUB2**:
  - Sleeps 5 seconds after startup
  - Sends `PUB2:technology:cricket` every 10 seconds

This creates an alternating message pattern over time.

## Expected Runtime Output

### Broker sample logs
```text
Broker Server started on port 8080. Waiting for connections...
Registered client: SUB1
Registered client: SUB2
Registered client: SUB3
Registered client: PUB1
Registered client: PUB2
[BROKER] Received from PUB1 -> Topic: sports | Msg: vkohli
[BROKER] Received from PUB1 -> Topic: weather | Msg: rainy
[BROKER] Received from PUB2 -> Topic: technology | Msg: cricket
```

### Subscriber sample logs
`SUB1`:
```text
Connected to Broker as SUB1. Listening for messages...
Received -> sports:vkohli
Received -> weather:rainy
```

`SUB2`:
```text
Connected to Broker as SUB2. Listening for messages...
Received -> technology:cricket
```

`SUB3`:
```text
Connected to Broker as SUB3. Listening for messages...
Received -> sports:vkohli
Received -> technology:cricket
```

## Design Notes
- `poll()` enables one broker process to manage multiple active TCP sockets efficiently.
- Newline tokenization (`strtok(..., "\n")`) is used in broker/subscriber to process potentially concatenated TCP packets.
- Client identity is stored after handshake and used for routing decisions.
- Connections remain persistent; publishers and subscribers continuously run until terminated.

## Limitations
- Subscription routing is static (hard-coded, no dynamic subscribe/unsubscribe API).
- Message content parsing uses colon-delimited fields and single-token payload parsing in broker logic.
- No authentication, encryption, retries, or persistence.
- Designed for localhost lab simulation (not production-grade fault tolerance).

## Troubleshooting
- **`Bind failed` on broker**:
  - Port `8080` may already be in use. Stop conflicting process or change `PORT` in all files.

- **`Connection Failed` on clients**:
  - Ensure broker is running first.
  - Confirm clients connect to `127.0.0.1` and matching port.

- **No subscriber output**:
  - Check subscriber ID spelling (`SUB1`, `SUB2`, `SUB3`).
  - Check publisher IDs (`PUB1`, `PUB2`) and that publishers are actually sending.

- **Unexpected parsing behavior**:
  - Keep exact message format and include trailing newline.

## File Structure
```text
.
├── broker.c
├── publisher.c
├── subscriber.c
└── README.md
```

## Demo Checklist
1. Compile all binaries.
2. Start broker.
3. Start all subscribers.
4. Start both publishers.
5. Verify routing:
   - `sports` reaches `SUB1`, `SUB3`
   - `weather` reaches `SUB1`
   - `technology` reaches `SUB2`, `SUB3`
