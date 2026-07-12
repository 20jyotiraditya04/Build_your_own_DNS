# DNS Forwarding Server in C++

A low-level DNS Forwarding Server built from scratch in **C++** using **POSIX UDP sockets**. This project implements the core mechanics of the DNS protocol by manually parsing binary DNS packets, forwarding queries to an upstream resolver, aggregating responses, and constructing valid DNS reply packets.

Developed as part of the **CodeCrafters "Build Your Own DNS Server" Challenge**, the project focuses on understanding DNS internals, binary network protocols, socket programming, and packet manipulation without relying on external networking libraries.

---

## ✨ Features

- Manual parsing of raw DNS packets according to **RFC 1035**
- UDP server implementation using POSIX sockets
- Dynamic parsing of DNS headers and question sections
- Support for forwarding DNS requests to a configurable upstream resolver
- Automatic splitting of multi-question DNS packets into individual upstream queries
- Aggregation of multiple upstream responses into a single DNS response
- Construction of binary DNS response packets from scratch
- Proper handling of DNS transaction IDs and header flags
- Dynamic command-line configuration of upstream resolver
- Reusable sockets using `SO_REUSEPORT`
- Zero external networking dependencies

---

# Architecture

```
                Incoming DNS Request
                        │
                        ▼
              +-------------------+
              |   UDP DNS Server  |
              +-------------------+
                        │
          Parse DNS Header & Questions
                        │
                        ▼
         Multi-question packet detected?
                 │               │
               Yes               No
                 │               │
                 ▼               ▼
     Split into individual   Forward directly
       DNS query packets
                 │
                 ▼
        Forward to Resolver
                 │
                 ▼
      Receive individual replies
                 │
                 ▼
      Aggregate Answer Sections
                 │
                 ▼
      Construct Final DNS Packet
                 │
                 ▼
         Send Response to Client
```

---

# DNS Packet Processing

The server manually processes every section of a DNS packet.

### Header

- Transaction ID
- QR flag
- Opcode
- Authoritative Answer
- Truncation
- Recursion Desired
- Response Code (RCODE)
- Question Count
- Answer Count
- Authority Count
- Additional Record Count

Header fields are extracted and reconstructed using bit masking and bitwise operations.

---

### Question Section

Each DNS question is parsed manually by traversing variable-length labels:

```
www.google.com

↓

03 'www'
06 'google'
03 'com'
00
```

The implementation dynamically calculates offsets without assuming fixed-length domain names.

---

### Answer Section

Instead of generating resource records manually, the server forwards each question to an upstream resolver and extracts only the Answer section from each reply.

All answer records are concatenated to generate the final response packet.

---

# Multi-Question Forwarding

One of the key features of this project is handling DNS packets containing multiple questions (`QDCOUNT > 1`).

Instead of forwarding the packet directly, the server:

1. Parses every individual question.
2. Creates a new DNS packet containing exactly one question.
3. Sends each packet to the upstream resolver.
4. Receives every response independently.
5. Extracts all Answer Resource Records.
6. Combines them into one final response.

```
Client Request

Question 1
Question 2
Question 3

        │

        ▼

Split

        │

 ┌──────┼──────┐
 │      │      │
 ▼      ▼      ▼
Q1     Q2     Q3

 │      │      │
 ▼      ▼      ▼
Resolver Resolver Resolver

 │      │      │

 └──────┼──────┘

        ▼

Aggregate Answers

        ▼

Single DNS Response
```

---

# Network Implementation

The server is implemented entirely using POSIX socket APIs.

- UDP sockets
- `socket()`
- `bind()`
- `recvfrom()`
- `sendto()`
- `setsockopt()`
- `SO_REUSEPORT`
- `inet_pton()`

No third-party networking libraries are used.

---

# Command Line Usage

The upstream resolver can be specified using the `--resolver` flag.

Example:

```bash
./dns_server --resolver 127.0.0.1:2053
```

If omitted, the server defaults to:

```
127.0.0.1:53
```

---

# Building

Compile using any modern C++ compiler.

```bash
g++ -std=c++17 -O2 main.cpp -o dns_server
```

Run:

```bash
./dns_server
```

Or with a custom resolver:

```bash
./dns_server --resolver 8.8.8.8:53
```

---

# Project Structure

```
.
├── main.cpp
└── README.md
```

---

# Implementation Highlights

### Manual Binary Packet Parsing

DNS packets are processed byte-by-byte without serialization libraries.

- Variable-length domain labels
- Header reconstruction
- Offset calculations
- Dynamic packet traversal

---

### Dynamic Packet Construction

Instead of modifying received packets in place, the server constructs fresh response packets by combining:

- New DNS Header
- Original Question Section
- Aggregated Answer Records

using raw memory operations (`memcpy`).

---

### Upstream Resolver Communication

For every parsed question:

- A temporary UDP socket is created
- A new DNS request is generated
- The upstream resolver is queried
- Responses are collected
- Answer sections are extracted

---

### Efficient Memory Handling

The implementation makes use of:

- `std::vector<unsigned char>`
- `memcpy`
- Stack-allocated buffers
- Minimal dynamic allocations

to efficiently manage binary packet data.

---

# Technologies Used

- C++
- C++17
- POSIX Socket API
- UDP Networking
- RFC 1035 DNS Protocol
- Linux System Programming

---

# Concepts Demonstrated

- Socket Programming
- Binary Protocol Parsing
- Network Packet Construction
- Bit Manipulation
- UDP Communication
- Systems Programming
- Memory Management
- Protocol Design
- DNS Internals

---

# Future Improvements

- DNS Name Compression (RFC 1035 pointers)
- TCP DNS Support
- IPv6 (AAAA) Enhancements
- Response Caching
- Concurrent Request Handling
- Timeout and Retry Logic
- EDNS Support
- DNSSEC Support
- Logging Framework
- Unit Tests

---

# Learning Outcomes

This project provided hands-on experience with:

- Designing network servers from scratch
- Parsing binary protocols manually
- Working with UDP sockets
- Understanding DNS packet formats
- Constructing protocol-compliant responses
- Handling variable-length binary data
- Implementing request forwarding architectures

---

# Acknowledgements

This project was built as part of the **CodeCrafters Build Your Own DNS Server Challenge**, an excellent hands-on platform for learning systems programming, networking, and protocol implementation from first principles.
