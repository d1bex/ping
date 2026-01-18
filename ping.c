// Ping command from Scratch in C

#ifdef _WIN32
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <icmpapi.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <sys/time.h>
#include <errno.h>
#endif

#include <stdio.h>

#define PING_COUNT 4
#define PACKET_SIZE 32

#ifndef _WIN32

unsigned short checksum(void *data, int len)
{
    unsigned short *buf = data;
    unsigned int sum = 0;

    for (; len > 1; len -= 2)
        sum += *buf++;

    if (len == 1)
        sum += *(unsigned char *)buf;

    sum = (sum >> 16) + (sum & 0xffff);
    sum += (sum >> 16);

    return (unsigned short)(~sum);
}

long time_diff_ms(struct timeval *start, struct timeval *end)
{
    return (end->tv_sec - start->tv_sec) * 1000L +
           (end->tv_usec - start->tv_usec) / 1000L;
}

#endif

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s <ip_address>\n", argv[0]);
        return 1;
    }

    const char *target = argv[1];


#ifdef _WIN32
    WSADATA wsa;
    HANDLE icmp_handle;
    char send_data[PACKET_SIZE] = "abcdefghijklmnopqrstuvwabcdefghi";
    char reply_buffer[1024];
    IPAddr ip_addr;
    DWORD sent = 0, received = 0;
    DWORD min = 9999, max = 0, total = 0;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    icmp_handle = IcmpCreateFile();
    ip_addr = inet_addr(target);

    if (ip_addr == INADDR_NONE)
    {
        printf("Invalid IP address\n");
        return 1;
    }

    printf("Ping %s with %d bytes of data:\n", target, PACKET_SIZE);

    for (int i = 0; i < PING_COUNT; i++)
    {
        DWORD res = IcmpSendEcho(
            icmp_handle,
            ip_addr,
            send_data,
            PACKET_SIZE,
            NULL,
            reply_buffer,
            sizeof(reply_buffer),
            1000
        );

        sent++;

        if (res != 0)
        {
            PICMP_ECHO_REPLY reply = (PICMP_ECHO_REPLY)reply_buffer;
            DWORD time = reply->RoundTripTime;
            DWORD ttl = reply->Options.Ttl;

            printf("Answer from %s: bytes=%d time=%lums TTL=%lu\n",
                   target, PACKET_SIZE, time, ttl);

            received++;
            total += time;
            if (time < min) min = time;
            if (time > max) max = time;
        }

        Sleep(1000);
    }

    printf("\nPing statistics for %s:\n", target);
    printf("Packets: sent = %lu, received = %lu, lost = %lu\n",
           sent, received, sent - received);
    printf(" (%lu%% lost),\n",
           ((sent - received) * 100) / sent);
    printf("Approximate round trip times in milliseconds:\n");
    printf(" Minimum = %lums, Maximum = %lums, Average = %lums\n",
           min, max, total / received);

    IcmpCloseHandle(icmp_handle);
    WSACleanup();

#else
    int sock;
    struct sockaddr_in addr;
    char packet[sizeof(struct icmphdr) + PACKET_SIZE];
    struct icmphdr *icmp = (struct icmphdr *)packet;
    struct timeval start, end;
    int sent = 0, received = 0;
    long min = 9999, max = 0, total = 0;

    sock = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    addr.sin_family = AF_INET;

    if (inet_pton(AF_INET, target, &addr.sin_addr) != 1)
    {
        printf("Invalid IP address\n");
        return 1;
    }

    printf("Ping %s with %d bytes of data:\n", target, PACKET_SIZE);

    for (int i = 0; i < PING_COUNT; i++)
    {
        memset(packet, 0, sizeof(packet));
        icmp->type = ICMP_ECHO;
        icmp->un.echo.id = getpid();
        icmp->un.echo.sequence = i;
        icmp->checksum = checksum(packet, sizeof(packet));

        gettimeofday(&start, NULL);
        sendto(sock, packet, sizeof(packet), 0,
               (struct sockaddr *)&addr, sizeof(addr));
        sent++;

        char recv_buf[1024];
        socklen_t len = sizeof(addr);
        recvfrom(sock, recv_buf, sizeof(recv_buf), 0,
                 (struct sockaddr *)&addr, &len);
        gettimeofday(&end, NULL);

        struct iphdr *ip = (struct iphdr *)recv_buf;
        struct icmphdr *reply = (struct icmphdr *)(recv_buf + (ip->ihl << 2));

        if (reply->type == ICMP_ECHOREPLY)
        {
            long time = time_diff_ms(&start, &end);
            int ttl = ip->ttl;

            printf("Response from %s: bytes=%d time=%ldms TTL=%d\n",
                   target, PACKET_SIZE, time, ttl);

            received++;
            total += time;
            if (time < min) min = time;
            if (time > max) max = time;
        }

        sleep(1);
    }

    printf("\nPing statistics for %s:\n", target);
    printf("Packets: sent = %d, received = %d, lost = %d\n",
           sent, received, sent - received);
    printf(" (%d%% lost),\n",
           ((sent - received) * 100) / sent);
    printf("Approximate round trip times in milliseconds:\n");
    printf(" Minimum = %ldms, Maximum = %ldms, Average = %ldms\n",
           min, max, total / received);

    close(sock);
#endif

    return 0;
}
