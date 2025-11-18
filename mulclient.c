#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 12345
#define MAX_INPUT 512

int main() {
    char server_response[2048];
    char input[MAX_INPUT];
    int sock;
    struct sockaddr_in serv_addr;

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        perror("Invalid address");
        return 1;
    }

    // Connect to server once, stay connected until EXIT
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("Socket creation error");
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        close(sock);
        return 1;
    }

    // Read welcome message asking for username
    int n = read(sock, server_response, sizeof(server_response) - 1);
    if (n > 0) {
        server_response[n] = '\0';
        printf("%s", server_response);
    }

    // Send username
    printf("Username: ");
    if (!fgets(input, sizeof(input), stdin)) {
        printf("Input error\n");
        close(sock);
        return 1;
    }
    input[strcspn(input, "\r\n")] = 0; // Remove newline

    send(sock, input, strlen(input), 0);

    // Read server welcome message after username
    n = read(sock, server_response, sizeof(server_response) - 1);
    if (n > 0) {
        server_response[n] = '\0';
        printf("%s", server_response);
    }

    while (1) {
        printf("> ");
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\r\n")] = 0;

        if (strlen(input) == 0) continue;

        send(sock, input, strlen(input), 0);

        if (strcmp(input, "EXIT") == 0) break;

        n = read(sock, server_response, sizeof(server_response) - 1);
        if (n <= 0) {
            printf("Server disconnected.\n");
            break;
        }
        server_response[n] = '\0';
        printf("%s", server_response);
    }

    close(sock);
    printf("Disconnected from server.\n");
    return 0;
}
