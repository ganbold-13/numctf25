FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    gcc \
    iputils-ping \
    tcpdump \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY icmp_server.c .
COPY flag.txt /flag.txt

RUN gcc -o icmp_server icmp_server.c -Wall

# Make flag readable only by root
RUN chmod 644 /flag.txt

CMD ["./icmp_server"]

