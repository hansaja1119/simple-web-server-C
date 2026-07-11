#include "Server.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>

void server_launch(struct Server *server) {
    while (1) {
        printf("Waiting for connections...\n");
        
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        int new_socket = accept(server->socket, (struct sockaddr *)&client_address, &client_len);
        
        if (new_socket < 0) {
            perror("Accept failed");
            continue;
        }

        int *new_socket_ptr = malloc(sizeof(int));
        *new_socket_ptr = new_socket;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, server->handler, new_socket_ptr) != 0) {
            perror("Could not create thread");
            close(new_socket);
            free(new_socket_ptr);
        } else {
            pthread_detach(thread_id);
        }
    }
}

struct Server server_constructor(int domain, int service, int protocol, u_long interface, int port, int backlog, void *(*handler)(void *))
{
    struct Server server;

    server.domain = domain;
    server.service = service;
    server.protocol = protocol;
    server.interface = interface;
    server.port = port;
    server.backlog = backlog;

    server.address.sin_family = domain;
    server.address.sin_addr.s_addr = interface;
    server.address.sin_port = htons(port);

    server.socket = socket(domain, service, protocol);
    if (server.socket == 0)
    {
        perror("socket failed");
        exit(1);
    }

    int opt = 1;
    if (setsockopt(server.socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt SO_REUSEADDR failed");
        exit(1);
    }

    if ((bind(server.socket, (struct sockaddr *)&server.address, sizeof(server.address))) < 0)
    {
        perror("bind failed");
        exit(1);
    }

    if (listen(server.socket, server.backlog) < 0)
    {
        perror("listen failed");
        exit(1);
    }

    server.handler = handler;
    server.launch = server_launch;

    return server;
}
