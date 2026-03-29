#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <poll.h>

#define PORT 8080
#define MAX_CLIENTS 10
#define BUFFER_SIZE 1024

// Structure to map socket FDs to Client IDs (e.g., PUB1, SUB2)
typedef struct {
    int fd;
    char id[20];
} ClientInfo;

int main() {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);

    struct pollfd fds[MAX_CLIENTS];
    ClientInfo clients[MAX_CLIENTS];

    // Initialize all socket file descriptors to -1 (empty)
    for (int i = 0; i < MAX_CLIENTS; i++) {
        fds[i].fd = -1;
        clients[i].fd = -1;
        memset(clients[i].id, 0, sizeof(clients[i].id));
    }

    // Create TCP socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        exit(EXIT_FAILURE);
    }

    // Bind socket to port
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 5) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    // Add listening socket to the poll array
    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    printf("Broker Server started on port %d. Waiting for connections...\n", PORT);

    while (1) {
        int activity = poll(fds, MAX_CLIENTS, -1); // Block until an event occurs
        if (activity < 0) {
            perror("Poll error");
            break;
        }

        // Handle new incoming connections
        if (fds[0].revents & POLLIN) {
            int new_socket;
            if ((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
                perror("Accept failed");
                continue;
            }

            // Add new socket to the first available slot
            for (int i = 1; i < MAX_CLIENTS; i++) {
                if (fds[i].fd == -1) {
                    fds[i].fd = new_socket;
                    fds[i].events = POLLIN;
                    clients[i].fd = new_socket;
                    break;
                }
            }
        }

        // Handle IO for all connected clients
        for (int i = 1; i < MAX_CLIENTS; i++) {
            if (fds[i].fd != -1 && (fds[i].revents & POLLIN)) {
                char buffer[BUFFER_SIZE] = {0};
                int valread = recv(fds[i].fd, buffer, BUFFER_SIZE - 1, 0);

                if (valread == 0) {
                    // Client disconnected
                    close(fds[i].fd);
                    fds[i].fd = -1;
                    clients[i].fd = -1;
                    printf("A client disconnected.\n");
                } else {
                    buffer[valread] = '\0';

                    // Parse newline-delimited messages (solves TCP stream concatenation)
                    char *token = strtok(buffer, "\n");
                    while (token != NULL) {
                        // Handshake mechanism to identify client
                        if (strncmp(token, "INIT:", 5) == 0) {
                            sscanf(token, "INIT:%s", clients[i].id);
                            printf("Registered client: %s\n", clients[i].id);
                        } else {
                            // Extract Publisher, Topic, and Content
                            char pub[20], topic[50], content[200];
                            if (sscanf(token, "%[^:]:%[^:]:%s", pub, topic, content) == 3) {
                                printf("[BROKER] Received from %s -> Topic: %s | Msg: %s\n", pub, topic, content);

                                // Construct forwarded message formatted as <topic>:<content>
                                char fwd_msg[300];
                                sprintf(fwd_msg, "%s:%s\n", topic, content);

                                // Fixed Subscription Routing Logic
                                for (int j = 1; j < MAX_CLIENTS; j++) {
                                    if (clients[j].fd != -1) {
                                        int should_send = 0;
                                        if (strcmp(topic, "sports") == 0 && (strcmp(clients[j].id, "SUB1") == 0 || strcmp(clients[j].id, "SUB3") == 0)) {
                                            should_send = 1;
                                        } else if (strcmp(topic, "weather") == 0 && strcmp(clients[j].id, "SUB1") == 0) {
                                            should_send = 1;
                                        } else if (strcmp(topic, "technology") == 0 && (strcmp(clients[j].id, "SUB2") == 0 || strcmp(clients[j].id, "SUB3") == 0)) {
                                            should_send = 1;
                                        }

                                        if (should_send) {
                                            send(clients[j].fd, fwd_msg, strlen(fwd_msg), 0);
                                        }
                                    }
                                }
                            }
                        }
                        token = strtok(NULL, "\n");
                    }
                }
            }
        }
    }
    return 0;
}