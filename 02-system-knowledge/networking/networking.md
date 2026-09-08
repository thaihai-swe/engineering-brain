---
Tags:
---
# networking

> [!note]+ Network Stack
> ![](images/networking-03.png)
> 

> [!note]+ Application Layer
> > [!note]+ Responsibility
> > The main job of the application layer is to enable end-users to access the Internet via a number of applications. This involves:
> > 
> > - **Writing data off to the network** in a format that is compliant with the protocol in use.
> > - **Reading data** from the end-user.
> > - **Providing useful applications** to end users.
> > - Some applications also ensure that the data from the end-user is in the correct format.
> > - Error handling and recovery is also done by some applications.
> 
> - **Definition**: The Application Layer provides the interface between user applications (e.g., browsers, email clients, APIs) and the underlying network stack. It handles data formatting, user interactions, and application-specific protocols.
> - **Role in TCP/IP**: It’s responsible for creating, sending, and interpreting data in a format that applications understand, relying on lower layers (Transport, Network, etc.) for delivery.
> 
> > [!note]+ Functions:
> > - **Data Generation and Processing**:
> >     - Generates data for transmission (e.g., a JSON payload for an API request).
> >     - Interprets received data (e.g., parsing an HTML response).
> > - **Protocol-Specific Communication**:
> >     - Defines how applications communicate (e.g., HTTP for web, SMTP for email).
> >     - Handles session management, authentication, and encryption (e.g., TLS for HTTPS).
> > - **User Interaction**:
> >     - Provides interfaces for users (e.g., a browser rendering a webpage).
> >     - Manages application-specific logic (e.g., file transfers via FTP).
> > - **Error Handling**:
> >     - Processes application-level errors (e.g., HTTP 404 Not Found, DNS resolution failures).
> 
> > [!note]+ Key protocol
> > > [!note]+ HTTP/HTTPS (HyperText Transfer Protocol / Secure)
> > > - **Purpose**: Powers web communication (e.g., fetching webpages, APIs).
> > > - **Port**: 80 (HTTP), 443 (HTTPS).
> > > - **Key Features**:
> > >     - Stateless (each request is independent unless sessions are managed).
> > >     - Methods: GET, POST, PUT, DELETE, etc.
> > >     - Status codes: 200 (OK), 404 (Not Found), 500 (Server Error).
> > >     - HTTPS uses TLS for encryption.
> > > 
> > 
> > > [!note]+ DNS
> > > - **Purpose**: Translates domain names (e.g., google.com) to IP addresses (e.g., 142.250.190.78).
> > > - **Port**: 53 (UDP for queries, TCP for zone transfers).
> > > - **Key Features**:
> > >     - Hierarchical (root servers, TLDs, domain servers).
> > >     - Caching to reduce latency.
> > 
> > > [!note]+ SMTP
> > > - **Purpose**: Sends and relays email between servers.
> > > - **Port**: 25, 587 (submission), 465 (SMTPS with TLS).
> > > - **Key Features**:
> > >     - Works with IMAP/POP3 for receiving emails.
> > >     - Supports authentication and encryption.
> > 
> > > [!note]+ FTP/SFTP (File Transfer Protocol / Secure)
> > > - **Purpose**: Transfers files between systems.
> > > - **Port**: 21 (FTP), 22 (SFTP, uses SSH).
> > > - **Key Features**:
> > >     - FTP is unencrypted; SFTP uses SSH for security.
> > >     - Supports upload, download, and file management.
> > 
> > > [!note]+ Websocket
> > > - **Purpose**: Enables real-time, two-way communication (e.g., for chat apps, live updates).
> > > - **Port**: Typically 80 or 443 (shared with HTTP/HTTPS).
> > > - **Key Features**:
> > >     - Persistent connections, unlike HTTP’s request-response model.
> > >     - Low latency, ideal for real-time apps.
> > 
> > > [!note]+ gRPC
> > > - **Purpose**: High-performance RPC framework for microservices, using HTTP/2 and Protocol Buffers.
> > > - **Port**: Typically 443 or custom.
> > > - **Key Features**:
> > >     - Faster than REST due to binary serialization.
> > >     - Supports streaming and bidirectional communication.
> > > - 
> > 
> 

> [!note]+ Transport Layer
> > [!note]+ Responsibility
> > - **Extends network to the applications**: the transport layer takes messages from the network to applications. In other words, while the network layer (directly below the transport layer) transports messages from one end-system to another, the transport layer delivers the message to and from the relevant application *on* an end-system.
> > - **Logical application-to-application delivery**, the transport layer makes it so that applications can address other applications on other end-systems directly. This is true even if it exists halfway across the world. So it provides a layer of **abstraction**.
> > - **Segments data**. The transport layer also divides the data into manageable pieces called ‘segments’ or ‘datagrams.’
> > - **Can allow multiple conversations**. Tracks each application to application connection or ‘conversation’ separately, which can allow multiple conversations to occur at once.
> > - **Multiplexes & demultiplexes data**. It ensures that the data reaches the relevant application *within* an end-system. So if multiple packets get sent to one host, each will end up at the correct application.
> > 
> 
> - **Definition**: The Transport Layer manages the transfer of data between two devices, providing services like reliability, flow control, and error correction. It breaks Application Layer data into segments and ensures they reach the destination correctly (or not, depending on the protocol).
> - **Role in TCP/IP**: Acts as a middleman between the Application Layer (e.g., HTTP, DNS) and the Network Layer (e.g., IP), handling how data is sent and received.
> - **Key Focus for Engineers**: You’ll choose between TCP (reliable) and UDP (fast) based on your app’s needs, configure ports, and debug issues like timeouts or packet loss.
> 
> > [!note]+ Function
> > - **Data Segmentation**:
> >     - Breaks Application Layer data into smaller segments (TCP) or datagrams (UDP) for transmission.
> >     - Reassembles segments at the destination.
> > - **Reliability (TCP only)**:
> >     - Ensures data arrives in order, without loss or duplication, using acknowledgments and retransmissions.
> > - **Flow Control**:
> >     - Prevents overwhelming the receiver by managing data flow (e.g., TCP’s sliding window).
> > - **Error Detection and Correction**:
> >     - Detects corrupted data (e.g., via checksums) and retransmits if needed (TCP only).
> > - **Multiplexing**:
> >     - Allows multiple applications to share the same network connection using ports (e.g., HTTP on port 80, HTTPS on 443).
> > - **Connection Management (TCP only)**:
> >     - Establishes and terminates connections (e.g., TCP’s three-way handshake).
> 
> > [!note]+ Protocol
> > | **Feature** | **TCP** | **UDP** |
> > | --- | --- | --- |
> > | Message Type | Segments | Datagrams |
> > | Delivery Order | Reliable, in-order delivery | No guarantee of order |
> > | Error Detection | Detects and corrects modifications | Detects modifications but doesn't correct them |
> > | Reliability | Ensures reliable delivery | Does not ensure reliable delivery |
> > | Flow Control | Manages traffic volumes appropriately | No flow control |
> > | Speed | Slower due to overhead | Faster due to reduced overhead |
> > | Common Uses | HTTP/HTTPS, Email (SMTP), File Transfers (FTP,FSTP) | DNS, Live Streaming, VoIP |
> > |   |   |   |

> [!note]+ Network Layer
> The network layer is to allow end systems to exchange information through intermediate systems called **routers**. The unit of information in the network layer is called a **packet**.
> 
> - **Definition**: The Network Layer provides the means to route and deliver data packets from a source device to a destination device, potentially across multiple interconnected networks. It uses logical addresses (e.g., IP addresses) to identify devices globally, unlike the physical addresses (e.g., MAC) used in lower layers.
> - **Role in TCP/IP**: It acts as the "post office" of the network stack, determining the best path for packets based on routing tables and handling fragmentation if packets are too large for a link. It receives segments from the Transport Layer (e.g., TCP or UDP) and encapsulates them into packets for transmission.
> 
> > [!note]+ Key function
> > - **Logical Addressing**:
> >     - Assigns unique IP addresses to devices for global identification (e.g., IPv4: 192.168.1.1; IPv6: 2001:db8::1).
> >     - Supports public (internet-routable) and private (internal) addresses.
> > - **Routing**:
> >     - Determines the optimal path for packets using routing protocols and tables.
> >     - Handles forwarding between networks via routers.
> > - **Fragmentation and Reassembly**:
> >     - Breaks large packets into smaller fragments if needed (e.g., due to MTU limits) and reassembles them at the destination.
> > - **Error Reporting**:
> >     - Detects issues like unreachable hosts but doesn't guarantee delivery (that's Transport Layer's job).
> > - **Path Determination**:
> >     - Uses metrics like hop count or bandwidth to choose routes.
> 
> > [!note]+ Protocol
> > > [!note]+ IP (internet protocol)
> > > Purpose: The core protocol for addressing and routing packets across networks.
> > > 
> > > - **Connectionless**: Sends packets without guaranteeing delivery or order (best-effort service).
> > > - **Header**: Includes source/destination IP, TTL (Time To Live to prevent loops), and fragmentation info.
> > > - **Subnetting**: Divides networks into subnets (e.g., 192.168.1.0/24) using CIDR notation for efficient addressing.
> > > - **NAT (Network Address Translation)**: Maps private IPs to public ones (common in cloud and home networks).
> > 
> > > [!note]+ ICMP (Internet Control Message Protocol)
> > > Purpose: Provides error reporting and diagnostic functions for IP.
> > > 
> > > - **Echo Request/Reply**: Used for ping to test reachability and latency.
> > > - **Error Messages**: Reports issues like "Destination Unreachable" or "Time Exceeded" (e.g., TTL expired).
> > > - **No Port Usage**: Runs directly over IP, not TCP/UDP.

> [!note]+ Data link layer
> Definition: The Data Link Layer ensures error-free transmission of data frames over a physical link between two nodes on the same network. It receives packets from the Network Layer (e.g., IP packets), encapsulates them into frames with headers and trailers, and sends them to the Physical Layer for transmission.
> 
> > [!note]+ Function
> > 1. **Framing**:
> >     - Encapsulates Network Layer packets into frames by adding headers (e.g., source/destination MAC addresses) and trailers (e.g., CRC for error checking).
> >     - Defines frame boundaries to synchronize sender and receiver.
> > 2. **Physical Addressing**:
> >     - Uses MAC addresses (48-bit unique identifiers, e.g., 00:1A:2B:3C:4D:5E) to identify devices on a local network.
> > 3. **Error Detection and Correction**:
> >     - Adds checksums (e.g., CRC - Cyclic Redundancy Check) to detect transmission errors; some protocols support correction.
> >     - Discards corrupted frames and may request retransmission (e.g., via ARQ - Automatic Repeat reQuest).
> > 4. **Flow Control**:
> >     - Prevents buffer overflows by pacing data transmission (e.g., using sliding windows or backpressure).
> > 5. **Access Control**:
> >     - Manages shared medium access to avoid collisions (e.g., CSMA/CD in Ethernet).
> > 6. **Link Management**:
> >     - Establishes, maintains, and terminates links between nodes.
> 
> > [!note]+ Protocol
> > Ethernet
> > 
> > Wifi

> [!note]+ Physical layer
> - **Definition**: The Physical Layer specifies the hardware and electrical/optical characteristics for transmitting raw bits between devices. It handles the physical connection, signal encoding, and bit-level synchronization, without awareness of frames, packets, or protocols from higher layers.
> - **Role in TCP/IP**: It provides the foundation for the Data Link Layer by defining how bits are sent and received over the medium. In the 5-layer model, it's explicitly separated to emphasize hardware aspects, unlike the 4-layer model where it's often merged into the Link Layer.
> 
> > [!note]+ Function:
> > - **Bit Transmission and Reception**:
> >     - Converts binary data into physical signals (e.g., voltage changes for electrical cables) and vice versa.
> >     - Handles modulation/demodulation (e.g., encoding bits into waves for wireless).
> > - **Signal Encoding and Decoding**:
> >     - Uses schemes like Manchester encoding (for Ethernet) to embed clock signals and reduce errors.
> > - **Physical Topology**:
> >     - Defines network layouts (e.g., bus, star, ring) and connectors (e.g., RJ45 for Ethernet).
> > - **Synchronization**:
> >     - Ensures sender and receiver are in sync (e.g., bit timing, clock recovery).
> > - **Medium Access**:
> >     - Specifies transmission parameters like voltage levels, frequencies, or light wavelengths.
> > - **Error Detection (Basic)**:
> >     - Detects signal degradation (e.g., noise, attenuation) but relies on higher layers for correction.

> [!note]+ Postal Analogy for the TCP/IP 5-Layer Model
> You want to send a letter to your friend John Doe in London. You write the letter and address the envelope (Application Layer), specifying it’s urgent (like choosing HTTPS). You take it to the local post office, which puts it in a mailbag with a tracking number (Transport Layer, e.g., TCP ensuring delivery). The post office hands it to a courier service (an airplane or ship, Network Layer), which flies it across the world to London’s airport using the city address (IP routing). In London, a local mail truck picks it up and drives it to a sorting center (Data Link Layer), navigating local streets with a precise address (MAC). Finally, the truck travels over roads or tracks (Physical Layer) to deliver the package, ensuring the physical path is intact. On the receiving end, the process reverses: the London post office (Transport Layer) delivers the letter to John’s application (e.g., his mailbox, Application Layer).
> 
> ### **1. Application Layer: Writing and Addressing the Letter**
> 
> - **Network Role**: The Application Layer is where user applications create and interpret data, using protocols like HTTP, DNS, or SMTP to communicate with other systems.
> - **Postal Analogy**: You write a letter (the message) and address the envelope with your friend’s name and address (e.g., “John Doe, 123 Main St, London”). You decide how to format the message (e.g., a formal letter or a quick note) and whether to include special instructions (e.g., “urgent delivery”). You then take the letter to the post office to begin the shipping process.
> - **Explanation**: Just as you prepare the letter and hand it to the post office, the Application Layer creates data (e.g., a JSON payload for an API request) and passes it to the Transport Layer. It also specifies the protocol (e.g., HTTP for a web request) and destination (e.g., a URL or email address).
> - **Example**: Writing an HTTP request in your app (GET /api/users) is like addressing the letter; the Application Layer hands it to the Transport Layer for delivery.
> 
> ### **2. Transport Layer: Post Office Sorting and Delivery Guarantees**
> 
> - **Network Role**: The Transport Layer ensures end-to-end delivery, breaking data into segments (TCP) or datagrams (UDP) and managing reliability, flow control, and port-based multiplexing.
> - **Postal Analogy**: The post office (your local branch) accepts your letter, places it in a standardized mailbag, and assigns a tracking number (if you chose reliable delivery, like TCP). It decides whether to guarantee delivery (like certified mail for TCP) or send it quickly without guarantees (like regular mail for UDP). The post office then hands the mailbag to a courier service (e.g., an airplane or ship) for long-distance transport. At the destination, the receiving post office sorts the letter and delivers it to the correct person (application).
> - **Explanation**: The Transport Layer takes Application Layer data (e.g., an HTTP request) and encapsulates it into segments with port numbers (e.g., 80 for HTTP). It ensures the data reaches the right application (via ports) and, for TCP, guarantees delivery through acknowledgments and retransmissions. Your analogy correctly notes that the Transport Layer doesn’t handle the core network (routing); it just prepares data for the Network Layer and receives it at the other end.
> - **Example**: Using TCP to send an API request to port 443 is like the post office ensuring your certified letter reaches John Doe with a tracking number.
> 
> ### **3. Network Layer: Airplanes and Ships for Global Transport**
> 
> - **Network Role**: The Network Layer handles logical addressing (IP addresses) and routing packets across networks, determining the best path from source to destination.
> - **Postal Analogy**: The courier service (e.g., an airplane or ship) transports the mailbag across the world to the destination country. It uses the recipient’s address (like an IP address) to decide which country and city to route the package to, passing through intermediate hubs (routers) along the way. If the package is too large, it might be split into smaller parcels (fragmentation) for transport.
> - **Explanation**: Your analogy is spot-on here—the airplane or ship represents the Network Layer, moving packets across networks using IP addresses. It doesn’t care about the letter’s content or delivery guarantees (that’s Transport Layer’s job) but focuses on getting packets to the right network. Routers use routing tables to decide paths, similar to how hubs direct planes to the correct destination.
> - **Example**: Routing an HTTP request to 142.250.190.78 (Google’s IP) is like an airplane carrying your mailbag to London based on the city in the address.
> 
> ### **4. Data Link Layer: Local Mail Trucks and Sorting Centers**
> 
> - **Network Role**: The Data Link Layer manages node-to-node transmission within a single network segment, using physical addresses (MAC addresses) and framing data for error detection.
> - **Postal Analogy**: Once the airplane lands in the destination country, a local mail truck picks up the mailbag from the airport and drives it to a nearby sorting center (a switch or bridge). The truck uses the local street layout (MAC addresses) to navigate within the city, ensuring the package moves from one local point to another without errors. The sorting center checks the package for damage (like CRC checks) and forwards it to the next truck or delivery point.
> - **Explanation**: The Data Link Layer takes Network Layer packets and encapsulates them into frames with MAC addresses for local delivery. It operates within a single LAN (e.g., your office network), using switches to forward frames to the correct device. Error detection ensures frames aren’t corrupted, but it doesn’t handle cross-network routing (that’s the Network Layer).
> - **Example**: In a data center, a switch forwards an IP packet to a server’s MAC address, like a mail truck delivering to a local sorting center.
> 
> ### **5. Physical Layer: Roads, Wires, and Physical Delivery**
> 
> - **Network Role**: The Physical Layer transmits raw bits over a medium (e.g., cables, fiber, radio waves), handling signal encoding and physical connections.
> - **Postal Analogy**: The roads, train tracks, or air paths that the mail truck travels on represent the Physical Layer. These are the physical infrastructure—pavement, wires, or radio signals—that carry the package from one point to another. The truck’s wheels touching the road (or the signal traveling through a cable) is like bits moving as electrical pulses, light, or radio waves.
> - **Explanation**: The Physical Layer converts Data Link Layer frames into signals (e.g., voltage changes in Ethernet cables or light pulses in fiber). It’s the physical medium and hardware (cables, connectors, antennas) that make transmission possible. For software engineers, this is the least directly interacted layer, but issues here (e.g., a broken cable) can break everything above.
> - **Example**: An Ethernet cable carrying your API request’s bits to a router is like the road enabling the mail truck to reach the sorting center.

- **What is a computer network?**
	Answer: A computer network is a collection of interconnected devices 
(computers, printers, routers, etc.) that communicate and share 
resources with each other.
- 

	**Explain the OSI model and its seven layers.**

	Answer: The OSI (Open Systems Interconnection) model is a conceptual 

framework that standardizes the functions of a telecommunication or 

computing system. The seven layers are: Physical, Data Link, Network, 

Transport, Session, Presentation, and Application.

- 

	**What is the difference between a LAN and a WAN?**

	Answer: A LAN (Local Area Network) is a network that connects devices 

within a limited geographical area, such as a home or office. A WAN 

(Wide Area Network) covers a larger geographical area and connects 

multiple LANs or devices over long distances, often across different 

cities or countries.

- 

	**Explain the role of IP addresses in computer networks.**

	Answer: IP addresses uniquely identify devices on a network, enabling 

data to be routed between them. They are essential for establishing 

communication and ensuring data delivery to the correct destination.

- 

	**What is a subnet mask, and how is it used with IP addresses?**

	Answer: A subnet mask is used to divide an IP address into a network 

address and host address. It helps determine which part of the IP 

address represents the network and which part represents the specific 

device.

- 

	**What is DNS (Domain Name System)?**

	Answer: DNS is a system that translates human-readable domain names (e.g., [www.example.com](http://www.example.com/)) into numerical IP addresses used by computers to locate resources on the internet.

- 

	**Explain the difference between TCP (Transmission Control Protocol) and UDP (User Datagram Protocol).**

	Answer: TCP is a connection-oriented protocol that ensures reliable data

 transmission with error checking and flow control. UDP is a 

connectionless protocol that provides fast and lightweight data 

transmission without error recovery or retransmission.

- 

	**What is a router, and what is its role in computer networks?**

	Answer: A router is a network device that connects multiple networks and

 forwards data packets between them. It determines the best path for 

data to reach its destination.

- 

	**What is a firewall, and how does it enhance network security?**

	Answer: A firewall is a security device or software that monitors and 

controls incoming and outgoing network traffic based on predefined 

rules. It helps protect a network from unauthorized access and potential

 threats.

- 

	**Explain the concept of port numbers in computer networks.**

	Answer: Port numbers are used to identify specific services or processes

 running on a device within a network. They enable proper data routing 

to the correct application or service.

- 

	**What is NAT (Network Address Translation)?**

	Answer: NAT is a technique that allows multiple devices on a private 

network to share a single public IP address when accessing the internet.

 It enhances security and conserves IP addresses.

- 

	**What is the purpose of the MAC address in a network?**

	Answer: The MAC (Media Access Control) address is a unique identifier 

assigned to a network interface card (NIC) of a device. It is used to 

ensure data delivery within a local network segment.

- 

	**What is the difference between half-duplex and full-duplex communication?**

	Answer: In half-duplex communication, data can be transmitted in both 

directions, but not simultaneously. In full-duplex communication, data 

can be transmitted simultaneously in both directions.

- 

	**Explain the concept of packet switching.**

	Answer: Packet switching is a method of data transmission where data is 

broken down into small packets, sent independently through the network, 

and reassembled at the destination. It enables efficient use of network 

resources.

- 

	**What is QoS (Quality of Service) in computer networks?**

	Answer: QoS refers to the ability to prioritize certain types of network

 traffic over others, ensuring that critical services or applications 

receive preferential treatment to meet specific performance 

requirements.

- 

	**What are the different types of network topologies?**

	Answer: The main network topologies include star, bus, ring, mesh, and 

tree. Each topology has its advantages and disadvantages based on 

factors like scalability and fault tolerance.

- 

	**Explain the purpose of ARP (Address Resolution Protocol) in computer networks.**

	Answer: ARP is used to map an IP address to the corresponding MAC 

address on a local network, facilitating communication between devices.

- 

	**What is a proxy server, and how does it work?**

	Answer: A proxy server acts as an intermediary between clients and 

servers, forwarding requests and responses to provide anonymity, 

caching, and content filtering.

- 

	**What is a VPN (Virtual Private Network)?**

	Answer: A VPN creates a secure and encrypted connection over a public 

network, enabling users to access resources on a private network as if 

they were directly connected to it.

- 

	**What is the role of ICMP (Internet Control Message Protocol) in computer networks?**

	Answer: ICMP is used to send error messages, test network connectivity, 

and provide feedback about network issues, such as unreachable hosts or 

network congestion.

[[Operating_System_Interview_Questions_compressed.pdf]]

[[Networking_Interview_Questions-1_compressed.pdf]]