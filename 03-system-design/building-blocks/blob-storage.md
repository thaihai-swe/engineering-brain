---
---
# blob-storage
> [!note]+ Definition
> **Blob (binary large object) store** is a storage solution for unstructured data. We can store photos, audio, videos, binary executable codes, or other multimedia items in a blob store.
> 
> Mostly, it’s used by applications with a particular business requirement called **write once, read many (WORM)**, which states that data can only be written once and that no one can change it. Instead of modifying, we can upload a new version of a blob if needed.
> 
> **Binary Large Object (BLOB):** A BLOB is a collection of binary data stored as a single entity in a database or storage system. It typically holds large, complex files like images, videos, audio, or documents (e.g., PDFs). BLOBs are treated as raw binary data without a predefined structure, making them flexible for storing diverse file types.
> 
> **Unstructured Data:** Unstructured data lacks a predefined format or organization, making it difficult to process or analyze using traditional database methods. Examples include text files, images, videos, emails, or social media posts. BLOBs are often used to store unstructured data because they can handle raw, unorganized content.
> 
> **Structured Data:** Structured data is highly organized and follows a fixed schema, typically stored in relational databases with rows and columns. It’s easily searchable and analyzable, like data in a spreadsheet or SQL database (e.g., customer names, IDs, or transaction records).
> 
> **Key Difference:** Structured data is organized and fits neatly into tables, while unstructured data (often stored as BLOBs) is raw, unorganized, and doesn’t conform to a specific format. For example, a database table with customer details is structured, but a customer’s profile picture stored as a BLOB is unstructured.

> [!note]+ Why
> Blob store is an important component of many data-intensive applications. These applications generate a huge amount of unstructured data every day. They require a storage solution that is easily scalable, reliable, and highly available, so that they can store large media files. Since the amount of data continuously increases, these applications need to store an unlimited number of blobs.

> [!note]+ Requirements
> > [!note]+ Functional
> > - **Put data:** The blob store should allow users to upload blobs to the created containers.
> > - **Create a container**:  The users should be able to create containers in order to group blobs.
> > - **Get data:** The system should generate a URL for the uploaded blob, so that the user can access that blob later through this URL.
> > - **Delete data:** The users should be able to delete a blob. If the user wants to keep the data for a specified period of time (retention time), our system should support this functionality.
> > - **List blobs:** The user should be able to get a list of blobs inside a specific container.
> > - **Delete a container:** The users should be able to delete a container and all the blobs inside it.
> > - **List containers:** The system should allow the users to list all the containers under a specific account.
> > 
> > ![](images/blob-storage-03.png)
> 
> > [!note]+ Non-functional
> > - **Availability:** Our system should be highly available.
> > - **Durability:** The data, once uploaded, shouldn’t be lost unless users explicitly delete that data.
> > - **Scalability:** The system should be capable of handling billions of blobs.
> > - **Throughput**: For transferring gigabytes of data, we should ensure a high data throughput.
> > - **Reliability:** Since failures are a norm in distributed systems, our design should detect and recover from failures promptly.
> > - **Consistency:** The system should be strongly consistent. Different users should see the same view of a blob.

> [!note]+ Estimation
> > [!note]+ Assumptions
> > - **Daily Active Users (DAUs)**: 5 million users who upload or watch videos.
> > - **Server Capacity**: A single blob store server can handle 500 requests per second (RPS).
> > - **Average Video Size**: 50 MB per video (compressed, single resolution, e.g., 1080p).
> > - **Average Thumbnail Size**: 20 KB per thumbnail, with 5 thumbnails per video.
> > - **Video Uploads per Day**: 250,000 videos uploaded daily.
> > - **Read Requests per User**: Each user generates 20 read requests per day (e.g., viewing videos or thumbnails).
> > - **Replication Factor**: Data is replicated across 3 data centers for redundancy and availability, increasing storage by 3x.
> > - **CDN Offloading**: Content Delivery Networks (CDNs) serve 80% of read requests, reducing direct server and bandwidth load.
> > - **Bandwidth for Views**: Each read request (video view) consumes 50 MB (assuming the average view retrieves one video).
> > - **Eventual Consistency**: The blob store uses eventual consistency for uploads and updates, allowing temporary inconsistencies across regions to prioritize availability.
> 
> > [!note]+ Server
> > > [!note]+ Total request per second (RPS)
> > > > [!note]+ Read request
> > > > Read request: Each user generates 20 read requests per day
> > > > 
> > > > Total request per day: 5M DAU * 20 request per day = 100m requests/day
> > > > 
> > > > Read RPS: 100m  / 86400 second per day = 1157 RPS
> > > 
> > > > [!note]+ Write request  - Upload:
> > > > 250k videos are uploaded daily
> > > > 
> > > > Write RPS: 250k / 86400 = 2.89 RPS
> > > > 
> > > > 
> > 
> > > [!note]+ Servers needed at Peak Load
> > > To handle peak loads, we assume traffic can spike to 5x the average RPS (a common assumption for system design to account for bursts, such as during a viral video event).
> > > 
> > > **Peak RPS**: 1,160 * 5 = 5,800 RPS.
> > > 
> > > **Server Capacity**: Each server handles 500 RPS.
> > > 
> > > Servers needed at peak load: Number of requests per second  / RPS of server = 5800 / 500  = 12 servers
> > 
> > > [!note]+ CDN offloading
> > > **Direct Read RPS**: 1,157 * 0.2 = 231.4 RPS.**Write RPS**: 2.89 RPS (unaffected by CDN, as uploads go directly to the blob store).**Total Direct RPS (Average)**: 231.4 + 2.89 ≈ 234.3 RPS.**Peak Direct RPS**: 234.3 * 5 = 1,171.5 RPS.**Servers Needed**:
> > > 
> > > - **Direct Read RPS**: 1,157 * 0.2 = 231.4 RPS.
> > > - **Write RPS**: 2.89 RPS (unaffected by CDN, as uploads go directly to the blob store).
> > > - **Total Direct RPS (Average)**: 231.4 + 2.89 ≈ 234.3 RPS.
> > > - **Peak Direct RPS**: 234.3 * 5 = 1,171.5 RPS.
> > > - **Servers Needed at peak load**: 1171.5 / 500 = 3 servers
> > 
> > > [!note]+ Metadata server
> > > Assume each read request involves 2 metadata queries (e.g., video details, user data).
> > > 
> > >  Metadata RPS = 1,157 * 2 = 2,314 RPS.
> > > 
> > > **Caching**: Caching (e.g., Redis) reduces metadata load by 50%. Direct metadata RPS = 2,314 * 0.5 = 1,157 RPS.
> > > 
> > > **Peak Metadata RPS**: 1,157 * 5 = 5,785 RPS.
> > > 
> > > **Metadata Servers at peak load**: 5785  / 500    =12 servers 
> > 
> > > [!note]+ Transcoding Servers 
> > > Transcoding 250,000 videos/day into multiple formats (assume 3 resolutions: 480p, 720p, 1080p) is CPU-intensive. Assume a server transcodes 100 videos/day:
> > > 
> > > - **Transcoding Servers**: 250,000 / 100 = 2,500 servers.
> 
> > [!note]+ Storage
> > > [!note]+ File Storage
> > > - **Number of File/Day**: 250,000 videos.
> > > - **Storage per File**: 50 MB.
> > > - **Daily File Storage**: 250,000 * 50 MB = 12,500,000 MB = 12,500 GB = 12.5 TB.
> > > - **Yearly Video Storage**: 12.5 TB/day * 365 days = 4,562.5 TB/year = 4.5625 PB/year.
> > 
> > > [!note]+ Thumbnail storage
> > > - **Thumbnails per Video**: 5 thumbnails/video.
> > > - **Total Thumbnails/Day**: 250,000 * 5 = 1,250,000 thumbnails.
> > > - **Storage per Thumbnail**: 20 KB.
> > > - **Daily Thumbnail Storage**: 1,250,000 * 20 KB = 25,000,000 KB = 25,000 MB = 25 GB = 0.025 TB.
> > > - **Yearly Thumbnail Storage**: 25 GB/day * 365 days = 9,125 GB/year = 9.125 TB/year.
> 
> > [!note]+ Bandwidth
> > > [!note]+ Incoming traffic (Upload)
> > > - **Daily Uploads**: 250,000 videos * 50 MB/video = 12,500,000 MB = 12,500 GB/day.
> > > - **Upload RPS**: 12,500 GB/day / (24 * 60 * 60) ≈ 0.145 GB/sec = 145 MB/sec.
> > > - **Total Storage/Day**: 12.525 TB (videos + thumbnails).
> > > - **Seconds in a Day**: 86,400 seconds.
> > > - **Bandwidth**: 15.525 * 1000 / 86400 = 0.145 GB/s
> > 
> > > [!note]+ Outgoing traffic (Views)
> > > Since the blob store is a read-intensive store, most of the bandwidth is required for outgoing traffic.
> > > 
> > > Total bandwidth = No DAU * No of request per user per day * data size per request / total second per day
> > > 
> > > Total Data/Day: 5m DAU * 20 request per user per day * 50 MB (assuming each read request retrieves one video) = 5b MB = 5m GB = 5k TB
> > > 
> > > **CDN Offloading**: CDNs handle 80% of traffic. Direct data = 5,000 TB * 0.2 = 1,000 TB.
> > > 
> > > Total bandwidth = 1000 * 1000 / 86400 = 11.57Gb/s
> > >                       

> [!note]+ High level design
> ![](images/blob-storage-04.png)

> [!note]+ API design
> > [!note]+ `createContainer(containerName)    `
> 
> 
> > [!note]+ `putBlob(containerPath, blobName, data)`
> 
> 
> > [!note]+ `getBlob(blobPath)`
> 
> 
> > [!note]+ `deleteBlob(blobPath)` The actual blob is deleted during garbage collection.
> 
> 
> > [!note]+ `listBlobs(containerPath)`
> 
> 
> > [!note]+ `deleteContainer(containerPath)` The container and any blobs in it are deleted later during garbage collection.
> 
> 
> > [!note]+ `listContainers(accountID)`
> 

> [!note]+ Detailed design
> - **Client:** This is a user or program that performs any of the API functions that are specified.
> - **Rate limiter:** A rate limiter limits the number of requests based on the user’s subscription or limits the number of requests from the same IP address at the same time. It doesn’t allow users to exceed the predefined limit.
> - **Load balancer:** A load balancer distributes incoming network traffic among a group of servers. It’s also used to reroute requests to different regions depending on the location of the user, different data centers within the same region, or different servers within the same data center. **DNS** load balancing can be used to reroute the requests among different regions based on the location of the user.
> - **Front-end servers:** Front-end servers forward the users’ requests for adding or deleting data to the appropriate storage servers.
> - **Data nodes:** Data nodes hold the actual blob data. It’s also possible that they contain a part of the blob’s data. Blobs are split into small, fixed-size pieces called **chunks**. A data node can accommodate all of the chunks of a blob or at least some of them.
> - **Manager node:** A manager node is the core component that manages all data nodes. It stores information about storage paths and the access privileges of blobs. There are two types of access privileges: private and public. A *private* access privilege means that the blob is only accessible by the account containing that blob. A *public* access privilege means that anyone can access that blob.
> > Note: Each of the data nodes in the cluster send the manager node a heartbeat and a chunk report regularly. The presence of a heartbeat indicates that the data node is operational. A chunk report lists all the chunks on a data node. If a data node fails to send a heartbeat, the manager node considers that node dead and then processes the user requests on the replica nodes. The manager node maintains a log of pending operations that should be replayed on the dead data node when it recovers.
> - **Metadata storage:** Metadata storage is a distributed database that’s used by the manager node to store all the metadata. Metadata consists of account metadata, container metadata, and blob metadata.
>     - ***Account metadata*** contains the account information for each user and the containers held by each account.
>     - ***Container metadata*** consists of the list of the blobs in each container.
>     - ***Blob metadata*** consists of where each blob is stored. The blob metadata is discussed in detail in the next lesson.
> - **Monitoring service:** A monitoring service monitors the data nodes and the manager node. It alerts the administrator in case of disk failures that require human intervention. It also gets information about the total available space left on the disks to alert administrators to add more disks.
> - **Administrator:** An administrator is responsible for handling notifications from the monitoring services and conducting routine checkups of the overall service to ensure reliability.
> 
> ![](images/blob-storage-01.png)

> [!note]+ Work flow
> > [!note]+ Upload file
> > The client generates the upload blob request. If the client’s request successfully passes through the rate limiter, the load balancer forwards the client’s request to one of the front-end servers. The front-end server then requests the manager node for the data nodes it should contact to store the blob.
> > The manager node assigns the blob a unique ID using a unique ID generator system. It then splits the large-size blob into smaller, fixed-size chunks and assigns each chunk a data node where that chunk is eventually stored. The manager node determines the amount of storage space that’s available on the data nodes using a free-space management system.
> > After determining the mapping of chunks to data nodes, the front-end servers write the chunks to the assigned data nodes.
> > We replicate each chunk for redundancy purposes. All choices regarding chunk replication are made at the manager node. Hence, the manager node also allocates the storage and data nodes for storing replicas.
> > The manager node stores the blob metadata in the metadata storage. We discuss the blob’s metadata schema in detail in the next lesson.
> > After writing the blob, a fully qualified path of the blob is returned to the client. The path consists of the user ID, container ID where the user has added the blob, the blob ID, and the access level of the blob.
> > 
> 
> > [!note]+ Read file
> > When a read request for a blob reaches the front-end server, it asks the manager node for that blob’s metadata.
> > The manager node first checks whether that blob is private or public, based on the path of the blob and whether we’re authorized to transfer that blob or not.
> > After authorizing the blob, the manager node looks for the chunks for that blob in the metadata and looks at their mappings to data nodes. The manager node returns the chunks and their mappings (data nodes) to the client.
> > The client then reads the chunk data from the data nodes.

> [!note]+ Layer information
> ![](images/blob-storage-05.png)

> [!note]+ Blob metadata
> When a user uploads a blob, it’s split into small-sized chunks in order to be able to support the storage of large files that can’t fit in one contiguous location, in one data node, or in one block of a disk associated with that data node. The chunks for a single blob are then stored on different data nodes that have enough storage space available to store these chunks. There are billions of blobs that are kept in storage. The manager node has to store all the information about the blob’s chunks and where they are stored, so that it can retrieve the chunks on reads. The manager node assigns an ID to each chunk.
> The information about a blob consists of chunk IDs and the name of the assigned data node for each chunk. We split the blobs into equal-sized chunks. Chunks are replicated to enable them to deal with data node failure. Hence, we also store the replica IDs for each chunk. We have access to all this information pertaining to each blob.
> Let’s say we have a blob of 128 MB, and we split it into two chunks of 64 MB each. The metadata for this blob is shown in the following table:
> 
> ![](images/blob-storage-06.png)

> [!note]+ Ponder
> > [!note]+ Can the manager node be considered a single point of failure? If yes, then how can we cope with this problem?
> > ⇒ Yes, because the manager node is the central point of a blob store and is a single point of failure. Therefore, we have to have a backup or shadow server in place of a manager node.
> > 
> > The technique that we use for this is called checkpointing, meaning we take snapshots of the data at different time intervals. A snapshot captures the state, data, hardware configuration of the running manager node, and messages in transit between the manager and data nodes. It maintains the operation log in an external storage area or snapshot repository. If the manager node fails, an automated system or the administrator uses the snapshot to restart that manager node from the state it failed at and replays the operation log.
> 
> > [!note]+ Explain the concept of eventual consistency in the context of blob stores. Provide a scenario where it might be acceptable in the widget below.
> > Eventual consistency is a consistency model used in distributed systems, including blob stores, where updates to data are not immediately reflected across all nodes or replicas but are guaranteed to propagate and become consistent over time. In the context of blob stores, which are designed to store large amounts of unstructured data (e.g., images, videos, documents), eventual consistency means that when a binary large object (BLOB) is written or updated, it may take some time for all replicas or nodes in the distributed system to reflect the change. During this period, different clients might see different versions of the data (e.g., the old version or the new version) depending on which node they access.
> > 
> > This model prioritizes availability and partition tolerance (per the CAP theorem) over immediate consistency, making it suitable for systems where high availability and scalability are critical, and slight delays in data synchronization are tolerable. Blob stores like Amazon S3, Azure Blob Storage, or Google Cloud Storage often use eventual consistency for operations like object updates or deletions to ensure low-latency writes and high throughput, especially in globally distributed environments.
> > 
> > **How It Works in Blob Stores:**
> > 
> > - When a BLOB is uploaded or updated, the write operation is first applied to a subset of nodes or a primary node.
> > - The system then asynchronously replicates the changes to other nodes or regions.
> > - Until replication completes, some clients may retrieve the older version of the BLOB, while others see the updated version.
> > - Eventually, all nodes converge to the same state, ensuring the latest version of the BLOB is universally accessible.
> 

> [!note]+ Upload large file
> It is possible to upload such a large object file directly, but it could take a long time. If the network connection fails in the middle of the upload, we have to start over. A better solution is to slice a large object into smaller parts and upload them independently. After all the parts are uploaded, the object store re-assembles the object from the parts. This process is called 𝐦𝐮𝐥𝐭𝐢𝐩𝐚𝐫𝐭 𝐮𝐩𝐥𝐨𝐚𝐝.
> 
> ![](images/blob-storage-02.png)
> 
> When a part is uploaded, the data store returns an ETag, which is essentially the md5 checksum of that part. It is used to verify multipart uploads.
> After all parts are uploaded, the client sends a complete multipart upload request, which includes the uploadID, part numbers, and ETags.
> The data store reassembles the object from its parts based on the part number. Since the object is really large, this process may take a few minutes. After reassembly is complete, it returns a success message to the client.