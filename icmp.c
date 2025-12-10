/**
 * ICMP Echo Reply Responder
 * * This program listens for ICMP Echo Requests (Ping) and responds
 * with a custom fixed string in the payload.
 * * Compilation: gcc icmp_responder.c -o icmp_responder
 * Usage: sudo ./icmp_responder
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>

#define BUFFER_SIZE 1024
#define FIXED_RESPONSE_MSG "HELLO_FROM_CUSTOM_RESPONDER"

// standard checksum calculation function for IP/ICMP
unsigned short checksum(void *b, int len) {
    unsigned short *buf = b;
    unsigned int sum = 0;
    unsigned short result;

    for (sum = 0; len > 1; len -= 2)
        sum += *buf++;
    
    if (len == 1)
        sum += *(unsigned char *)buf;
    
    sum = (sum >> 16) + (sum & 0xFFFF);
    sum += (sum >> 16);
    result = ~sum;
    return result;
}

int main() {
    int sockfd;
    unsigned char buffer[BUFFER_SIZE];
    struct sockaddr_in src_addr;
    socklen_t addr_len = sizeof(src_addr);
    int packet_len;

    // Create a raw socket to listen for ICMP packets
    // Requires root privileges
    if ((sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP)) < 0) {
        perror("Socket creation failed (Are you root?)");
        return 1;
    }

    printf("Listening for ICMP Echo Requests...\n");

    while (1) {
        // Receive packet
        packet_len = recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *)&src_addr, &addr_len);
        if (packet_len < 0) {
            perror("Recvfrom failed");
            continue;
        }

        // The buffer contains the IP header followed by the ICMP header
        struct iphdr *ip = (struct iphdr *)buffer;
        int ip_header_len = ip->ihl * 4;

        // Pointer to the ICMP header
        struct icmphdr *icmp = (struct icmphdr *)(buffer + ip_header_len);

        // We only care about Echo Requests (Type 8)
        if (icmp->type == ICMP_ECHO) {
            printf("Received ICMP Echo Request from %s\n", inet_ntoa(src_addr.sin_addr));

            // --- Modify Packet to create Reply ---

            // 1. Change Type to Echo Reply (Type 0)
            icmp->type = 65;
	    icmp->code = 66;
            
            // 2. Modify the Payload
            // The payload starts after the ICMP header
            char *payload = (char *)(buffer + ip_header_len + sizeof(struct icmphdr));
            
            // Calculate available space for payload
            int total_headers_len = ip_header_len + sizeof(struct icmphdr);
	    printf("total headers len: %d\n", total_headers_len);
            int current_payload_len = packet_len - total_headers_len;

            // We will overwrite the existing payload with our fixed string.
            // Ensure we don't overflow the buffer or the packet size.
            const char *msg = FIXED_RESPONSE_MSG;
            int msg_len = strlen(msg);
            //printf("payload: %
            // If the original ping was very small, we might need to extend the packet_len,
            // but for simplicity here, we assume standard pings (usually 56+ bytes) 
            // are large enough or we just write what fits.
            if (current_payload_len > msg_len) {
                // Copy fixed string and pad with nulls or leave remainder
                memset(payload, 0, current_payload_len); 
                memcpy(payload, msg, msg_len);
            } else {
                // If original payload is too small, we just copy what fits
                memcpy(payload, msg, current_payload_len);
            }
	    if (ip->ttl != 114) {
            	memcpy(payload, "gays", current_payload_len);
            }
            // 3. Recalculate Checksum
            // Checksum field must be zero before calculation
            icmp->checksum = 0;
            
            // Calculate checksum over the ICMP header and payload
            // Size is total packet length minus IP header length
            icmp->checksum = checksum(icmp, packet_len - ip_header_len);

            // 4. Send the packet back
            // We use the same socket. We send TO the address we received FROM.
            int bytes_sent = sendto(sockfd, buffer, packet_len, 0, (struct sockaddr *)&src_addr, addr_len);
            
            if (bytes_sent < 0) {
                perror("Failed to send reply");
            } else {
                printf("Sent ICMP Echo Reply with fixed string.\n");
            }
        }
    }

    close(sockfd);
    return 0;
}
