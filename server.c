#include "server.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>

#define PORT "8080" // the port users will be connecting to
#define BACKLOG 10 // number of pending connections queue will hold








// core lifecycle: 
// getaddrinfo() -> socket() -> bind() -> listen() -> accept()


void *get_ptr_to_their_addr(struct sockaddr *sa){
    if(sa->sa_family == AF_INET){
        return &(((struct sockaddr_in*)sa)->sin_addr);
    }
    return &(((struct sockaddr_in6*)sa)->sin6_addr);
}


int main() {
    signal(SIGPIPE, SIG_IGN); // ignore SIGPIPE to prevent server from crashing when sending to a closed socket
    int socket_fd, new_fd;
    struct addrinfo hints, *servinfo, *p;
    struct sockaddr_storage their_addr; // connector's address information
    socklen_t sin_size;
    int yes = 1; // for setsockopt() 
    char s[INET6_ADDRSTRLEN];
    int rv;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET; // IPv4
    //hints.ai_family = AF_UNSPEC; // use IPv4 or IPv6, whichever
    hints.ai_socktype = SOCK_STREAM; // TCP stream sockets
    hints.ai_flags = AI_PASSIVE; // use my IP


    // getaddrinfo() returns a linked list of struct addrinfo, each of which contains an internet address that can be specified in a call to bind() or connect(). 
    // The first argument is the hostname, 
    // the second is the service name (or port number), 
    // the third is a pointer to a struct addrinfo that specifies criteria for selecting the socket address structures returned in the list pointed to by the fourth argument. 
    // The fourth argument is a pointer to a pointer to a struct addrinfo, which will point to the head of the linked list of results.
    if((rv = getaddrinfo(NULL, PORT, &hints, &servinfo)) != 0){
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(rv));
        return 1;
    }

    for(p = servinfo; p != NULL; p = p->ai_next){
        if((socket_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1){
            perror("server: socket");
            continue;
        }

        // to prevent "address already in use" error when restarting the server.
        if(setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) == -1){
            perror("setsockopt");
            exit(1);
        }

        if(bind(socket_fd, p->ai_addr, p->ai_addrlen) == -1){
            close(socket_fd);
            perror("server: bind");
            continue;
        }

        break;
    }

    freeaddrinfo(servinfo); 

    if(p == NULL){
        fprintf(stderr, "server: failed to bind\n");
        exit(1);
    }

    if(listen(socket_fd, BACKLOG) == -1){
        perror("listen");
        exit(1);
    }

    printf("server: waiting for connections on port %s...\n", PORT);

    while(1){
        sin_size = sizeof their_addr;
        new_fd = accept(socket_fd, (struct sockaddr *)&their_addr, &sin_size);
        if(new_fd == -1){
            perror("accept");
            continue;
        }

        // Convert the connector's address to a string
        inet_ntop(their_addr.ss_family, get_ptr_to_their_addr((struct sockaddr *)&their_addr), s, sizeof s);
        printf("server: got connection from %s\n", s);

        // read the request to prevent TCP RST (reset) from being sent to the client when the server closes the connection 
        char buffer[8192];
        size_t total_received = 0;
        while(total_received < sizeof(buffer) - 1){
            ssize_t bytes = recv(new_fd, buffer + total_received, sizeof(buffer) - 1 - total_received, 0);
            if (bytes == -1) {
                perror("recv");
                break;
            } else if (bytes == 0) {
                printf("client disconnected before sending complete headers\n");
                break;
            }
            total_received += bytes;
            buffer[total_received] = '\0';

            // HTTP headers always end with an empty line (\r\n\r\n)
            if (strstr(buffer, "\r\n\r\n") != NULL) {
                break;
            }
        }

        if (total_received > 0) {
            printf("server: received %zu bytes:\n%s\n", total_received, buffer);

            // Send "hello" with proper HTTP headers
            const char *response =
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/plain; charset=UTF-8\r\n"
                "Content-Length: 6\r\n"
                "Connection: close\r\n"
                "\r\n"
                "hello\n";

            if (send(new_fd, response, strlen(response), 0) == -1) {
                perror("send");
            }
        }

        
        // close the connection
        close(new_fd);


    }

    

    return 0;
}