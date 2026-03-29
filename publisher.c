#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 8080

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Usage: %s <PUB_ID>\n", argv[0]);
        printf("Example: %s PUB1\n", argv[0]);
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

    // Send initialization message to map the client ID in the broker
    char init_msg[50];
    sprintf(init_msg, "INIT:%s\n", argv[1]);
    send(sock, init_msg, strlen(init_msg), 0);
    printf("Connected to Broker as %s\n", argv[1]);

    if (strcmp(argv[1], "PUB1") == 0) {
        while (1) {
            // PUB1 sends simultaneously to sports and weather
            char msg1[] = "PUB1:sports:vkohli\n";
            char msg2[] = "PUB1:weather:rainy\n";
            send(sock, msg1, strlen(msg1), 0);
            send(sock, msg2, strlen(msg2), 0);
            printf("Sent:\n%s%s", msg1, msg2);
            
            // Wait 10 seconds total cycle. PUB2 fires at T+5.
            sleep(10); 
        }
    } else if (strcmp(argv[1], "PUB2") == 0) {
        // Offset by 5 seconds to alternate properly with PUB1
        sleep(5);
        while (1) {
            char msg[] = "PUB2:technology:cricket\n";
            send(sock, msg, strlen(msg), 0);
            printf("Sent: %s", msg);
            
            sleep(10);
        }
    } else {
        printf("Invalid Publisher ID. Please use 'PUB1' or 'PUB2'.\n");
    }

    close(sock);
    return 0;
}