#include "Server.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <signal.h>

volatile sig_atomic_t server_running = 1;

int *client_queue[QUEUE_SIZE];
int queue_head = 0;
int queue_tail = 0;
int queue_count = 0;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queue_cond = PTHREAD_COND_INITIALIZER;
pthread_cond_t queue_full_cond = PTHREAD_COND_INITIALIZER;

void server_shutdown(int server_socket) {
    server_running = 0;
    
    // Unblock accept by closing the server socket
    close(server_socket);
    
    // Wake up all workers
    pthread_mutex_lock(&queue_mutex);
    pthread_cond_broadcast(&queue_cond);
    pthread_mutex_unlock(&queue_mutex);
}

void *worker_loop(void *arg) {
    struct Server *server = (struct Server *)arg;
    while (1) {
        int *client_socket_ptr = NULL;
        pthread_mutex_lock(&queue_mutex);
        
        while (queue_count == 0 && server_running) {
            pthread_cond_wait(&queue_cond, &queue_mutex);
        }
        
        if (queue_count == 0 && !server_running) {
            pthread_mutex_unlock(&queue_mutex);
            break;
        }
        
        client_socket_ptr = client_queue[queue_head];
        queue_head = (queue_head + 1) % QUEUE_SIZE;
        queue_count--;
        pthread_cond_signal(&queue_full_cond);
        pthread_mutex_unlock(&queue_mutex);

        if (client_socket_ptr != NULL) {
            server->handler(client_socket_ptr);
        }
    }
    return NULL;
}

void server_launch(struct Server *server) {
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        pthread_create(&server->thread_pool[i], NULL, worker_loop, (void *)server);
    }

    while (server_running) {
        printf("Waiting for connections...\n");
        
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        int new_socket = accept(server->socket, (struct sockaddr *)&client_address, &client_len);
        
        if (new_socket < 0) {
            if (!server_running) break;
            perror("Accept failed");
            continue;
        }

        int *new_socket_ptr = malloc(sizeof(int));
        *new_socket_ptr = new_socket;

        pthread_mutex_lock(&queue_mutex);
        while (queue_count == QUEUE_SIZE) {
            pthread_cond_wait(&queue_full_cond, &queue_mutex);
        }
        client_queue[queue_tail] = new_socket_ptr;
        queue_tail = (queue_tail + 1) % QUEUE_SIZE;
        queue_count++;
        pthread_cond_signal(&queue_cond);
        pthread_mutex_unlock(&queue_mutex);
    }

    printf("\nShutting down: Joining worker threads...\n");
    for (int i = 0; i < THREAD_POOL_SIZE; i++) {
        pthread_join(server->thread_pool[i], NULL);
    }
    printf("All threads joined. Server shutdown complete.\n");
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
