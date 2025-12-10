#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <errno.h>

#define PACKET_SIZE 4096
#define FLAG_FILE "/flag.txt"
#define MAGIC_TTL 114
#define CUSTOM_MSG "Nice try! But that's not the right TTL..."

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

char *read_flag() {
    static char flag[256];
    FILE *fp = fopen(FLAG_FILE, "r");
    if (fp == NULL) {
        strcpy(flag, "FLAG{error_reading_flag}");
        return flag;
    }
    if (fgets(flag, sizeof(flag), fp) == NULL) {
        strcpy(flag, "FLAG{error_reading_flag}");
    }
    fclose(fp);
    
    // Remove newline if present
    size_t len = strlen(flag);
    if (len > 0 && flag[len - 1] == '\n')
        flag[len - 1] = '\0';
    
    return flag;
}

void send_icmp_reply(int sockfd, struct sockaddr_in *dest, uint16_t id, uint16_t seq, const char *data) {
    char packet[PACKET_SIZE];
    struct icmphdr *icmp = (struct icmphdr *)packet;
    
    memset(packet, 0, sizeof(packet));
    
    icmp->type = ICMP_ECHOREPLY;
    icmp->code = 0;
    icmp->un.echo.id = id;
    icmp->un.echo.sequence = seq;
    icmp->checksum = 0;
    
    size_t data_len = strlen(data);
    memcpy(packet + sizeof(struct icmphdr), data, data_len);
    
    size_t packet_len = sizeof(struct icmphdr) + data_len;
    icmp->checksum = checksum(packet, packet_len);
    
    if (sendto(sockfd, packet, packet_len, 0, (struct sockaddr *)dest, sizeof(*dest)) < 0) {
        perror("sendto failed");
    }
}

int main() {
    int sockfd;
    char buffer[PACKET_SIZE];
    struct sockaddr_in src_addr;
    socklen_t addr_len = sizeof(src_addr);
    
    printf("[*] ICMP CTF Challenge Server Starting...\n");
    printf("[*] Listening for ICMP packets...\n");
    printf("[*] Magic TTL: %d\n\n", MAGIC_TTL);
    fflush(stdout);
    
    // Create raw socket for ICMP
    sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }
    
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        
        ssize_t bytes = recvfrom(sockfd, buffer, sizeof(buffer), 0,
                                  (struct sockaddr *)&src_addr, &addr_len);
        
        if (bytes < 0) {
            perror("recvfrom failed");
            continue;
        }

        printf("buffer: %s\n", buffer);
        
        struct iphdr *ip = (struct iphdr *)buffer;
        struct icmphdr *icmp = (struct icmphdr *)(buffer + (ip->ihl * 4));
        
        // Only process ICMP Echo Requests
        if (icmp->type != ICMP_ECHO) {
            continue;
        }
        
        char src_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(ip->saddr), src_ip, INET_ADDRSTRLEN);
        
        printf("[+] Received ICMP Echo Request from %s\n", src_ip);
        printf("    TTL: %d, ID: %d, Seq: %d\n", 
               ip->ttl, ntohs(icmp->un.echo.id), ntohs(icmp->un.echo.sequence));
        fflush(stdout);
        
        // Check if TTL matches the magic value
        if (ip->ttl == MAGIC_TTL) {
            printf("[!] Magic TTL detected! Sending flag...\n\n");
            fflush(stdout);
            char *flag = read_flag();
            send_icmp_reply(sockfd, &src_addr, icmp->un.echo.id, 
                           icmp->un.echo.sequence, flag);
        } else {
            printf("[-] Wrong TTL. Sending custom message...\n\n");
            fflush(stdout);
            send_icmp_reply(sockfd, &src_addr, icmp->un.echo.id,
                           icmp->un.echo.sequence, CUSTOM_MSG);
        }
    }
    
    close(sockfd);
    return 0;
}

