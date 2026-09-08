---
---
# whatsapp
> [!note]+ Functional-requirements
> - **Conversation**: The system should support one-on-one and group conversations between users.
> - **Acknowledgment**: The system should support message delivery acknowledgment, such as sent, delivered, and read.
> - **Sharing**: The system should support sharing of media files, such as images, videos, and audio.
> - **Chat storage**: The system must support the persistent storage of chat messages when a user is offline until the successful delivery of messages.
> - **Push notifications**: The system should be able to notify offline users of new messages once their status becomes online.

> [!note]+ Non-functional requirements
> - **Low latency**: Users should be able to receive messages with low latency.
> - **Consistency**: Messages should be delivered in the order they were sent. Moreover, users must see the same chat history on all of their devices.
> - **Availability**: The system should be highly available. However, the availability can be compromised in the interest of consistency.
> - **Security**: The system must be secure via end-to-end encryption. The end-to-end encryption ensures that only the two communicating parties can see the content of messages. Nobody in between, not even WhatsApp, should have access.
> - **Scalability:** The system should be highly scalable to support an ever-increasing number of users and messages per day.

> [!note]+ Resource estimation
> 100b messages each day
> 
> 100B per message
> 
> Keep messages only for 30 days
> 
> > [!note]+ Storage
> > 100b messages / day * 100B = 100TB/day ⇒ 300TB/month
> 
> > [!note]+ Bandwidth
> > Outgoing = Incoming 10TB / 86400 sec = 926 Mb
> > 
> 
> > [!note]+ No of server
> > Handle 10m connections on a single server
> > 
> > Total connection per day / no of connection per server: 2b / 10m = 200 servers

> [!note]+ High level design
> ![](images/whatsapp-01.png)
> 
> 1. User A and user B create a communication channel with the chat server.
> 2. User A sends a message to the chat server.
> 3. Upon receiving the message, the chat server acknowledges back to user A.
> 4. The chat server sends the message to user B and stores the message in the database if the receiver’s status is offline.
> 5. User B sends an acknowledgment to the chat server.
> 6. The chat server notifies user A that the message has been successfully delivered.
> 7. When user B reads the message, the application notifies the chat server.
> 8. The chat server notifies user A that user B has read the message.

> [!note]+ API design
> > [!note]+ `sendMessage(message_ID, sender_ID, reciever_ID, type, text=none, media_object=none, document=none)`
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `message_ID` | This is a unique identifier of the message sent. |
> > | `sender_ID` | This is a unique identifier of the user who sends the message. |
> > | `reciever_ID` | This is a unique identifier of the user who receives the message. |
> > | `type` | The default message `type` is text. This represents whether the sender sends a media file or a document. |
> > | `text` | This feild contains the text that has to be sent as a message. |
> > | `media_object` | This parameter is defined based on the type parameter. It represents the media file to be sent. |
> > | `document` | This represents the document file to be sent. |
> 
> > [!note]+ `getMessage(user_Id)`
> > Using this API call, users can fetch all unread messages when they come online after being offline for some time.
> 
> > [!note]+ `downloadFile(user_id, file_id)`
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `user_id` | This is a unique identifier of the user who will download a file. |
> > | `file_id` | This is a unique identifier of a file. It’s generated while uploading a file via `uploadFile()` API call. The `downloadFile()` API call downloads the media file through this identifier. The client can find the `file_id` by providing the file name to the server. That API call is not shown here. |
> 
> > [!note]+ `uploadFile(file_type, file)`
> > We can upload media files via the `uploadFile` API by making a POST request to the `/v1/media` API endpoint. A successful response returns an ID that’s forwarded to the receiver. The maximum file size for media that can be uploaded is 16 MB, while the limit is 100 MB for a document.
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `file_type` | This represents the type of file uploaded via the API call. |
> > | `file` | This contains the file being uploaded via the API call. |

> [!note]+ Detail design
> > [!note]+ Connection with a WebSocket server
> > In WhatsApp, each active device is connected with a **WebSocket server** via WebSocket protocol. A WebSocket server keeps the connection open with all the active (online) users. Since one server isn’t enough to handle billions of devices, there should be enough servers to handle billions of users. The responsibility of each of these servers is to provide a port to every online user. The mapping between servers, ports, and users is stored in the WebSocket manager that resides on top of a cluster of the data store. In this case, that’s Redis.
> > 
> > ![](images/whatsapp-02.png)
> 
> > [!note]+ Send - receive messages
> > The WebSocket manager is responsible for maintaining a mapping between an active user and a port assigned to the user. Whenever a user is connected to another WebSocket server, this information will be updated in the data store.
> > 
> > A WebSocket server also communicates with another service called message service. **Message service** is a repository of messages on top of the **Mnesia database cluster**. It acts as an interface to the Mnesia database for other services interacting with the databases. It is responsible for storing and retrieving messages from the Mnesia database. It also deletes messages from the Mnesia database after a configurable amount of time. And, it exposes APIs to receive messages by various filters, such as user ID, message ID, and so on.
> > 
> > ![](images/whatsapp-03.png)
> > 
> > 1. User A communicates with the corresponding WebSocket server to which it is connected.
> > 2. The WebSocket server associated with user A identifies the WebSocket to which user B is connected via the WebSocket manager. If user B is online, the WebSocket manager responds back to user A’s WebSocket server that user B is connected with its WebSocket server.
> > 3. Simultaneously, the WebSocket server sends the message to the message service and is stored in the Mnesia database where it gets processed in the first-in-first-out order. As soon as these messages are delivered to the receiver, they are deleted from the database.
> > 4. Now, user A’s WebSocket server has the information that user B is connected with its own WebSocket server. The communication between user A and user B gets started via their WebSocket servers.
> > 5. If user B is offline, messages are kept in the Mnesia database. Whenever they become online, all the messages intended for user B are delivered via push notification. Otherwise, these messages are deleted permanently after 30 days.
> > 
> > Both users (sender and receiver) communicate with the WebSocket manager to find each other’s WebSocket server. Consider a case where there can be a continuous conversation between both users. This way, many calls are made to the WebSocket manager. To minimize the latency and reduce the number of these calls to the WebSocket manager, each WebSocket server caches the following information:
> > 
> > - If both users are connected to the same server, the call to the WebSocket manager is avoided.
> > - It caches information of recent conversations about which user is connected to which WebSocket server.
> > 
> > > [!note]+ The data in the cache will become outdated if a user gets disconnected and connects with another server. Keeping this in mind, how long should a WebSocket server cache information?
> > > The information will be updated in the WebSocket manager when a user disconnects due to some faults in the connection and reconnects with a different WebSocket server. The WebSocket manager, in turn, invalidates the data in the cache used by the WebSocket servers, and the updated data is sent to the corresponding cache. So, the information in the cache will remain there until it receives an invalidate signal from the WebSocket manager.
> 
> > [!note]+ Send - receive media
> > WebSocket servers are lightweight and don’t support heavy logic such as handling the sending and receiving of media files. We have another service called the **asset service**, which is responsible for sending and receiving media files.
> > 
> > 1. The media file is compressed and encrypted on the device side.
> > 2. The compressed and encrypted file is sent to the asset service to store the file on blob storage. The asset service assigns an ID that’s communicated with the sender. The asset service also maintains a hash for each file to avoid duplication of content on the blob storage. For example, if a user wants to upload an image that’s already there in the blob storage, the image won’t be uploaded. Instead, the same ID is forwarded to the receiver.
> > 3. The asset service sends the ID of media files to the receiver via the message service. The receiver downloads the media file from the blob storage using the ID.
> > 4. The content is loaded onto a CDN if the asset service receives a large number of requests for some particular content.
> > 
> > ![](images/whatsapp-04.png)
> 
> > [!note]+ Group
> > 1. Since user A is connected to a WebSocket server, it sends a message to the message service intended for `Group/A`.
> > 2. The message service sends the message to Kafka with other specific information about the group. The message is saved there for further processing. In Kafka terminology, a group can be a topic, and the senders and receivers can be producers and consumers, respectively.
> > 3. Now, here comes the responsibility of the group service. The **group service** keeps all information about users in each group in the system. It has all the information about each group, including user IDs, group ID, status, group icon, number of users, and so on. This service resides on top of the MySQL database cluster, with multiple secondary replicas distributed geographically. A Redis cache server also exists to cache data from the MySQL servers. Both geographically distributed replicas and Redis cache aid in reducing latency.
> > 4. The group message handler communicates with the group service to retrieve data of `Group/A` users.
> > 5. In the last step, the group message handler follows the same process as a WebSocket server and delivers the message to each user.
> > 
> > ![](images/whatsapp-05.png)
> 
> ![](images/whatsapp-06.png)
> 

> [!note]+ Achieve non-functional
> | **Non-functional Requirements** | **Approaches** |
> | --- | --- |
> | Minimizing latency | • Geographically distributed cache management systems and servers<br>• CDNs |
> | Consistency | • Provide unique IDs to messages using Sequencer or other mechanisms<br>• Use FIFO messaging queue with strict ordering |
> | Availability | • Provide multiple WebSocket servers and managers to establish connections between users<br>• Replication of messages and data associated with users and groups on different servers<br>• Follow disaster recovery protocols |
> | Security | • Via end-to-end encryption |
> | Scalability | • Performance tuning of servers<br>• Horizontal scalability of services |

> [!note]+ Trade off
> > [!note]+ Consistency - availability
> > According to the CAP theorem, in the event of a network failure or partition, the system can provide either consistency or availability. So, in the case of our WhatsApp design, we have to choose either consistency or availability. In WhatsApp, the order of messages sent or received by a user is essential. Therefore, we should prioritize consistency rather than availability.
> 
> > [!note]+ Latency - security
> > Low latency is an essential factor in system design that provides a real-time experience to users. However, on the other side, sharing information or data over WhatsApp might be insecure without encryption. The absence of a proper security mechanism makes the data vulnerable to unauthorized access. So, we can accept a trade-off prioritizing the secure transmission of messages over low latency.
> > 
> > We might wonder where the trade-off is. Often, communication involves multimedia. Encrypting them in near real-time on the sender device and decrypting on the receiver side can be taxing for the devices, causing latency. The process is illustrated in the following figure:
> > 
> > ![](images/whatsapp-07.png)