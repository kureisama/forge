# FORGE

**Real-Time AI Application Framework — Built From Scratch in C++20**

Forge is an open-source, real-time AI application framework built entirely from scratch in modern C++ (C++20). It demonstrates full-stack systems engineering — from low-level socket programming and concurrency to AI inference pipelines and plugin architectures — all in a single, cohesive project.

## What's Built From Scratch

- **Custom HTTP/1.1 Server** — built on raw sockets (Winsock/POSIX), no third-party networking libraries
- **Trie-based URL Router** — path parameters, middleware chains, method-based dispatch
- **Thread Pool** — work-stealing pool with `std::future` integration
- **Event Bus** — typed publish-subscribe system with wildcard support
- **Logger** — colored, timestamped, thread-safe, level-filtered output

## Architecture

```
Layer 5 — Demo Apps        ForgeChat, ForgeInsight, ForgeArena
Layer 4 — Plugin System    Dynamic module loading, lifecycle management
Layer 3 — Services         AI Pipeline, Data Store, Auth
Layer 2 — Networking       HTTP Server, WebSocket, Router          ✅
Layer 1 — Runtime          Event Loop, Thread Pool, Logger         ✅
Layer 0 — Foundation       Config, Platform Abstraction            ✅
```

## Quick Start

### Requirements
- C++20 compiler (GCC 12+, MSVC 2022, Clang 15+)
- CMake 3.25+

### Build
```bash
git clone https://github.com/YOUR_USERNAME/forge.git
cd forge
mkdir build && cd build
cmake .. -G "MinGW Makefiles"    # or "Unix Makefiles" on Linux
cmake --build . -j8
```

### Run
```bash
./bin/forge_server.exe    # Windows
./bin/forge_server         # Linux
```

Then open `http://localhost:9090` in your browser.

### API Endpoints
| Method | Path | Description |
|--------|------|-------------|
| GET | `/` | Landing page |
| GET | `/api/system/health` | Health check |
| GET | `/api/system/info` | System information |
| GET | `/api/greet/:name` | Greeting with path parameter |
| POST | `/api/echo` | Echo request body |

## Project Structure
```
forge/
├── CMakeLists.txt              # Root build config
├── src/
│   ├── main.cpp                # Entry point
│   ├── core/                   # Logger, Event Bus, Version
│   ├── runtime/                # Thread Pool
│   ├── net/                    # HTTP Server, Socket, Router, Request/Response
│   ├── ai/                     # AI/ML Pipeline (coming soon)
│   ├── data/                   # SQLite + Vector Store (coming soon)
│   └── plugin/                 # Plugin System (coming soon)
├── include/forge/              # Public headers (mirrors src/)
├── plugins/                    # Demo applications
├── frontend/                   # React frontends
├── tests/                      # Unit & integration tests
└── docs/                       # Documentation
```

## Roadmap

- [x] Foundation (Logger, Event Bus, Version)
- [x] Runtime (Thread Pool)
- [x] Networking (HTTP Server, Router, Request/Response)
- [ ] Data Layer (SQLite, Vector Store, Embeddings)
- [ ] AI Pipeline (Model Manager, Inference, Prompt Pipeline)
- [ ] Plugin System
- [ ] ForgeChat — AI Assistant Demo
- [ ] ForgeInsight — Real-Time Analytics Demo
- [ ] ForgeArena — AI Battle Simulator Demo

## License

MIT License — see [LICENSE](LICENSE) for details.
