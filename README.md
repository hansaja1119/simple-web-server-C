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

- `Server.h` / `Server.c`: Contains the `Server` struct and constructor to abstract away the low-level socket creation, binding, and listening setup.
- `HTTPRequest.h` / `HTTPRequest.c`: Handles parsing the raw incoming HTTP request string to extract the `Method`, `URI`, and `HTTPVersion`.
- `test.c`: The main entry point. Sets up the server, listens on port `8080`, and handles the request/response lifecycle. Also includes the file reading and routing logic.
- `public/`: The directory containing the static web files (e.g., `index.html`, `style.css`) that are served to clients.

## How to Compile and Run

1. **Compile the server**:
   Use `gcc` (or your preferred C compiler) to compile the source files into an executable.
   ```bash
   gcc Server.c HTTPRequest.c test.c -o webserver -lpthread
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
