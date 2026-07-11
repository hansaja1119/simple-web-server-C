# Simple C Web Server

A lightweight, static file web server written from scratch in C. 

## Features

- **Socket Programming**: Implements standard POSIX socket APIs to listen for and accept incoming TCP connections.
- **HTTP Request Parsing**: Reads raw HTTP requests and parses out the HTTP Method, URI, and HTTP Version.
- **Static File Serving**: Maps requested URIs to files in the local `public` directory and serves them.
- **MIME Type Support**: Automatically detects file extensions (like `.html`, `.css`, and `.js`) and sets the correct `Content-Type` header for the browser.
- **404 Handling**: Gracefully responds with a `404 Not Found` page when a requested file does not exist.

## Project Structure

- `Server.h` / `Server.c`: Contains the `Server` struct and constructor to abstract away the low-level socket creation, binding, and listening setup.
- `HTTPRequest.h` / `HTTPRequest.c`: Handles parsing the raw incoming HTTP request string to extract the `Method`, `URI`, and `HTTPVersion`.
- `test.c`: The main entry point. Sets up the server, listens on port `8080`, and handles the request/response lifecycle. Also includes the file reading and routing logic.
- `public/`: The directory containing the static web files (e.g., `index.html`, `style.css`) that are served to clients.

## How to Compile and Run

1. **Compile the server**:
   Use `gcc` (or your preferred C compiler) to compile the source files into an executable.
   ```bash
   gcc Server.c HTTPRequest.c test.c -o webserver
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

- Currently single-threaded; it processes one request at a time sequentially. Future updates could implement multithreading (`pthread`) or multiprocessing (`fork()`) to handle concurrent clients.
- Currently, basic memory management is implemented, but handling edge cases with malformed requests could be improved for better security and stability.
