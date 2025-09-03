#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

void *receive_messages(void *socket) {
    int sockfd = *(int *)socket;
    char buffer[1024] = {0};
    int valread;

    while ((valread = read(sockfd, buffer, 1024)) > 0) {
        printf("Received: %s\n", buffer);
        memset(buffer, 0, sizeof(buffer));
    }

    return NULL;
}

void *send_messages(void *socket) {
    int sockfd = *(int *)socket;
    char buffer[1024] = {0};

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        printf("Enter message: ");
        fgets(buffer, sizeof(buffer), stdin);
        send(sockfd, buffer, strlen(buffer), 0);
        sleep(1);
    }

    return NULL;
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        printf("\n Socket creation error \n");
        return -1;
    }
   
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
       
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        printf("\nInvalid address/ Address not supported \n");
        return -1;
    }
   
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnection Failed \n");
        return -1;
    }

    pthread_t thread_id_receive, thread_id_send;
    if (pthread_create(&thread_id_receive, NULL, receive_messages, (void *)&sock) != 0) {
        printf("Failed to create thread\n");
        return -1;
    }

    if (pthread_create(&thread_id_send, NULL, send_messages, (void *)&sock) != 0) {
        printf("Failed to create thread\n");
        return -1;
    }

    pthread_join(thread_id_receive, NULL);
    pthread_join(thread_id_send, NULL);

    return 0;
}
