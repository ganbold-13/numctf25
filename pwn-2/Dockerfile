FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    gcc \
    make \
    iputils-ping \
    tcpdump \
    gdb \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY icmp_server.c .
COPY flag.txt /flag.txt

# Compile with security features:
# -fstack-protector-all : Enable stack canary (need to leak it)
# -no-pie : Disable PIE (fixed addresses)
# -z now : Full RELRO
# -pthread : Thread support
RUN gcc -o icmp_server icmp_server.c \
    -fstack-protector-all \
    -no-pie \
    -Wl,-z,relro,-z,now \
    -pthread \
    -Wall

# Set permissions
RUN chmod 755 /app/icmp_server && \
    chmod 644 /flag.txt

# Disable ASLR inside container for easier testing (optional - remove for harder challenge)
# RUN echo 0 > /proc/sys/kernel/randomize_va_space

CMD ["sh", "-c", "while true; do ./icmp_server; sleep 1; done"]

