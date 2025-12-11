#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>

#define MAX_PACKET 4096
#define VULN_BUF_SIZE 128

struct thread_args {
    int sockfd;
    struct sockaddr_in src_addr;
    char packet[MAX_PACKET];
    size_t packet_len;
};

char flag_buffer[256];

// gadgets for ROP

void __attribute__((naked)) gadgets() {
    __asm__ volatile (
        ".intel_syntax noprefix\n"
        "pop rdi\n"          // pop rdi; ret gadget
        "ret\n"
        "pop rsi\n"          // pop rsi; ret gadget (bonus)
        "ret\n"
        "pop rdx\n"          // pop rdx; ret gadget (bonus)
        "ret\n"
        "pop rcx\n"          // pop rcx; ret gadget (bonus)
        "ret\n"
        "pop r8\n"          // pop r8; ret gadget (bonus)
        "ret\n"
        "pop r9\n"          // pop r9; ret gadget (bonus)
        "ret\n"
        "pop r10\n"          // pop r10; ret gadget (bonus)
        "ret\n"
        "pop rsp\n"          // pop rsp; ret gadget (bonus)
        "ret\n"
        ".att_syntax prefix\n"
    );
}

unsigned short calc_checksum(void *b, int len) {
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

void send_reply(int sockfd, struct sockaddr_in *dest, uint16_t id,
                uint16_t seq, const void *data, size_t data_len) {
    char pkt[MAX_PACKET];
    struct icmphdr *hdr = (struct icmphdr *)pkt;

    if (data_len > MAX_PACKET - sizeof(struct icmphdr)) {
        data_len = MAX_PACKET - sizeof(struct icmphdr);
    }

    memset(pkt, 0, sizeof(pkt));

    hdr->type = ICMP_ECHOREPLY;
    hdr->code = 0;
    hdr->un.echo.id = id;
    hdr->un.echo.sequence = seq;
    hdr->checksum = 0;

    memcpy(pkt + sizeof(struct icmphdr), data, data_len);

    size_t pkt_len = sizeof(struct icmphdr) + data_len;
    hdr->checksum = calc_checksum(pkt, pkt_len);

    sendto(sockfd, pkt, pkt_len, 0, (struct sockaddr *)dest, sizeof(*dest));
}

void *handle_request(void *arg) {
    struct thread_args *targs = (struct thread_args *)arg;
    char local_buffer[VULN_BUF_SIZE];
    struct iphdr *iphdr;
    struct icmphdr *ihdr;
    char *payload;
    size_t ip_len;
    size_t payload_len;
    uint16_t copy_size;
    uint16_t resp_size;
    size_t actual_copy;

    iphdr = (struct iphdr *)targs->packet;
    ip_len = iphdr->ihl * 4;
    ihdr = (struct icmphdr *)(targs->packet + ip_len);
    payload = (char *)ihdr + sizeof(struct icmphdr);

    payload_len = 0;
    if (targs->packet_len > ip_len + sizeof(struct icmphdr)) {
        payload_len = targs->packet_len - ip_len - sizeof(struct icmphdr);
    }

    copy_size = ntohs(ihdr->un.echo.id);
    resp_size = ntohs(ihdr->un.echo.sequence);

    printf("[Thread %lu] Processing request\n", pthread_self());
    printf("  Payload length: %zu\n", payload_len);
    printf("  ICMP id (copy_size): %u\n", copy_size);
    printf("  ICMP seq (resp_size): %u\n", resp_size);
    printf("  local_buffer address: %p\n", (void *)local_buffer);
    fflush(stdout);

    memset(local_buffer, 0, sizeof(local_buffer));

    actual_copy = copy_size;
    if (actual_copy > payload_len) {
        actual_copy = payload_len;
    }

    printf("  Copying %zu bytes to local_buffer (size=%d)\n", actual_copy, VULN_BUF_SIZE);
    fflush(stdout);

    memcpy(local_buffer, payload, actual_copy);

    printf("  Sending response with %u bytes (buffer size=%d)\n", resp_size, VULN_BUF_SIZE);
    fflush(stdout);

    send_reply(targs->sockfd, &targs->src_addr,
               ihdr->un.echo.id, ihdr->un.echo.sequence,
               local_buffer, resp_size);

    free(targs);
    return NULL;
}

void load_flag(void) {
    FILE *fp;
    size_t len;

    fp = fopen("/flag.txt", "r");
    if (fp == NULL) {
        strcpy(flag_buffer, "Contact the admin for the flag");
        return;
    }
    if (fgets(flag_buffer, sizeof(flag_buffer), fp) == NULL) {
        strcpy(flag_buffer, "Contact the admin for the flag");
    }
    fclose(fp);

    len = strlen(flag_buffer);
    if (len > 0 && flag_buffer[len - 1] == '\n')
        flag_buffer[len - 1] = '\0';
}

int main(void) {
    int sockfd;
    char recv_buffer[MAX_PACKET];
    struct sockaddr_in src_addr;
    socklen_t addr_len;
    ssize_t bytes;
    struct iphdr *ip;
    struct icmphdr *icmp;
    char src_ip[INET_ADDRSTRLEN];
    struct thread_args *args;
    pthread_t thread;

    addr_len = sizeof(src_addr);

    load_flag();

    printf("===========================================\n");
    printf("    ICMP PWN Challenge Server v2.0\n");
    printf("===========================================\n");
    printf("[*] Flag loaded at: %p\n", (void *)flag_buffer);
    printf("[*] Listening for ICMP packets...\n\n");
    fflush(stdout);

    sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sockfd < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    while (1) {
        memset(recv_buffer, 0, sizeof(recv_buffer));

        bytes = recvfrom(sockfd, recv_buffer, sizeof(recv_buffer), 0,
                         (struct sockaddr *)&src_addr, &addr_len);

        if (bytes < 0) {
            perror("recvfrom failed");
            continue;
        }

        ip = (struct iphdr *)recv_buffer;
        icmp = (struct icmphdr *)(recv_buffer + (ip->ihl * 4));

        if (icmp->type != ICMP_ECHO) {
            continue;
        }

        inet_ntop(AF_INET, &(ip->saddr), src_ip, INET_ADDRSTRLEN);

        printf("[+] Received ICMP Echo Request from %s (%zd bytes)\n", src_ip, bytes);
        fflush(stdout);

        args = malloc(sizeof(struct thread_args));
        if (args == NULL) {
            perror("malloc failed");
            continue;
        }

        args->sockfd = sockfd;
        args->src_addr = src_addr;
        memcpy(args->packet, recv_buffer, bytes);
        args->packet_len = bytes;

        if (pthread_create(&thread, NULL, handle_request, args) != 0) {
            perror("pthread_create failed");
            free(args);
            continue;
        }

        pthread_detach(thread);
    }

    close(sockfd);
    return 0;
}
