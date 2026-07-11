#include "Router.h"
#include "HTTPRequest.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <arpa/inet.h>

const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (ext) {
        if (strcmp(ext, ".html") == 0) return "text/html";
        if (strcmp(ext, ".css") == 0) return "text/css";
        if (strcmp(ext, ".js") == 0) return "application/javascript";
        if (strcmp(ext, ".png") == 0) return "image/png";
        if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
        if (strcmp(ext, ".gif") == 0) return "image/gif";
        if (strcmp(ext, ".ico") == 0) return "image/x-icon";
        if (strcmp(ext, ".svg") == 0) return "image/svg+xml";
        if (strcmp(ext, ".json") == 0) return "application/json";
        if (strcmp(ext, ".txt") == 0) return "text/plain";
    }
    return "application/octet-stream";
}

void *handle_client(void *client_socket_ptr) {
    int client_socket = *((int *)client_socket_ptr);
    free(client_socket_ptr);

    // Set receive timeout to prevent Slowloris attacks
    struct timeval tv;
    tv.tv_sec = 5;
    tv.tv_usec = 0;
    setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof tv);
    
    // Set send timeout to prevent slow client writes from hanging threads
    setsockopt(client_socket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof tv);

    char buffer[30000];
    memset(buffer, 0, sizeof(buffer));
    int bytes_read = read(client_socket, buffer, sizeof(buffer) - 1);
    
    // Get client IP
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    char *client_ip = "Unknown";
    if (getpeername(client_socket, (struct sockaddr *)&client_addr, &addr_len) == 0) {
        client_ip = inet_ntoa(client_addr.sin_addr);
    }
    
    if (bytes_read > 0) {
        printf("\n--- New Request from %s ---\n", client_ip);
        
        // Extract User-Agent
        char user_agent[256] = "Unknown";
        char *ua_ptr = strstr(buffer, "User-Agent: ");
        if (ua_ptr) {
            ua_ptr += 12; // Skip "User-Agent: "
            char *end_ptr = strstr(ua_ptr, "\r\n");
            if (end_ptr) {
                size_t len = end_ptr - ua_ptr;
                if (len >= sizeof(user_agent)) len = sizeof(user_agent) - 1;
                strncpy(user_agent, ua_ptr, len);
                user_agent[len] = '\0';
            }
        }
        printf("[LOG] Browser/User-Agent: %s\n", user_agent);
        
        // Parse the request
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

                    char header[512];
                    snprintf(header, sizeof(header), 
                             "HTTP/1.1 200 OK\r\n"
                             "Content-Type: %s\r\n"
                             "Content-Length: %ld\r\n"
                             "Connection: close\r\n\r\n", 
                             get_content_type(filepath), fsize);
                    
                    write(client_socket, header, strlen(header));
                    
                    // Stream the file in 8KB chunks instead of loading it all into RAM
                    char file_chunk[8192];
                    size_t bytes_to_read;
                    while ((bytes_to_read = fread(file_chunk, 1, sizeof(file_chunk), f)) > 0) {
                        write(client_socket, file_chunk, bytes_to_read);
                    }
                    fclose(f);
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
        printf("\n--- New Request from %s ---\n", client_ip);
        printf("[LOG] Timeout: Client did not send data within 5 seconds. Dropping connection.\n");
    } else {
        printf("\n--- New Request from %s ---\n", client_ip);
        printf("[LOG] Client disconnected without sending data.\n");
    }
    
    close(client_socket);
    return NULL;
}
