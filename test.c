#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <sys/socket.h>
#include "Server.h"
#include "HTTPRequest.h"

const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (ext) {
        if (strcmp(ext, ".html") == 0) return "text/html";
        if (strcmp(ext, ".css") == 0) return "text/css";
        if (strcmp(ext, ".js") == 0) return "application/javascript";
    }
    return "text/plain";
}

void *handle_client(void *client_socket_ptr) {
    int client_socket = *((int *)client_socket_ptr);
    free(client_socket_ptr);

    // Set receive timeout to prevent Slowloris attacks
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);

    char buffer[30000];
    memset(buffer, 0, sizeof(buffer));
    int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);
    
    if (bytes_read > 0) {
        printf("\n--- New Request ---\n");
        
        struct HTTPRequest req = http_request_constructor(buffer);

        if (req.Method == -1 || req.URI == NULL) {
            printf("[LOG] Malformed or incomplete request detected. 400 Bad Request.\n");
            char *bad_req = 
                "HTTP/1.1 400 Bad Request\r\n"
                "Content-Type: text/html\r\n"
                "Connection: close\r\n\r\n"
                "<html><body><h1>400 Bad Request</h1></body></html>";
            write(client_socket, bad_req, strlen(bad_req));
            if (req.URI) free(req.URI);
        } else {
            printf("[LOG] Request URI: %s\n", req.URI);
            
            if (strstr(req.URI, "..") != NULL) {
                printf("[LOG] Path traversal attempt detected! 403 Forbidden.\n");
                char *forbidden = 
                    "HTTP/1.1 403 Forbidden\r\n"
                    "Content-Type: text/html\r\n"
                    "Connection: close\r\n\r\n"
                    "<html><body><h1>403 Forbidden</h1></body></html>";
                write(client_socket, forbidden, strlen(forbidden));
            } else {
                char filepath[256];
                
                if (strcmp(req.URI, "/") == 0) {
                    snprintf(filepath, sizeof(filepath), "public/index.html");
                } else {
                    const char *file = req.URI;
                    if (file[0] == '/') file++;
                    snprintf(filepath, sizeof(filepath), "public/%s", file);
                }

                // Try to open the file
                FILE *f = fopen(filepath, "rb");
                if (f) {
                    // Find file size
                    fseek(f, 0, SEEK_END);
                    long fsize = ftell(f);
                    fseek(f, 0, SEEK_SET);

                    printf("[LOG] Serving file: %s (Size: %ld bytes)\n", filepath, fsize);

                    // Read file into memory
                    char *file_buffer = malloc(fsize + 1);
                    fread(file_buffer, 1, fsize, f);
                    fclose(f);

                    char header[512];
                    snprintf(header, sizeof(header), 
                             "HTTP/1.1 200 OK\r\n"
                             "Content-Type: %s\r\n"
                             "Content-Length: %ld\r\n"
                             "Connection: close\r\n\r\n", 
                             get_content_type(filepath), fsize);
                    
                    write(client_socket, header, strlen(header));
                    // Send File Content
                    write(client_socket, file_buffer, fsize);
                    
                    free(file_buffer);
                } else {
                    printf("[LOG] ERROR: File not found: %s. 404 Not Found.\n", filepath);
                    char *not_found = 
                        "HTTP/1.1 404 Not Found\r\n"
                        "Content-Type: text/html\r\n"
                        "Connection: close\r\n\r\n"
                        "<html><body><h1>404 Not Found</h1></body></html>";
                    write(client_socket, not_found, strlen(not_found));
                }
            }
            free(req.URI);
        }
    } else if (bytes_read == -1) {
        printf("\n--- New Request ---\n");
        printf("[LOG] Timeout: Client did not send data within 5 seconds. Dropping connection.\n");
    } else {
        printf("\n--- New Request ---\n");
        printf("[LOG] Client disconnected without sending data.\n");
    }
    
    close(client_socket);
    return NULL;
}

void launch(struct Server *server)
{
    int addrlen = sizeof(server->address);

    while (1)
    {
        printf("Waiting for connections...\n");
        int new_socket = accept(server->socket, (struct sockaddr *)&server->address, (socklen_t *)&addrlen);
        
        if (new_socket < 0) {
            perror("Accept failed");
            continue;
        }

        // Dynamically allocate the socket pointer so it isn't overwritten by the next accept() call
        int *new_socket_ptr = malloc(sizeof(int));
        *new_socket_ptr = new_socket;

        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, new_socket_ptr) != 0) {
            perror("Could not create thread");
            close(new_socket);
            free(new_socket_ptr);
        } else {
            pthread_detach(thread_id);
        }
    }
}

int main()
{
    struct Server server = server_constructor(AF_INET, SOCK_STREAM, 0, INADDR_ANY, 8080, 10, launch);
    server.launch(&server);
    return 0;
}