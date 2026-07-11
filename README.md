# Simple C Web Server

A lightweight, static file web server written from scratch in C. 

## Features

- **Socket Programming**: Implements standard POSIX socket APIs to listen for and accept incoming TCP connections.
- **HTTP Request Parsing**: Reads raw HTTP requests and parses out the HTTP Method, URI, and HTTP Version.
- **Static File Serving**: Maps requested URIs to files in the local `public` directory and serves them.
- **MIME Type Support**: Automatically detects file extensions (including `.html`, `.css`, `.js`, `.png`, `.jpg`, `.gif`, `.ico`, `.svg`, `.json`, and `.txt`) and sets the correct `Content-Type` header for the browser.
- **404 Handling**: Gracefully responds with a `404 Not Found` page when a requested file does not exist.
- **400 Handling**: Gracefully responds with a `400 Bad Request` page when a malformed request is detected.
- **Multithreading**: Handles multiple client connections concurrently using threads.
- **Basic Denial of Service (DoS) Protection**: Implements a timeout for receiving the request to prevent Slowloris attacks.
- **Security**: Implements basic security measures to prevent path traversal vulnerabilities.
- **Memory Optimization**: Streams the file in 8KB chunks instead of loading it all into RAM.

## Project Structure

The project consists of the following key files:

- `Server.h` / `Server.c`: Core generic networking components (Sockets, Binding, Listening, Threading).
- `Router.h` / `Router.c`: HTTP routing components (URL paths, MIME types, HTTP Responses).
- `HTTPRequest.h` / `HTTPRequest.c`: Parses raw HTTP buffers into a structured format.
- `test.c`: The main entry point that wires the generic server to the HTTP router.
- `public/`: The directory containing the static web files (e.g., `index.html`, `style.css`) that are served to clients.

## How to Compile and Run

1. To compile the server, you will need `gcc`. The server also uses POSIX threads, so it must be compiled with the `-lpthread` flag. Run the following command in the root of the project:

```bash
gcc Server.c HTTPRequest.c Router.c test.c -o webserver -lpthread
```

2. **Run the server**:
   ```bash
   ./webserver
   ```
   The server will start listening for connections on port `8080`.

3. **Test the server**:
   Open a web browser and navigate to:
   - `http://localhost:8080/` (Serves `public/index.html`)
   - `http://localhost:8080/test.html` (Serves `public/test.html`)

## Limitations and Future Improvements

- The server uses `pthread` to handle concurrent users dynamically. However, since there is no thread pooling, a massive spike in users could overwhelm the system resources by creating too many threads at once. A future improvement would be implementing a fixed-size Thread Pool.
