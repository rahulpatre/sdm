# sdm

Smart Download Manager — a C++ downloader built to combine multi-threaded HTTP downloads with LAN/P2P chunk sharing.

## The idea

Normal download managers speed things up by opening parallel connections to the same server. That helps one user, but if several devices on the same network pull the same large file, everyone ends up downloading the exact same bytes from the internet over and over.

The goal of `sdm` is a hybrid HTTP + P2P downloader where peers share chunks directly over LAN and only hit the origin server for pieces no one nearby has yet.

## How the pieces fit together

- **Chunked HTTP downloading:** Splits range-capable files into 16 MiB chunks pulled in parallel, falling back to a normal single-stream download when the server doesn't support byte ranges.
- **Direct-to-offset storage:** Pre-allocates the file and writes chunks straight to their byte offsets so pieces can arrive in any order (from HTTP or peers) with no merge step.
- **Content-based file IDing & verification:** URLs and filenames are unreliable — the same file can live on different mirrors or under different names. Using SHA-256 to fingerprint a file from sampled byte ranges and size lets `sdm` match identical files before downloading everything, and chunk hashes verify that data coming from peers isn't corrupted or tampered with.
- **Coordinator (tracker):** A lightweight server that maps file IDs to active peers and the chunks they hold, without proxying the actual file bytes.
- **Hybrid scheduling:** Coordinates HTTP range requests and peer transfers together, plus retries and resume support when connections drop.

## What's built so far

- **Parallel chunked HTTP downloads with automatic fallback:** Checks whether a URL supports byte ranges and reports its size before starting, handling redirects and filenames (`Content-Disposition` or URL path). Range-capable files are split into 16 MiB chunks downloaded concurrently across up to 4 `std::thread` workers (each with its own `libcurl` handle); everything else falls back to single-stream mode.
- **Direct-to-offset disk writes:** Pre-allocates the output file with `open` + `ftruncate` and writes each chunk straight to its byte offset via `pwrite`, avoiding locks and a separate file-merge step.
- **Hashing & throughput basics:** Measures wall-clock download time and speed (MB/s) with `std::chrono`, and wraps OpenSSL's `EVP` API for SHA-256 hashing.

## Where it's going

- Content-based file fingerprinting (sampled byte-range SHA-256) and per-chunk integrity verification.
- The coordinator/tracker service for peer and chunk discovery.
- LAN/P2P chunk exchange integrated alongside HTTP range requests.
- Dynamic worker scheduling, early error cancellation, retries, and resume support (plus a GUI later on).

## Build & run

Requires CMake (3.15+), a C++ compiler, `libcurl`, and OpenSSL (`libcurl4-openssl-dev` and `libssl-dev` on Ubuntu/Debian).

```bash
cmake -B build
cmake --build build
./build/sdm <URL>
```
