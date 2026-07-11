#ifndef Router_h
#define Router_h

const char *get_content_type(const char *path);
void *handle_client(void *client_socket_ptr);

#endif /* Router_h */
