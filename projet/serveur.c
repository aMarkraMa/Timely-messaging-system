#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080
#define MAX_CLIENTS 100
#define MAX_MESSAGES 100

typedef struct {
    int id;
    int socket;
} client_t;

char *messages[MAX_CLIENTS][MAX_MESSAGES];  // matrix to store messages
client_t *clients[MAX_CLIENTS] = {0};  // array to store clients
int client_count = 0;

void send_to_all_clients(char *message, int sender_id) {
    char message_with_id[1050];
    sprintf(message_with_id, "Client %d: %s", sender_id, message);

    for (int i = 0; i < client_count; i++) {
        if (clients[i] != NULL) {
            send(clients[i]->socket, message_with_id, strlen(message_with_id), 0);
        }
    }
}

void *handle_client(void *arg) {
    client_t *client = (client_t *)arg;
    char buffer[1024] = {0};
    long valread;
    int msg_count = 0;

    while((valread = recv(client->socket, buffer, 1024, 0)) > 0) {
        printf("Received from client %d: %s\n", client->id, buffer);

        messages[client->id][msg_count] = (char*)malloc((strlen(buffer)+1)*sizeof(char));
        strcpy(messages[client->id][msg_count], buffer);
        msg_count++;

        send_to_all_clients(buffer, client->id);

        memset(buffer, 0, sizeof(buffer));
    }

    printf("Client %d disconnected\n", client->id);
    free(clients[client->id]);
    clients[client->id] = NULL;

    close(client->socket);
    free(client);
    return NULL;
}

int main() {
    int serveur_fd;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);
    pthread_t thread_id;
    
    if ((serveur_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        exit(EXIT_FAILURE);
    }
    
    if (setsockopt(serveur_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))) {
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    
    if (bind(serveur_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        exit(EXIT_FAILURE);
    }
    
    if (listen(serveur_fd, 3) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }
    
    while(1) {
        printf("\nWaiting for a connection...\n");
        int new_socket;
        if ((new_socket = accept(serveur_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0) {
            perror("accept");
            exit(EXIT_FAILURE);
        }

        printf("New connection accepted\n");

        client_t *client = (client_t *)malloc(sizeof(client_t));
        client->id = client_count;
        client->socket = new_socket;
        
        clients[client_count] = client;
        client_count++;
        
        printf("Assigning id %d\n", client->id);

        if (pthread_create(&thread_id, NULL, handle_client, (void *)client) != 0) {
            perror("Failed to create thread");
            return -1;
        }
    }
    return 0;
}