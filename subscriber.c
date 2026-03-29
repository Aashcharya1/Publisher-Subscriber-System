#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080
#define BUFFER_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <SUB_ID>\n", argv[0]);
        printf("Example: %s SUB1\n", argv[0]);
        return -1;
    }

    int sock = 0;
    struct sockaddr_in serv_addr;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr) <= 0) {
        perror("Invalid address");
        return -1;
    }

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection Failed");
        return -1;
    }

    // Identify to broker
    char init_msg[50];
    sprintf(init_msg, "INIT:%s\n", argv[1]);
    send(sock, init_msg, strlen(init_msg), 0);
    printf("Connected to Broker as %s. Listening for messages...\n", argv[1]);

    char buffer[BUFFER_SIZE] = {0};
    while (1) {
        int valread = read(sock, buffer, BUFFER_SIZE - 1);
        if (valread > 0) {
            buffer[valread] = '\0';
            
            // Read possibly multiple newline separated messages
            char *token = strtok(buffer, "\n");
            while (token != NULL) {
                printf("Received -> %s\n", token);
                token = strtok(NULL, "\n");
            }
        } else if (valread == 0) {
            printf("Broker disconnected.\n");
            break;
        } else {
            perror("Read error");
            break;
        }
    }

    close(sock);
    return 0;
}