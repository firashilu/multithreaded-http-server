# Multithreaded HTTP Web Server in C

A web server written from scratch in C, using only POSIX sockets. It uses no external libraries or web frameworks.

The project is built in steps. The end goal is a server that:

- Parses HTTP requests and sends back proper HTTP responses
- Handles many clients at once with a thread pool
- Uses `epoll` (Linux) for efficient I/O under heavy traffic
- Keeps shared state safe with mutexes and avoids deadlocks

## Current Step: Basic Single-Client Server

The server currently:

- Listens for TCP connections on port `8080` (IPv4)
- Accepts one connection at a time
- Reads the request until the end of the HTTP headers (`\r\n\r\n`)
- Always replies with `hello`, using a valid HTTP/1.1 response
- Closes the connection after replying

## Build & Run

```sh
make
./server
```

Then, from another terminal:

```sh
curl http://localhost:8080
```

You can also open `http://localhost:8080` in a browser.
