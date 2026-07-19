#ifndef Server_h
#define Server_h

#include <sys/socket.h>
#include <netinet/in.h>

#define THREAD_POOL_SIZE 20
#define QUEUE_SIZE 100

struct Server
{
    int domain;
    int service;
    int protocol;
    u_long interface;
    int port;
    int backlog;

    struct sockaddr_in address;

    int socket;
    pthread_t thread_pool[THREAD_POOL_SIZE];
    
    void *(*handler)(void *);
    void (*launch)(struct Server *server);
};

struct Server server_constructor(int domain, int service, int protocol, u_long interface, int port, int backlog, void *(*handler)(void *));
void server_shutdown(int server_socket);

#endif /* Server_h */