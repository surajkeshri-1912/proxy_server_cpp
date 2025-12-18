# Multithreaded HTTP Proxy Server with LRU Cache (C++)

A high-performance **multithreaded HTTP proxy server** built in **C++** using low-level socket programming.  
The proxy efficiently handles **concurrent client connections**, supports **HTTP GET response caching using an LRU policy**, and enables **HTTPS traffic via CONNECT tunneling**.

---

## ✨ Features

- Multithreaded server using a **custom thread pool**
- **Thread-safe LRU cache** implemented with hash maps and doubly linked lists
- **O(1)** average-time cache lookup and eviction
- HTTP GET response caching reducing repeated request latency by **80–90%**
- Lightweight HTTP request parser
- Streaming response forwarding while caching in parallel
- **HTTPS CONNECT tunneling** with bidirectional byte forwarding
- Cache metrics and logging for runtime analysis
- Portable build system using **CMake**

---

## 🧭 Request Flow (Flowchart)

The following flowchart shows the **complete lifecycle of a client request**, including GET caching and HTTPS CONNECT handling:

![Request Flowchart](Flowchart.png)

---

## 🏗 Architecture Overview

The architecture below illustrates **component-level interactions** between the client, proxy server, cache layer, and origin server:

![Proxy Server Architecture](Arch.png)

---

## 📂 Folder Structure

```
proxy_server_cpp/
│
├── include/
│   ├── ClientConnection.hpp
│   ├── HTTPParser.hpp
│   ├── LRUCache.hpp
│   ├── ProxyServer.hpp
│   └── ThreadPool.hpp
│
├── src/
│   ├── ClientConnection.cpp
│   ├── HTTPParser.cpp
│   ├── LRUCache.cpp
│   ├── ProxyServer.cpp
│   ├── ThreadPool.cpp
│   └── main.cpp
│
├── Flowchart.png
├── Arch.png
├── CMakeLists.txt
└── README.md
```

---

## ⚙️ Build Instructions

### Prerequisites
- Linux / macOS
- GCC or Clang with **C++17 support**
- CMake ≥ 3.10

### Build
```bash
git clone https://github.com/<your-username>/proxy_server_cpp.git
cd proxy_server_cpp

mkdir build
cd build
cmake ..
make
```

---

## ▶️ Run

```bash
./proxy
```

### Default Configuration
- **Port:** 8080
- **Thread pool size:** 8
- **Cache size:** 200 MB

---

## 🧪 Testing & Benchmarking

### Test with curl
```bash
curl -x http://localhost:8080 http://example.com -o /dev/null -s -w "Time: %{time_total}\n"
```

---

## 📊 Cache Design (LRU)

- Uses **Least Recently Used (LRU)** eviction policy
- Data Structures:
  - `unordered_map` for O(1) lookup
  - `std::list` for O(1) reordering and eviction
- Protected by `std::shared_mutex` for concurrency
- Cache size managed in **bytes**, not number of entries

---

## 🔐 HTTPS CONNECT Handling

- Supports HTTPS using the **CONNECT method**
- Establishes a **transparent TCP tunnel**
- Uses `select()` to forward bytes bidirectionally
- No TLS decryption — behaves like a real-world proxy

---

## 👤 Author

**Suraj Keshri**  
LinkedIn: https://www.linkedin.com/in/suraj-keshri1912  
LeetCode: https://leetcode.com/u/Suraj-1912  

---

### 🎯 Interview Tip
Focus on **concurrency, thread safety, O(1) cache design, and HTTPS tunneling**.
