import socket, random, time, threading, argparse

parser = argparse.ArgumentParser(description="Simple UDP loss/delay proxy (bidirectional)")
parser.add_argument("--listen-port", type=int, default=8000)
parser.add_argument("--forward-ip", type=str, default="127.0.0.1")
parser.add_argument("--forward-port", type=int, default=9000)
parser.add_argument("--loss", type=float, default=0.1)
parser.add_argument("--delay", type=float, default=0.05)
args = parser.parse_args()

LOSS = args.loss
DELAY = args.delay
LISTEN_PORT = args.listen_port
FORWARD_IP = args.forward_ip
FORWARD_PORT = args.forward_port

print(f"Simulating {LOSS*100:.0f}% loss, {DELAY*1000:.0f} ms delay…")

client_addr = None  # track the client's address dynamically

def handle_client_to_server(sock):
    global client_addr
    while True:
        data, addr = sock.recvfrom(4096)
        client_addr = addr
        if random.random() < LOSS:
            print("💥 Dropped packet (C→S)")
            continue
        time.sleep(random.uniform(0, 2 * DELAY))
        fwd.sendto(data, (FORWARD_IP, FORWARD_PORT))
        print(f"→ Forwarded {len(data)} bytes C→S")

def handle_server_to_client(sock):
    global client_addr
    while True:
        data, addr = fwd.recvfrom(4096)
        if client_addr is None:
            continue  # no client yet
        if random.random() < LOSS:
            print("💥 Dropped packet (S→C)")
            continue
        time.sleep(random.uniform(0, 2 * DELAY))
        sock.sendto(data, client_addr)
        print(f"← Forwarded {len(data)} bytes S→C")

# Setup sockets
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(("127.0.0.1", LISTEN_PORT))

fwd = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
fwd.bind(("127.0.0.1", FORWARD_PORT + 100))  # avoid port clash

threading.Thread(target=handle_client_to_server, args=(sock,), daemon=True).start()
threading.Thread(target=handle_server_to_client, args=(sock,), daemon=True).start()

while True:
    time.sleep(1)
