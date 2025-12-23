#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>

// Simple, hardcoded block list
const char* block_list[] = {
    "ads.example.com",
    "tracker.analytics.com",
    "doubleclick.net",
    NULL // Null-terminate the list
};

int is_blocked(const char *domain) {
    for (int i = 0; block_list[i] != NULL; i++) {
        if (strcmp(domain, block_list[i]) == 0) {
            return 1; // Domain is in the block list
        }
    }
    return 0; // Domain is not blocked
}

void dns_lookup(const char *hostname) {
    if (is_blocked(hostname)) {
        printf("Blocked: DNS request for %s is blocked by the ad-blocker.\n", hostname);
        return;
    }

    struct addrinfo hints, *result, *p;
    int status;
    char ipstr[INET6_ADDRSTRLEN];

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC; // AF_INET or AF_INET6 to force version
    hints.ai_socktype = SOCK_STREAM;

    status = getaddrinfo(hostname, NULL, &hints, &result);
    if (status != 0) {
        fprintf(stderr, "getaddrinfo error: %s\n", gai_strerror(status));
        printf("Resolution failed for %s. (Might be an ad domain that doesn't exist, which is a form of blocking)\n", hostname);
        return;
    }

    printf("Allowed: DNS lookup for %s successful. IPs:\n", hostname);

    for (p = result; p != NULL; p = p->ai_next) {
        void *addr;

        // get the pointer to the address itself, different fields in IPv4 and IPv6:
        if (p->ai_family == AF_INET) { // IPv4
            struct sockaddr_in *ipv4 = (struct sockaddr_in *)p->ai_addr;
            addr = &(ipv4->sin_addr);
        } else { // IPv6
            struct sockaddr_in6 *ipv6 = (struct sockaddr_in6 *)p->ai_addr;
            addr = &(ipv6->sin6_addr);
        }

        // convert the IP to a string and print it:
        inet_ntop(p->ai_family, addr, ipstr, sizeof(ipstr));
        printf("  %s\n", ipstr);
    }

    freeaddrinfo(result); // free the linked list
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <hostname>\n", argv[0]);
        exit(1);
    }

    dns_lookup(argv[1]);

    // Test with a blocked domain
    printf("\nInternal test with a blocked domain:\n");
    dns_lookup("ads.example.com");

    return 0;
}

