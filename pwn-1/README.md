# PWN-1: ICMP TTL Challenge

## Challenge Description
A mysterious server is listening for ICMP packets. Can you figure out the secret to get the flag?

## How It Works
The server listens for ICMP Echo Requests (ping) and checks the TTL (Time To Live) value:
- If TTL equals **114**, it responds with the flag
- Otherwise, it responds with a custom message

## Running the Challenge

```bash
docker-compose up --build -d
```

## Solution

Players need to send an ICMP packet with TTL set to 114. Since packets lose TTL on each hop, they need to calculate the initial TTL so it arrives at the server with exactly 114.

### Example Solutions:

**Using ping with custom TTL (direct/same network):**
```bash
ping -t 114 <server_ip>
```

**Using hping3:**
```bash
hping3 --icmp --ttl 114 <server_ip>
```

**Using nping:**
```bash
nping --icmp --ttl 114 <server_ip>
```

**Using scapy (Python):**
```python
from scapy.all import *
packet = IP(dst="<server_ip>", ttl=114)/ICMP()
response = sr1(packet)
print(response[Raw].load)
```

## Capturing the Response

Since the response is an ICMP Echo Reply with data, you can capture it using:
```bash
tcpdump -i any icmp -X
```

Or using Wireshark to inspect the ICMP data payload.

## Difficulty
Easy/Medium

## Category
Network/PWN

## Points
100-200 (suggested)

