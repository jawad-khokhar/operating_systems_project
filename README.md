# Operating Systems Project — Multi-Threaded HTTP Server

## Module Ownership & Integration
- **Thread Pool (Jawad):** `include/thread_pool.hpp`, `src/thread_pool.cpp` in `jawad-khokhar/operating_systems_project`
- **Active HTTP Parser & Server Build:** `include/http_parser.hpp`, `src/http_parser.cpp`, `src/server.cpp`, `src/main.cpp` (kept active because `src/server.cpp` invokes `parse_http_request`)
- **Teammate Prior Submission (Khadija Farooq — `dija464`):**
  - Repository: `https://github.com/dija464/web-server-JawadWorldProject` (branch `main`)
  - Commit: `08bef04aa49ff42c1ebc2a103a1eca53d497d2a3` (2026-12-13 21:38:14 +0000)
  - Files: `http_handler.h`, `http_handler.cpp`, `test_http_handler.cpp`, `www/hello.txt`, `www/index.html`, `.gitignore`
  - Integration note: Evaluated during staging; left outside the active `parse_http_request` compile path to avoid symbol/API conflicts while preserving full attribution.
