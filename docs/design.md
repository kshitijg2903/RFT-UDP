# 🧩 System Design — Reliable File Transfer (RFT-UDP)

## 1. Overview

The RFT-UDP system implements a lightweight, reliable transport protocol over UDP.  
It mimics TCP-like reliability, sequencing, and congestion control, but is modular and observable — allowing controlled loss simulation and retransmission logic inspection.

It consists of two executables:
- `rft-client`: reads file data, fragments it, and transmits packets with reliability logic.
- `rft-server`: receives packets, acknowledges them, and reconstructs the file.

---

## 2. Architectural Overview

### High-Level Flow
+-----------+ UDP +-----------+
| RFT-Client| <--------------> | RFT-Server|
+-----------+ +-----------+
│ │
│ DATA(seq) │
│ ─────────────────────────────>│
│<──────────────────────────────│
│ ACK + SACK │
│ │
│──── Retransmit missing ───────>│
│ │
│<──── Transfer Complete (FIN)───│

yaml
Copy code

---

## 3. Core Modules

### 3.1 Client-Side (`src/client`)
| File | Responsibility |
|------|----------------|
| `client_main.cpp` | Initializes sender, parses CLI arguments, and starts transfer. |
| `sender.cpp` | Handles segmentation, timers, retransmission, RTT estimation, congestion control. |
| `congestion.h` | Implements additive-increase/multiplicative-decrease (AIMD). |
| `timers.h` | Schedules retransmission and RTT timers asynchronously. |

**Data Flow:**  
File → Segment (MSS-sized) → Packetize → Send via UDP → Await ACK → Retransmit if timeout or loss → Send FIN.

---

### 3.2 Server-Side (`src/server`)
| File | Responsibility |
|------|----------------|
| `server_main.cpp` | Initializes UDP listener, handles incoming packets. |
| `receiver.cpp` | Buffers out-of-order data, writes in-order chunks to disk. |
| `reassembler.h` | Handles contiguous write ordering and SACK info generation. |

**Logic:**  
Maintain `next_expected_seq`.  
If packet arrives out-of-order → store in buffer → send selective ACKs.  
If contiguous block formed → write to file → update window.

---

### 3.3 Common Modules (`src/common`)
| File | Responsibility |
|------|----------------|
| `packet.h` | Defines packet structure (`hdr`, `payload`, serialization/deserialization). |
| `constants.h` | Configuration values (MSS, timeouts, window size). |
| `util.h` | Logging, time utilities (`now_ms`, `logMessage`). |
| `logger.cpp` | Thread-safe logging to console/file in `[INFO]/[WARN]/[ERROR]` format. |

---

## 4. Reliability Components

| Mechanism | Purpose |
|------------|----------|
| **Sliding Window** | Allows multiple in-flight packets. ACKs advance window. |
| **SACK (Selective Acknowledgment)** | Prevents unnecessary retransmission. |
| **RTT Estimation + RTO Calculation** | Smoothed RTT (SRTT) with exponential weighting. |
| **Timers** | One per outstanding packet; triggers retransmit on expiry. |
| **Retransmission Cap** | Stops transfer after `MAX_RETRIES` to prevent infinite resend loops. |
| **Congestion Control** | AIMD: increase CWND on ACK, halve it on loss. |

---

## 5. Execution Flow

### Client
1. Open file, compute size, set up UDP socket (non-blocking).
2. Start sending chunks (`send_next_chunks()`).
3. For each packet:
   - Log send time, sequence number.
   - Start retransmission timer.
4. When ACKs received:
   - Mark acknowledged chunks.
   - Update RTT and CWND.
5. On timeout → retransmit.
6. When all data ACKed → send FIN → exit.

### Server
1. Start UDP listener on port.
2. For each DATA packet:
   - Store in reassembly buffer.
   - Send ACK + SACK ranges.
   - Write contiguous blocks.
3. On FIN → close file, log transfer complete.

---

## 6. Configuration (Tunables)

| Parameter | Default | Description |
|------------|----------|-------------|
| `MSS` | 1136 bytes | Max segment size per packet |
| `SEND_WINDOW_SIZE` | 64 | Number of unacked packets allowed |
| `RTO_INIT` | 300 ms | Initial retransmission timeout |
| `MAX_RETRIES` | 10 | Max retransmissions before abort |
| `CLIENT_SOCKET_TIMEOUT_MS` | 100 | Poll timeout for select loop |

---

## 7. Error & Loss Handling

- **Loss detection:** Timer expiry or duplicate ACKs.  
- **Delay simulation:** Controlled by Python proxy / netem.  
- **Abort condition:** Exceeding retry limit triggers clean shutdown with error message.  
- **Logging:**  
  - `[INFO]` → normal data events  
  - `[WARN]` → retransmissions  
  - `[ERROR]` → exceeded retries or socket/file errors  

---

## 8. Design Choices and Rationale

| Design Choice | Reason |
|----------------|--------|
| UDP + custom reliability | Simplicity and full visibility for educational networking experiments. |
| JSON-like structured logs | Easy for post-processing or plotting. |
| Modular sender/receiver classes | Enables unit testing of timers and congestion separately. |
| Event-driven retransmission | Avoids busy waiting and keeps CPU usage low. |
| Selective ACKs | Reduces redundant retransmissions in high-loss environments. |

---

## 9. Limitations and Future Work

- No congestion avoidance phase (slow start is simplified).  
- No multi-connection or flow multiplexing.  
- Out-of-order buffer size is fixed.  
- No adaptive pacing or delay-based congestion detection.

**Future Enhancements:**
- Implement delay-based CC (e.g., Vegas or BBR).
- Support parallel file transfers.
- Add JSON telemetry output for visualization.

---

## 10. Summary

The RFT-UDP design demonstrates **transport-layer reliability** over an unreliable medium using modern modular C++ constructs.  
It bridges **academic clarity** (explicit protocol logic) with **developer realism** (non-blocking I/O, structured logging, docker/netem testing).

---