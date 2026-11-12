# 🌐 PILLAR 3: COMPUTER NETWORKING & MODERN WEB PROTOCOLS
## *Granular 7-Day Mastery Roadmap, Daily Production Labs & Kernel Profiling Crucible (Days 15–21)*

> **Navigation:** [⬅️ Previous: Pillar 2: Operating Systems & Kernel Internals](../PILLAR_02_OPERATING_SYSTEMS_AND_KERNEL_INTERNALS/ROADMAP.md) | [🏠 Master Navigation Hub](../../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📖 Master Specification](MASTER_SPECIFICATION.md) | [Next: Pillar 4: Database Internals ➡️](../PILLAR_04_DATABASE_INTERNALS_AND_STORAGE_ENGINES/ROADMAP.md)

---

```
========================================================================================================================
                               PILLAR 3: 7-DAY NETWORKING & MODERN PROTOCOLS TOPOLOGY
========================================================================================================================

  [ DAY 15: LINK LAYER & ETHERNET ]    Ethernet II ──► MTU/MSS ──► ARP Cache ──► NIC DMA Rings (TSO/LRO/RSS, NAPI)
                                             │
  [ DAY 16: NETWORK LAYER & IP ]       IPv4/IPv6 Headers ──► CIDR Subnetting ──► OSPF Dijkstra ──► BGP-4 Anycast Edge
                                             │
  [ DAY 17: TCP LIFECYCLE & STATE ]    3-Way Handshake ──► ISN Spoof Guard ──► 4-Way FIN ──► TIME_WAIT (2MSL) & SYN Cookies
                                             │
  [ DAY 18: TCP CONGESTION CONTROL ]   Sliding Window (rwnd) ──► Nagle vs NODELAY ──► CUBIC Polynomial ──► Google BBR (BDP)
                                             │
  [ DAY 19: MODERN TRANSPORT: QUIC ]   UDP Minimalism ──► QUIC RFC 9000 ──► Transport HoL Elimination ──► 0-RTT Resumption
                                             │
  [ DAY 20: APPLICATION LAYER ]        HTTP/1.1 Pipelining ──► HTTP/2 Binary Frames & HPACK ──► HTTP/3 QPACK ──► gRPC Proto3
                                             │
  [ DAY 21: SECURITY & CAPSTONE ]      DNS Hierarchy ──► TLS 1.3 ECDHE (X25519) ──► HKDF ──► mTLS ──► 10M Edge Ingress
========================================================================================================================
```

---

## 🧭 CURRICULUM OVERVIEW & PEDAGOGICAL STANDARD

Distributed computing is bound by network physics. High-throughput distributed systems require mechanical sympathy with physical packet serialization, NIC interrupt moderation, kernel ring buffers, wire protocol state machines, congestion bottlenecks, and cryptographic handshakes.

Every day in this 7-day curriculum adheres to our publication-grade standard:
1. **Theoretical Deep-Dive & Mathematical Invariants:** Concrete formulas (Bandwidth-Delay Product $	ext{BDP} = 	ext{Bandwidth} 	imes 	ext{RTT}$, Mathis Throughput Formula, CUBIC Window Growth $W(t) = C(t-K)^3 + W_{max}$, Kleinrock BBR Invariants, CIDR Longest Prefix Match).
2. **5W1H Systems Dimension:** What, Who, When, Where, Why, and How.
3. **Protocol Wire Diagrams & Blueprints:** ASCII byte-level memory layouts of Ethernet frames, IP headers, TCP options, QUIC packets, and TLS key schedules.
4. **Hands-On Production Lab:** Zero-allocation, production code in modern C++20.
5. **Kernel & Wire Profiling Protocol:** Measuring packet flows using Linux `tcpdump`, `ethtool -S`, `ip route`, `ss -ti`, and eBPF network tracepoints.
6. **Senior / Principal Spoken Interview Drill:** Verbatim 20–30s verbal responses with trade-off defense.

---

## 📅 DAY-BY-DAY CURRICULUM & PRODUCTION LAB SYLLABUS

### 📍 [DAY 15: Link Layer, Physical Silicon, Ethernet Frames & NIC Hardware Offloads](Day_15_Link_Layer_Physical_Silicon_Ethernet_Frames_and_NIC_Hardware_Offloads.md)
* **Pedagogical Objective:** Master physical packet serialization, Ethernet II frame layouts, MAC addressing, MTU vs MSS calculations, IEEE 802.1Q VLAN tagging, ARP cache resolution, NIC DMA ring buffers (RX/TX rings), and hardware offloads (TSO, LRO, RSS Toeplitz hashing, and NAPI polling).
* **5W1H Taxonomy Focus:**
  * *What:* Ethernet frame framing (Preamble, SFD, Destination/Source MAC, EtherType, Payload, FCS CRC32), NIC RX/TX rings, and NAPI interrupt moderation.
  * *Why:* Per-packet CPU interrupts at 100 GbE (148.8M pps) cause interrupt storms and total CPU saturation. Hardware offloads shift framing and hashing to silicon.
  * *How:* Configuring Receive Side Scaling (RSS) to spread TCP flows across CPU cores, and enabling TCP Segmentation Offload (TSO) to bypass kernel TCP slicing.
* **Network Architecture Blueprint:**
  ```
  Physical Wire (100 GbE) ──► PHY / MAC Silicon Layer ──► NIC RX Ring Buffer (DMA to Host RAM)
                                                                 │
                                ┌────────────────────────────────┴────────────────────────────────┐
                                ▼                                                                 ▼
                [ Hardware RSS Toeplitz Hashing ]                               [ NAPI Interrupt Mitigation ]
                Hash(SrcIP, DstIP, SrcPort, DstPort)                            Hard IRQ raises SoftIRQ (NET_RX_SOFTIRQ)
                Directs Flow to Core-Specific RX Queue                          Kernel polls ring in batch (budget=64 pkts)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_15_raw_ethernet_framer.cpp`
  - **Task:** Implement a zero-allocation raw Ethernet frame serializer and deserializer in C++20 with SIMD-accelerated CRC32-IEEE checksum computation (`_mm_crc32_u64` / `PCLMULQDQ`) and an ARP cache hash table with TTL eviction.
* **Kernel Profiling Drill:**
  - `ethtool -S eth0 | grep -E "rx_packets|tx_packets|rx_no_buffer_rx_add_frags"`
  - `ethtool -k eth0 | grep -E "tcp-segmentation-offload|receive-offload"`
* **Senior Spoken Drill (20–30s):**
  > *"At modern 100 GbE line rates, individual packet handling exhausts CPU budgets; a 64-byte frame arrives every 6.7 nanoseconds. High-performance systems rely on NIC hardware offloads: RSS computes a 4-tuple Toeplitz hash in silicon to pin flows to dedicated CPU cores, NAPI switches the kernel from interrupt-driven to polling mode during high load, and TSO allows the TCP stack to emit 64 KB buffers while the NIC chops them into 1500-byte MTU frames."*

---

### 📍 [DAY 16: Network Layer, IP Routing, CIDR Subnetting & BGP Anycast](Day_16_Network_Layer_IP_Routing_CIDR_Subnetting_and_BGP_Anycast.md)
* **Pedagogical Objective:** Master IPv4 and IPv6 header bitfields, CIDR subnetting bitwise arithmetic, Longest Prefix Match (LPM) routing tables, interior gateway protocols (OSPF Dijkstra), exterior gateway protocols (BGP-4 path vector), and global edge ingress architecture via BGP Anycast.
* **5W1H Taxonomy Focus:**
  * *What:* 20-byte IPv4 headers vs 40-byte IPv6 fixed headers, CIDR bitmasks (/24, /16, /8), and BGP Autonomous System (AS) path vector routing.
  * *Why:* Internet routing lacks central coordinators; BGP Anycast allows geographically dispersed data centers to announce the identical IP address, routing clients to the topologically nearest POP.
  * *How:* Implementing hardware/software Longest Prefix Match using the DIR-24-8 two-level direct lookup algorithm.
* **Network Architecture Blueprint:**
  ```
                       BGP ANYCAST GLOBAL EDGE INGRESS (IP: 198.51.100.1)
                                      /                                              Client in Tokyo (AS 2500)                    Client in London (AS 1300)
                             │                                             │
                             ▼                                             ▼
             [ POP Tokyo - AS 13335 ]                      [ POP London - AS 13335 ]
             Announces 198.51.100.0/24                     Announces 198.51.100.0/24
             Shortest AS-Path: 2 hops                      Shortest AS-Path: 2 hops
  ```
* **Daily Production Lab:**
  - **Filename:** `day_16_cidr_routing_radix_trie.cpp`
  - **Task:** Build a high-throughput, cache-aligned DIR-24-8 Longest Prefix Match (LPM) IPv4 routing table in C++20 capable of 100 million lookups per second with constant $O(1)$ memory accesses.
* **Kernel Profiling Drill:**
  - `ip route show table main`
  - `traceroute -I -q 1 1.1.1.1`
* **Senior Spoken Drill (20–30s):**
  > *"BGP Anycast allows hundreds of edge points of presence across the globe to announce the same IP prefix via BGP-4. Internet routers forward traffic along the shortest AS-PATH, naturally distributing traffic to the topologically closest data center and mitigating DDoS attacks. Because routing flaps can steer mid-flight TCP packets to a different POP, Anycast gateways terminate TCP using stateless load-balancing layers like Maglev or Katran."*

---

### 📍 [DAY 17: Transport Layer I: TCP Connection Lifecycle, Handshake & TIME_WAIT Mechanics](Day_17_Transport_Layer_TCP_Connection_Lifecycle_Handshake_and_TIME_WAIT_Mechanics.md)
* **Pedagogical Objective:** Master the TCP state machine, 3-way handshake mechanics, Initial Sequence Number (ISN) PRNG generation, TCP Options (MSS, Window Scale, SACK-Permitted, Timestamps), 4-way connection teardown, TIME_WAIT state 2MSL mathematical necessity, ephemeral port exhaustion, and SYN Flood defense via cryptographic SYN Cookies.
* **5W1H Taxonomy Focus:**
  * *What:* The 11 states of the TCP Finite State Machine (FSM), TCB (Transmission Control Block), and `tcp_tw_reuse`.
  * *Why:* Reusing sockets immediately without TIME_WAIT risks delayed duplicate segments from older incarnations corrupting newly opened connections.
  * *How:* Computing SYN Cookies: $ISN = 	ext{Hash}(SrcIP, DstIP, SrcPort, DstPort, Secret) + t + 	ext{MSS\_Index}$.
* **TCP State Machine Blueprint:**
  ```
     CLIENT                                                               SERVER
  [ CLOSED ]                                                            [ LISTEN ]
       │  SYN, Seq = x                                                      │
       ├───────────────────────────────────────────────────────────────────►│  (SYN_RECEIVED)
       │                                                                    │  Pushes to SYN queue / Cookie
       │  SYN-ACK, Seq = y, Ack = x + 1                                     │
       │◄───────────────────────────────────────────────────────────────────┤
  (ESTABLISHED)                                                             │
       │  ACK, Ack = y + 1                                                  │
       ├───────────────────────────────────────────────────────────────────►│  (ESTABLISHED)
       │                                                                       Pushes to Accept queue
  ```
* **Daily Production Lab:**
  - **Filename:** `day_17_tcp_fsm_handshake_simulator.cpp`
  - **Task:** Build an exact TCP Finite State Machine (FSM) simulator in C++20 tracking socket state transitions, sequence/acknowledgment numbers, retransmission timers, and cryptographic SYN Cookie validation.
* **Kernel Profiling Drill:**
  - `ss -tan state time-wait | wc -l`
  - `netstat -st | grep -E "SYNs to LISTEN|TCPTimeWaitOverflow"`
* **Senior Spoken Drill (20–30s):**
  > *"The TCP TIME_WAIT state lasts for 2MSL (typically 60 seconds) to ensure that the final ACK was delivered and that all delayed duplicate segments expire before the same 4-tuple socket can be allocated to a new connection. Under high connection churn, this exhausts the 65,535 ephemeral port range. We resolve this not by disabling TIME_WAIT via `SO_LINGER(0)`, but by enabling `tcp_tw_reuse` with TCP timestamps or utilizing connection pools and reverse proxies."*

---

### 📍 [DAY 18: Transport Layer II: TCP Congestion Control, Sliding Window, CUBIC vs BBR & SACK](Day_18_TCP_Congestion_Control_Sliding_Window_CUBIC_vs_BBR_and_SACK.md)
* **Pedagogical Objective:** Master sliding window flow control ($rwnd$), zero-window probes, Silly Window Syndrome, Nagle's algorithm vs `TCP_NODELAY`, packet loss detection (Triple Duplicate ACK vs RTO), Selective Acknowledgment (SACK), CUBIC polynomial congestion control, and Google BBR model-based congestion control.
* **5W1H Taxonomy Focus:**
  * *What:* Congestion window ($cwnd$), Slow Start, Congestion Avoidance, Fast Retransmit, and Bandwidth-Delay Product ($	ext{BDP}$).
  * *Why:* Loss-based congestion algorithms like Reno and CUBIC interpret packet drops as congestion, inadvertently filling shallow buffers (bufferbloat) and collapsing on wireless links with random packet loss.
  * *How:* BBR operates at the Kleinrock optimal point, measuring maximum delivery rate ($BtlBw$) and minimum round-trip time ($RTprop$) independently.
* **Congestion Control Comparison Blueprint:**
  ```
  WINDOW-BASED (CUBIC) : Fills router buffer until packets drop! ──► Induces High Latency (Bufferbloat)
  MODEL-BASED (BBR)    : Operates at Kleinrock's optimal point:
                         Bottleneck Bandwidth (BtlBw) x Min RTT (RTprop) = BDP
                         Paces packets at exact wire rate ──► Maximizes Throughput with Zero Queue Build-up!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_18_congestion_control_simulator.cpp`
  - **Task:** Build a discrete-event network simulator in C++20 modeling a dumbbell bottleneck link; simulate TCP Reno, CUBIC, and BBR under variable RTT and random packet loss rates.
* **Kernel Profiling Drill:**
  - `ss -ti dst 1.1.1.1` (inspecting `cwnd`, `rtt`, `rto`, `pacing_rate`)
  - `sysctl net.ipv4.tcp_congestion_control`
* **Senior Spoken Drill (20–30s):**
  > *"Traditional TCP congestion control like CUBIC is loss-based: it increases `cwnd` until router queues overflow and drop packets, creating severe bufferbloat and tail-latency spikes. Google's BBR is model-based: it continuously estimates bottleneck bandwidth and minimum RTT independently to pace transmissions at the physical Bandwidth-Delay Product. This delivers maximum throughput while keeping queuing delays near zero."*

---

### 📍 [DAY 19: Modern Transport: UDP, QUIC Protocol, 0-RTT & HoL Blocking Elimination](Day_19_Modern_Transport_UDP_QUIC_Protocol_0_RTT_and_HoL_Blocking_Elimination.md)
* **Pedagogical Objective:** Master UDP header minimalism (8 bytes), the fundamental architectural flaws of TCP on the modern interactive web (Transport Head-of-Line blocking, ossification, multi-RTT connection setup), QUIC (RFC 9000) wire mechanics, multiplexed independent streams, 0-RTT resumption, and Connection IDs (CID) for seamless client network migration.
* **5W1H Taxonomy Focus:**
  * *What:* QUIC Long and Short packet headers, variable-length integer encoding, frame types (STREAM, ACK, CRYPTO), and Connection IDs.
  * *Why:* In TCP, a single dropped packet stalls the entire byte stream across all multiplexed requests. QUIC isolates packet loss to the single affected stream.
  * *How:* Encoding cryptographic TLS 1.3 handshakes directly into QUIC Initial packets, enabling 0-RTT resumption using Pre-Shared Keys (PSK).
* **Head-of-Line Blocking Elimination Blueprint:**
  ```
  TCP + HTTP/2 MULTIPLEXING:
  Packet 1 [Stream A] | Packet 2 [Stream B (DROPPED!)] | Packet 3 [Stream C]
  Kernel TCP Receiver: Holds Packet 3 in buffer until Packet 2 is retransmitted!
  ──► Stream C is blocked by Stream B's loss! (Transport Head-of-Line Blocking)

  QUIC + HTTP/3 INDEPENDENT STREAMS:
  Packet 1 [Stream A] | Packet 2 [Stream B (DROPPED!)] | Packet 3 [Stream C]
  QUIC Receiver: Delivers Stream A and Stream C immediately to User-Space!
  ──► Only Stream B waits for retransmission! Zero cross-stream HoL blocking!
  ```
* **Daily Production Lab:**
  - **Filename:** `day_19_quic_packet_framing_engine.cpp`
  - **Task:** Implement a C++20 QUIC packet serializer/deserializer with variable-length integer encoding (RFC 9000 Section 16), Long/Short header parsers, and independent stream frame multiplexing.
* **Kernel Profiling Drill:**
  - `tcpdump -i any -nn udp port 443 -vv`
  - `qlog` visual trace inspection of QUIC stream multiplexing.
* **Senior Spoken Drill (20–30s):**
  > *"HTTP/2 solved application Head-of-Line blocking by multiplexing multiple requests over a single TCP connection, but created severe transport HoL blocking: if one TCP packet is dropped, the entire connection halts. QUIC solves this by operating over UDP and managing streams independently in user-space. Dropped packets only stall their individual stream, while client Connection IDs allow seamless Wi-Fi to cellular roaming without resetting connections."*

---

### 📍 [DAY 20: Application Layer: HTTP/1.1 vs HTTP/2 Binary Framing, HPACK, HTTP/3, WebSockets & gRPC](Day_20_Application_Layer_HTTP1_vs_HTTP2_Binary_Framing_HPACK_HTTP3_WebSockets_and_gRPC.md)
* **Pedagogical Objective:** Master the evolution of web application protocols: HTTP/1.1 keep-alive and pipelining, HTTP/2 binary framing layer (HEADERS, DATA, SETTINGS, RST_STREAM), HPACK header compression (Static Table of 61 entries, dynamic eviction, Huffman encoding), HTTP/3 over QUIC with QPACK, WebSockets (RFC 6455) full-duplex framing, Server-Sent Events (SSE), and gRPC over HTTP/2 with Protocol Buffers.
* **5W1H Taxonomy Focus:**
  * *What:* 9-byte HTTP/2 frame header, stream states, HPACK index representation, and gRPC 5-byte length-prefixed framing.
  * *Why:* Plaintext HTTP/1.1 headers duplicate kilobytes of repetitive cookies and user-agent strings per request; gRPC and HPACK slash network serialization latency.
  * *How:* Static and Dynamic table eviction algorithms with sliding window limits.
* **Application Protocols Comparison Blueprint:**
  ```
  PROTOCOL      TRANSPORT   FRAMING     COMPRESSION  STREAMING               HEAD-OF-LINE BLOCKING
  HTTP/1.1      TCP         ASCII Text  gzip/brotli  Chunked                 Severe (Application HoL)
  HTTP/2        TCP         Binary      HPACK        Multiplexed (Streams)   Transport HoL (TCP drop halts all)
  HTTP/3        QUIC (UDP)  Binary      QPACK        Multiplexed (QUIC)      ELIMINATED
  WebSockets    TCP         Binary/Text None         Full-Duplex (Raw)       None (Single stream)
  gRPC          HTTP/2      Protobuf    HPACK+Snappy Bi-directional Streams Transport HoL (mitigated via QUIC)
  ```
* **Daily Production Lab:**
  - **Filename:** `day_20_hpack_binary_frame_parser.cpp`
  - **Task:** Build an HTTP/2 binary frame parser and HPACK encoder/decoder in C++20 with static table lookups, dynamic table eviction, and Huffman bitstream unpacking.
* **Kernel Profiling Drill:**
  - `curl -v --http2 https://cloudflare.com`
  - `nghttp -nv https://cloudflare.com`
* **Senior Spoken Drill (20–30s):**
  > *"HTTP/1.1 was text-based and suffered from request-response head-of-line blocking. HTTP/2 replaced text with a binary framing layer of interleaved streams and introduced HPACK header compression. However, TCP's underlying byte-stream ordering caused transport HoL blocking on lossy networks. HTTP/3 moves this framing on top of QUIC's native independent streams using QPACK to deliver true non-blocking parallel delivery."*

---

### 📍 [DAY 21: Network Security, TLS 1.3 Handshake, HKDF, mTLS, DNS & Pillar 3 Capstone Crucible](Day_21_Network_Security_TLS_1_3_Handshake_HKDF_mTLS_DNS_and_Pillar_3_Capstone_Crucible.md)
* **Pedagogical Objective:** Master DNS hierarchical resolution, record types (A, AAAA, CNAME, ALIAS), DNS-over-HTTPS (DoH), TLS 1.3 1-RTT handshake mechanics, ECDHE key exchange over Curve25519, HKDF key derivation schedule (Early, Handshake, Master secrets), mutual TLS (mTLS) with SPIFFE/SPIRE x509 SVID identity, and execute the Pillar 3 Capstone Crucible.
* **5W1H Taxonomy Focus:**
  * *What:* TLS 1.3 RFC 8446 state machine, ClientHello `key_share`, HKDF-Extract and HKDF-Expand, and mTLS client certificates.
  * *Why:* TLS 1.2 required 2-RTT round-trips before application data could flow and supported obsolete insecure ciphers. TLS 1.3 enforces forward secrecy and completes in 1-RTT (or 0-RTT).
  * *How:* Deriving session keys via ephemeral Diffie-Hellman secrets fed into HKDF key schedules.
* **TLS 1.3 Handshake & Key Schedule Blueprint:**
  ```
  CLIENT                                                                   SERVER
  ClientHello                                                              
  + Supported Groups (X25519)                                              
  + Key Share (Client Public Key) ────────────────────────────────────────► ServerHello
                                                                            + Key Share (Server Public Key)
                                  ◄──────────────────────────────────────── {EncryptedExtensions}
                                                                            {Certificate}
                                                                            {CertificateVerify}
                                                                            {Finished}
  [ DERIVE HANDSHAKE KEYS via HKDF ]                                       [ DERIVE HANDSHAKE KEYS via HKDF ]
  {Finished}                     ────────────────────────────────────────►
  [ DERIVE 1-RTT APPLICATION KEYS ]                                         [ DERIVE 1-RTT APPLICATION KEYS ]
  Application Data               ◄════════════════════════════════════════► Application Data
  ```
* **Pillar 3 Capstone Crucible & Mock Interview:**
  * **System Design Problem:** *"Design a High-Throughput Global Edge Ingress & TLS 1.3 Termination Gateway handling 10,000,000 concurrent connections across 50 Points of Presence with BGP Anycast, Maglev L4 consistent hashing, QUIC acceleration, and Zero-Copy kernel bypass."*
  * **Verbatim Spoken Defense:** Synthesizing all of Pillar 3 under 45-minute Principal Systems Architect interview conditions.

---

## ⚖️ SENIOR & STAFF CANDIDATE EVALUATION RUBRIC (PILLAR 3)

```
┌──────────────────────────────┬─────────────────────────────────────────────────────────┬─────────────────────────────────────────────────────────┐
│ EVALUATION DIMENSION         │ SENIOR SYSTEMS ENGINEER (L5)                            │ STAFF / PRINCIPAL SYSTEMS ARCHITECT (L6/L7+)            │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 1. Link Layer & Physical NIC │ Knows Ethernet frames and MTU/MSS sizes.                │ Explains NIC ring buffers, TSO/LRO offloads, RSS        │
│                              │ Understands MAC addressing and basic ARP resolution.    │ Toeplitz hashing, and NAPI interrupt budget tuning.     │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 2. Routing & Subnetting      │ Calculates CIDR subnets and routes packets with static  │ Architectures BGP Anycast global edge ingress; designs  │
│                              │ gateways. Understands basic OSPF and traceroute hops.   │ DIR-24-8 zero-allocation LPM lookup engines for DPDK.   │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 3. Transport Protocols       │ Diagnoses TIME_WAIT port exhaustion; tunes basic        │ Explains BBR Kleinrock optimal point vs CUBIC curves;   │
│                              │ sysctls (tcp_tw_reuse). Understands TCP 3-way handshake.│ proves mathematical necessity of 2MSL; writes FSMs.     │
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 4. Modern Web & QUIC         │ Differentiates HTTP/1.1 vs HTTP/2 multiplexing.         │ Diagnoses transport HoL blocking in HTTP/2; implements   │
│                              │ Uses WebSockets and gRPC for client-server streaming.   │ QUIC RFC 9000 framing, QPACK tables, and 0-RTT handoffs.│
├──────────────────────────────┼─────────────────────────────────────────────────────────┼─────────────────────────────────────────────────────────┤
│ 5. Security & TLS 1.3        │ Configures HTTPS certs and reverse proxy TLS offload.   │ Traces 1-RTT ECDHE handshakes, HKDF key derivation,     │
│                              │ Understands public/private key cryptography.            │ and architects mTLS mesh architectures with SPIFFE/SPIRE│
└──────────────────────────────┴─────────────────────────────────────────────────────────┴─────────────────────────────────────────────────────────┘
```

---

> **Navigation:** [⬅️ Previous: Pillar 2: Operating Systems & Kernel Internals](../PILLAR_02_OPERATING_SYSTEMS_AND_KERNEL_INTERNALS/ROADMAP.md) | [🏠 Master Navigation Hub](../../CS_AND_SYSTEMS_ENGINEERING_ROADMAP.md) | [📖 Master Specification](MASTER_SPECIFICATION.md) | [Next: Pillar 4: Database Internals ➡️](../PILLAR_04_DATABASE_INTERNALS_AND_STORAGE_ENGINES/ROADMAP.md)
