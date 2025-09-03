#include<stdlib.h>
#include<stdio.h>
#include<unistd.h>
#include<sys/socket.h>
#include<pthread.h>
#include<sys/un.h>

#define SOCKET_PATH "./Scoket"

#define MAX_CLIENTS 5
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

int main(){

    int serveur_sock, client_sock;
    struct sockaddr_un serveur_addr, client_addr;
    pthread_t th;

    //crée un socket pour serveur
    if((serveur_sock = socket(AF_UNIX, SOCK_STREAM, 0)) == -1)
    {   
        perror("erreur quand créer socket de serveur\n");
        exit(EXIT_FAILURE);
    }

    //configuer structure de socket addresse
    serveur_addr.sun_family = AF_UNIX;
    strcpy(serveur_addr.sun_path, SOCKET_PATH);

    //bind serveur socket addresse
    if(bind(serveur_sock, (struct sockaddr*)&serveur_addr, sizeof(serveur_addr)) == -1){
        perror("erreur quand bind socket de serveur\n");
        exit(EXIT_FAILURE);      
    }

    //écouter les demandes de connecter
    if(listen(serveur_sock, MAX_CLIENTS) == -1){
        perror("erreur quand écouter\n");
        exot(EXIT_FAILURE);
    }


    while(1){
        printf("\nLe serveur est en train de écouter les demandes de connecter...\n");


        if((client_sock = accept(serveur_sock, (struct sockaddr*)&client_addr, sizeof(client_addr))) == -1)
        {
            perror("erreur quand accepter les demandes");
            close(serveur_sock);
            exit(EXIT_FAILURE);
        }
        printf("Connexion de client est accepté\n");
        printf("Client %d est connecté", client_sock);

        client_t *client = (client_t *)malloc(sizeof(client_t));
        client->id = client_count;
        client->socket = new_socket;
        
        clients[client_count] = client;
        client_count++;
        
        printf("Attribution d'un id:%d\n", client->id);

        if (pthread_create(&th, NULL, handle_client, (void *)client) != 0) {
            perror("Échec de la création d'une thread");
            exit(EXIT_FAILURE);
        }
    }

    return 0;
}