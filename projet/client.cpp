#include <iostream>
#include <cstring>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

std::queue<std::string> message_queue;
std::mutex m;
std::condition_variable cv;
bool is_typing = false;

void handle_sigint(int sig) {
    is_typing = true;
}

void receive_messages(int sockfd) {
    char buffer[1024] = {0};
    int valread;

    while ((valread = read(sockfd, buffer, 1024)) > 0) {
        std::lock_guard<std::mutex> lock(m);
        if (is_typing) {
            message_queue.push(buffer);
        } else {
            std::cout << "Received: " << buffer << std::endl;
        }
        memset(buffer, 0, sizeof(buffer));
    }
}

void send_messages(int sockfd) {
    char buffer[1024] = {0};

    while (1) {
        memset(buffer, 0, sizeof(buffer));
        std::cout << "Enter message: ";
        std::cin.getline(buffer, sizeof(buffer));
        send(sockfd, buffer, strlen(buffer), 0);

        {
            std::lock_guard<std::mutex> lock(m);
            is_typing = false;
            while (!message_queue.empty()) {
                std::cout << "Received: " << message_queue.front() << std::endl;
                message_queue.pop();
            }
        }

        cv.notify_all();
    }
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        std::cout << "\n Socket creation error \n";
        return -1;
    }
   
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
       
    if (inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr) <= 0) {
        std::cout << "\nInvalid address/ Address not supported \n";
        return -1;
    }
   
    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cout << "\nConnection Failed \n";
        return -1;
    }

    std::signal(SIGINT, handle_sigint);

    std::thread receive_thread(receive_messages, sock);
    std::thread send_thread(send_messages, sock);

    receive_thread.join();
    send_thread.join();

    return 0;
}
