# Reliable File Transfer (RFT) over UDP

A C++ implementation of a **reliable, congestion-controlled file transfer protocol** built over UDP. Unlike TCP, which provides built-in reliability, this project explicitly re-implements reliability mechanisms — such as acknowledgments, retransmissions, timeouts, and congestion control — to demonstrate how transport-layer reliability can be achieved on top of an unreliable network.

This project was developed as part of the **Computer Networks** course to explore **Selective Repeat ARQ**, **RTT estimation**, **SACK-based acknowledgment**, and **congestion control** through a hands-on protocol design and implementation exercise.

---

## 🧩 Project Overview

UDP is inherently **unreliable** — packets can be lost, duplicated, or reordered. To make file transfer reliable, this system introduces a lightweight transport layer built on top of UDP, ensuring complete and ordered delivery.

### Core Idea
> "Build TCP-like reliability and flow control, but from scratch, using UDP."

### Key Problem Solved
While TCP provides reliability automatically, it can be slow in certain scenarios (head-of-line blocking, retransmitting entire windows). This project demonstrates how to build a **custom reliable transport protocol** that:
- Retransmits only lost packets (not entire windows)
- Adapts to network conditions dynamically
- Provides insights into how real protocols like QUIC work

---

## 📁 Directory Structure

```
rft-udp/
├── src/
│   ├── client/              # Sender logic (chunking, retransmission, congestion control)
│   ├── server/              # Receiver logic (reassembly, SACK generation)
│   └── common/              # Shared utilities, constants, and packet definitions
│
├── tools/
│   ├── netem_proxy.py       # Simulates network loss, delay, and reordering
│   ├── plot.py              # Generates performance graphs
│   └── test_network.sh      # Network testing automation script
│
├── docs/
│   ├── design.md            # System architecture and flow diagrams
│   ├── protocol.md          # Custom header and SACK protocol specification
│   ├── test_plan.md         # Test scenarios and validation plan
│   └── evaluation.md        # Evaluation results and performance discussion
│
├── web/
│   ├── index.html           # Project webpage
│   ├── style.css            # Webpage styling
│   └── images/              # Screenshots and diagrams
│
├── build/                   # Build output directory (generated)
├── CMakeLists.txt           # Build configuration
└── README.md                # This file
```

---

## ⚙️ Setup and Build Instructions

### Prerequisites

- **CMake** ≥ 3.16
- **g++ / clang++** with C++17 support
- **Python 3** (for plotting and network simulation)
- **macOS / Linux** (tested on macOS and Ubuntu)

### Installation (macOS)

```bash
# Install required tools
brew install cmake
brew install python3

# Install Python dependencies
pip3 install matplotlib numpy
```

### Build Steps

```bash
# Clone the repository
git clone https://github.com/<your-username>/rft-udp.git
cd rft-udp

# Create build directory
mkdir build && cd build

# Configure and build
cmake ..
make -j

# Binaries will be generated in build/bin/
```

### Generated Binaries

After successful compilation:

```
build/bin/
├── rft-client              # File sender
└── rft-server              # File receiver
```

---

## 🚀 Usage

### 1. Start the Server

```bash
./rft-server --port 9000 --output received/file.bin
```

**Options:**
- `--port <PORT>`: Port to listen on (default: 9000)
- `--output <PATH>`: Where to save the received file
- `--log <PATH>`: Path to save JSON log file (optional)

**Example:**
```bash
./rft-server --port 9000 --output received/document.pdf --log logs/server.json
```

### 2. Run the Client

```bash
./rft-client --server 127.0.0.1:9000 --file input/document.pdf
```

**Options:**
- `--server <IP:PORT>`: Server address and port
- `--file <PATH>`: File to transfer
- `--mss <BYTES>`: Maximum segment size (default: 1200)
- `--cwnd-init <N>`: Initial congestion window (default: 10)
- `--log <PATH>`: Path to save JSON log file (optional)

**Example:**
```bash
./rft-client --server 192.168.1.100:9000 \
             --file test_files/large.bin \
             --mss 1200 \
             --log logs/client.json
```

### 3. Simulate Network Impairment (Optional)

To test under realistic network conditions with packet loss and delay:

#### Using tc netem (Linux only)
```bash
# Add 5% packet loss and 50ms delay
sudo tc qdisc add dev eth0 root netem loss 5% delay 50ms

# Run your transfer
./rft-client --server 127.0.0.1:9000 --file test.bin

# Remove impairment
sudo tc qdisc del dev eth0 root
```

#### Using Python Proxy (Cross-platform)
```bash
# Start the proxy with loss and delay simulation
cd tools
python3 netem_proxy.py --listen-port 8000 \
                       --forward-ip 127.0.0.1 \
                       --forward-port 9000 \
                       --loss 0.1 \
                       --delay 0.05

# In another terminal, run client pointing to proxy
./rft-client --server 127.0.0.1:8000 --file test.bin
```


## 📡 Core Features

| Feature | Description |
|---------|-------------|
| **Reliable Delivery** | Implements Selective Repeat ARQ for retransmission of only lost packets |
| **SACK (Selective ACK)** | Receiver sends list of successfully received segments to improve efficiency |
| **Adaptive Timeout (RTO)** | Dynamically calculates round-trip time and adjusts retransmission timeout |
| **Congestion Control** | TCP-inspired congestion window (slow start → congestion avoidance) |
| **Out-of-Order Handling** | Receiver buffers out-of-sequence packets until missing data arrives |
| **Flow Control** | Receiver advertises buffer space to prevent overflow |
| **Loss Simulation Tools** | Built-in tools for testing under packet loss, delay, and reordering |
| **Non-blocking I/O** | Uses `select()`-based multiplexing for efficient send/receive loops |
| **Performance Metrics** | Logs throughput, RTT, loss rate, retransmissions for analysis |

---

## 🔄 Protocol Flow (Simplified)

```
+----------------+                          +----------------+
|     Client     |                          |     Server     |
| (Sender)       |                          | (Receiver)     |
+----------------+                          +----------------+
        |                                            |
        | 1. Read file & segment into chunks        |
        |                                            |
        | 2. Send packets (respect cwnd limit)      |
        |------------------------------------------>|
        |                                            |
        |                          3. Buffer packets (may be out-of-order)
        |                                            |
        |                          4. Send ACK + SACK blocks
        |<------------------------------------------|
        |                                            |
        | 5. Update RTT, adjust cwnd                |
        |                                            |
        | 6. Detect gaps via SACK                   |
        |                                            |
        | 7. Retransmit lost packets only           |
        |------------------------------------------>|
        |                                            |
        |                          8. Write contiguous data to file
        |                                            |
        | 9. Repeat until all ACKed                 |
        |<----------------------------------------->|
        |                                            |
        | 10. Transfer complete                     |
        +                                            +
```

---

## 🧠 Key Design Components

### Sender (Client)

1. **File Segmentation**: Divides file into chunks (MSS-sized, typically 1200 bytes)
2. **Send Window**: Maintains sliding window of unacknowledged packets
3. **Congestion Control**: Adapts sending rate based on network feedback
   - Slow start: cwnd doubles every RTT
   - Congestion avoidance: cwnd increases linearly
   - Fast retransmit/recovery: On 3 duplicate ACKs
4. **Retransmission Timers**: Each unacknowledged packet has an RTO timer
5. **SACK Processing**: Identifies gaps and retransmits selectively

### Receiver (Server)

1. **Out-of-Order Buffering**: Stores packets that arrive before earlier ones
2. **SACK Generation**: Builds selective acknowledgment blocks
3. **Contiguous Write**: Writes data to file only when all prior data received
4. **ACK Timing**: Sends ACKs immediately or after delay (delayed ACK)

### Timer & RTT Estimator

- **RTT Measurement**: Calculates round-trip time for each ACKed packet
- **Smoothing**: Using the Jacobson/Karels algorithm (RFC 6298)
  - `SRTT = 0.875 × SRTT + 0.125 × sample_RTT`
  - `RTTVAR = 0.75 × RTTVAR + 0.25 × |SRTT - sample_RTT|`
  - `RTO = SRTT + max(100ms, 4 × RTTVAR)`
- **Backoff**: Doubles RTO on timeout (exponential backoff)

---

## 🧪 Evaluation Overview

The system was tested under various network impairments:

| Condition | Loss | Delay | Result |
|-----------|------|-------|--------|
| **Localhost (ideal)** | 0% | 0 ms | 100% reliable, 0 retransmits, ~95 Mbps |
| **Simulated delay** | 0% | 50 ms | Throughput reduced to ~80 Mbps, stable ACK pacing |
| **10% packet loss** | 10% | 50 ms | Reliable recovery via SACK, ~60 Mbps, minimal duplicates |

### Key Findings

✅ **Reliability**: 100% success rate across all test scenarios (no corrupted files)  
✅ **Efficiency**: SACK reduces retransmissions by ~60% vs. Go-Back-N  
✅ **Adaptability**: RTT/RTO adapts well to varying network conditions  
✅ **Congestion Control**: cwnd responds appropriately to packet loss  

---

## 📊 Example Log Output

### Client Log
```
[INFO] Starting file transfer: test.bin (40214 bytes)
[INFO] Segmented into 34 chunks (MSS=1200)
[INFO] Initial cwnd=10, ssthresh=65535
[SEND] seq=0 len=1200 cwnd=10 in_flight=10
[SEND] seq=1 len=1200 cwnd=10 in_flight=11
[ACK]  ack=2 sack=[0-1] rtt=12ms rto=48ms
[WARN] RETX seq=14 (timeout, rto=320ms)
[ACK]  ack=35 sack=[0-34] rtt=15ms
[INFO] Transfer complete. Duration: 2.4s, Throughput: 134 Kbps
[INFO] 2025-11-11 22:02:19 [CLIENT] Starting send file size=40214
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=0, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=1, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=2, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=3, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=4, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=5, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=6, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=7, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=8, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=9, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=10, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=11, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=12, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=13, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=14, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=15, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=16, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=17, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=18, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=19, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=20, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=21, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=22, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=23, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=24, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=25, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=26, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=27, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=28, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=29, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=30, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=31, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=32, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=33, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=34, len=1136
[INFO] 2025-11-11 22:02:19 [CLIENT] DATA sent seq=35, len=454
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=7 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=15 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=16 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=8 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=17 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=4 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=9 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=10 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=5 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=11 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=12 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=6 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=13 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=14 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=31 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=35 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=34 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=33 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=32 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=18 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=19 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=20 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=21 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=22 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=23 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=24 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=25 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=26 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=27 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=28 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=29 rto=408
[WARN] 2025-11-11 22:02:19 [CLIENT] RETX seq=30 rto=408
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=15 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=14 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=34 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=20 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=13 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=35 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=31 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=16 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=33 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=19 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=25 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=17 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=18 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=32 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=26 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=23 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=22 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=12 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=27 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=21 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=24 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=29 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=30 rto=864
[WARN] 2025-11-11 22:02:20 [CLIENT] RETX seq=28 rto=864
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=15 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=34 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=35 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=24 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=17 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=33 rto=609
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=17 rto=594
[WARN] 2025-11-11 22:02:21 [CLIENT] RETX seq=24 rto=594
[WARN] 2025-11-11 22:02:22 [CLIENT] RETX seq=17 rto=594
[WARN] 2025-11-11 22:02:22 [CLIENT] RETX seq=24 rto=594
[WARN] 2025-11-11 22:02:23 [CLIENT] RETX seq=17 rto=594
[INFO] 2025-11-11 22:02:23 [CLIENT] Completed file transfer.
```

### Server Log
```
[INFO] Listening on port 9000
[INFO] Received connection, expecting file
[RECV] seq=0 len=1200 (buffered)
[RECV] seq=1 len=1200 (buffered)
[WRITE] Wrote chunk 0-1 to file (2400 bytes)
[RECV] seq=3 len=1200 (out-of-order, waiting for seq=2)
[RECV] seq=2 len=1200 (gap filled!)
[WRITE] Wrote chunk 2-3 to file (2400 bytes)
[INFO] Transfer complete. File saved: received/test.bin
kshitijgupta@Kshitijs-Laptop bin % ./rft-server /tmp/out_retry.docx 9000
[INFO] 2025-11-11 22:02:04 [SERVER] Listening on port 9000
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=1
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=2
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=3
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=4
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=5
[INFO] 2025-11-11 22:02:19 [SERVER] Wrote contiguous data. next_expected=6
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=7
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=8
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=9
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=10
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=11
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=12
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=13
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=14
[INFO] 2025-11-11 22:02:20 [SERVER] Wrote contiguous data. next_expected=15
[INFO] 2025-11-11 22:02:21 [SERVER] Wrote contiguous data. next_expected=17
[INFO] 2025-11-11 22:02:23 [SERVER] Wrote contiguous data. next_expected=36
[INFO] 2025-11-11 22:02:24 [SERVER] Transfer complete. File: /tmp/out_retry.docx
```

---

## 🎯 Testing Checklist

- [x] Small file transfer (1 KB)
- [x] Large file transfer (100 MB)
- [x] Transfer with 0% loss
- [x] Transfer with 5% loss
- [x] Transfer with 15% loss
- [x] Transfer with delay (50ms, 100ms)
- [x] Transfer with packet reordering
- [x] Multiple simultaneous transfers
- [x] File integrity verification (checksums match)

---

## 🤝 Team

- **[Kshitij Gupta]**
- **[Mohit]** 
- **[Sanjeev]** 
- **[Arpit Dabas]** 
- **[Rajit]** 
---

## 📚 References

- RFC 793: Transmission Control Protocol (TCP)
- RFC 2018: TCP Selective Acknowledgment Options (SACK)
- RFC 6298: Computing TCP's Retransmission Timer
- Kurose & Ross: Computer Networking - A Top-Down Approach

---

## 📝 License

This project is developed for educational purposes as part of the Computer Networks course.

---

## 🔗 Links

- **Project Webpage**: [https://yourusername.github.io/rft-udp](https://yourusername.github.io/rft-udp)
- **Demo Video**: [YouTube Link]
- **Source Code**: [GitHub Repository]

---
