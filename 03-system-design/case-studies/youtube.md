---
---
# youtube
> [!note]+ Requirements
> > [!note]+ Functional
> > - Stream videos
> > - Upload videos
> > - Search videos according to titles
> > - Like and dislike videos
> > - Add comments to videos
> > - View thumbnails
> 
> > [!note]+ Non-functional
> > - **High availability**: The system should be highly available. High availability requires a good percentage of uptime. Generally, an uptime of 99% and above is considered good.
> > - **Scalability**: As the number of users grows, these issues should not become bottlenecks: storage for uploading content, the bandwidth required for simultaneous viewing, and the number of concurrent user requests should not overwhelm our application/web server.
> > - **Good performance**: A smooth streaming experience leads to better performance overall.
> > - **Reliability**: Content uploaded to the system should not be lost or damaged.
> 
> ![](images/youtube-04.png)
> 
> We don’t require strong consistency for YouTube’s design. Consider an example where a creator uploads a video. Not all users subscribed to the creator’s channel should immediately get the notification for uploaded content.

> [!note]+ Resource estimation
> - Total number of YouTube users: 1.5 billion.
> - Active daily users (who watch or upload videos): 500 million.
> - Average length of a video: 5 minutes.
> - Size of an average (5 minute-long) video before processing/encoding (compression, format changes, and so on): 600 MB.
> - Size of an average video after encoding (using different algorithms for different resolutions like MPEG-4 and VP9): 30 MB.
> - Assume upload : view: 1: 300
> 
> > [!note]+ Storage estimation
> > Consider that 500 hours worth of content is uploaded to YouTube in one minute
> > 
> > Since each video of 30 MB is 5 minutes long, we require 30/5 = 6 MB to store 1 minute of video
> > 
> > | No of video hours per min | MB per minute of video | Minute per hour | Storage per min |
> > | --- | --- | --- | --- |
> > | 500 | 6 | 60 | **180000Mb ~ 180Gb ** |
> > 
> > ![](images/youtube-05.png)
> 
> > [!note]+ Upload bandwidth
> > Assume the `upload:view` ratio is `1:300`—that is, for each uploaded video, we have 300 video views per second. 
> > 
> > - No. of video hours per minute = 500 hours
> > - No. of video minutes per minute = 500 * 60 = 30,000 minutes
> > - Size of an average 5-minute-long video before processing/encoding: 600 MB.
> > - MB per second = 120/60 = 2 MB/second
> > - Bandwidth = 30,000 minutes × 2 MB/second × 8 bits/byte = 480,000 Mbps = 480 Gbps. The 8 bits are used to convert bytes to bits. By convention metric of bandwidth is in bits per second.
> > > [!note]+ Explanation
> > > ### **Step 1: Calculate Total Video Minutes Uploaded per Minute**
> > > 
> > > - **No. of video hours per minute**: 500 hours.
> > > - **Minutes per hour**: 60 minutes/hour.
> > > - **Total video minutes uploaded per minute**:
> > > 500hours/minute×60minutes/hour=30,000video minutes/minute
> > >     500 hours/minute×60 minutes/hour=30,000 video minutes/minute500 \, \text{hours/minute} \times 60 \, \text{minutes/hour} = 30,000 \, \text{video minutes/minute}
> > > - **Interpretation**: This means 30,000 minutes of video content are uploaded to YouTube every minute. For example, if each video is 5 minutes long, this equates to 30,000 ÷ 5 = 6,000 videos uploaded per minute.
> > > 
> > > ### **Step 2: Determine the Size of Video Data per Minute**
> > > 
> > > - **Size of an average 5-minute video**: 600 MB (before processing/encoding).
> > > - **Size per minute**:
> > > 600MB÷5minutes=120MB/minute
> > >     600 MB÷5 minutes=120 MB/minute600 \, \text{MB} \div 5 \, \text{minutes} = 120 \, \text{MB/minute}
> > > - **Verification**: The diagram already states that the size is 120 MB/minute, which matches this calculation.
> > > - **Interpretation**: Each minute of video content uploaded to YouTube consumes 120 MB of data.
> > > 
> > > ### **Step 3: Calculate MB per Second for One Minute of Video**
> > > 
> > > - **MB per minute**: 120 MB/minute.
> > > - **Seconds per minute**: 60 seconds/minute.
> > > - **MB per second for one minute of video**:
> > > 120MB/minute÷60seconds/minute=2MB/second
> > >     120 MB/minute÷60 seconds/minute=2 MB/second120 \, \text{MB/minute} \div 60 \, \text{seconds/minute} = 2 \, \text{MB/second}
> > > - **Interpretation**: To upload one minute of video content over the course of one minute, the upload rate is 2 MB/second per minute of video.
> > > 
> > > ### **Step 4: Calculate Total Data Rate (MB/second) for All Videos**
> > > 
> > > - **Total video minutes uploaded per minute**: 30,000 minutes/minute.
> > > - **MB per second per minute of video**: 2 MB/second (from Step 3).
> > > - **Total data rate**:
> > > 30,000minutes/minute×2MB/second=60,000MB/second
> > >     30,000 minutes/minute×2 MB/second=60,000 MB/second30,000 \, \text{minutes/minute} \times 2 \, \text{MB/second} = 60,000 \, \text{MB/second}
> > > - **Interpretation**: YouTube needs to handle 60,000 MB/second (or 60 GB/second) of video data being uploaded.
> > > 
> > > ### **Step 5: Convert MB/second to Bits per Second (bps)**
> > > 
> > > - **MB/second**: 60,000 MB/second.
> > > - **Bytes to bits conversion**: 1 byte = 8 bits.
> > > - **Total bits per second**:
> > > 60,000MB/second×8bits/byte=480,000Mbits/second (Mbps)
> > >     60,000 MB/second×8 bits/byte=480,000 Mbits/second (Mbps)60,000 \, \text{MB/second} \times 8 \, \text{bits/byte} = 480,000 \, \text{Mbits/second (Mbps)}
> > > - **Interpretation**: The data rate is 480,000 Mbps (megabits per second).
> > > 
> > > ### **Step 6: Convert Mbps to Gbps**
> > > 
> > > - **Mbps to Gbps conversion**: 1 Gbps = 1,000 Mbps.
> > > - **Total bandwidth in Gbps**:
> > > 480,000Mbps÷1,000=480Gbps
> > >     480,000 Mbps÷1,000=480 Gbps480,000 \, \text{Mbps} \div 1,000 = 480 \, \text{Gbps}
> > > - **Verification**: This matches the diagram’s final bandwidth requirement of 480 Gbps.
> > > - **Interpretation**: YouTube requires 480 Gbps (gigabits per second) of bandwidth to handle the upload of 30,000 minutes of video content per minute.
> > 
> 
> > [!note]+ Download bandwidth
> > - 500 hours/minute uploaded → 30,000 minutes/minute.
> > - With a 1:300 upload:view ratio → 9,000,000 viewing minutes/minute.
> > - Each viewing minute requires 10 MB/minute.
> > - Total = 9,000,000 × 10 MB/minute = 90,000,000 MB/minute.
> > - Per second = 90,000,000 ÷ 60 = 1,500,000 MB/second.
> > - In bits = 1,500,000 × 8 = 12,000,000 Mbps = 12,000 Gbps = 12 Tbps.
> > 
> > ### **Step 1: Understand the Upload:View Ratio**
> > 
> > - The upload:view ratio of 1:300 means that for every 1 minute of video uploaded, 300 minutes of video are viewed.
> > - This ratio reflects the demand on the streaming side relative to the upload side. Since 500 video hours are uploaded per minute, we need to determine how much viewing demand this generates.
> > 
> > ### **Step 2: Calculate Total Viewing Hours per Minute**
> > 
> > - **Upload hours per minute**: 500 hours/minute (given).
> > - **Convert to minutes**: 500 hours × 60 minutes/hour = 30,000 video minutes uploaded per minute.
> > - **Viewing minutes per uploaded minute**: With a 1:300 ratio, each uploaded minute of video results in 300 minutes of video being viewed.
> > - **Total viewing minutes per minute**:
> > 30,000uploaded minutes/minute×300view ratio=9,000,000viewing minutes/minute
> >     30,000 uploaded minutes/minute×300 view ratio=9,000,000 viewing minutes/minute30,000 \, \text{uploaded minutes/minute} \times 300 \, \text{view ratio} = 9,000,000 \, \text{viewing minutes/minute}
> > - **Convert to viewing hours per minute**:
> > 9,000,000minutes/minute÷60minutes/hour=150,000viewing hours/minute
> >     9,000,000 minutes/minute÷60 minutes/hour=150,000 viewing hours/minute9,000,000 \, \text{minutes/minute} \div 60 \, \text{minutes/hour} = 150,000 \, \text{viewing hours/minute}
> > 
> > ### **Step 3: Calculate Total Viewing Minutes per Minute**
> > 
> > - The viewing hours per minute (150,000 hours) can be converted back to minutes for consistency with the bandwidth per minute metric:
> > 150,000hours/minute×60minutes/hour=9,000,000viewing minutes/minute
> >     150,000 hours/minute×60 minutes/hour=9,000,000 viewing minutes/minute150,000 \, \text{hours/minute} \times 60 \, \text{minutes/hour} = 9,000,000 \, \text{viewing minutes/minute}
> > - This confirms the total demand: 9 million minutes of video are viewed every minute due to the uploads.
> > 
> > ### **Step 4: Calculate Total Bandwidth in MB per Minute**
> > 
> > - **Bandwidth per minute of video**: 10 MB/minute (given as the average streaming bandwidth required to deliver each minute of video).
> > - **Total bandwidth in MB per minute**:
> > 9,000,000viewing minutes/minute×10MB/minute=90,000,000MB/minute
> >     9,000,000 viewing minutes/minute×10 MB/minute=90,000,000 MB/minute9,000,000 \, \text{viewing minutes/minute} \times 10 \, \text{MB/minute} = 90,000,000 \, \text{MB/minute}
> > 
> > ### **Step 5: Convert MB/minute to MB/second**
> > 
> > - **Seconds per minute**: 60 seconds/minute.
> > - **Bandwidth in MB/second**:
> > 90,000,000MB/minute÷60seconds/minute=1,500,000MB/second
> >     90,000,000 MB/minute÷60 seconds/minute=1,500,000 MB/second90,000,000 \, \text{MB/minute} \div 60 \, \text{seconds/minute} = 1,500,000 \, \text{MB/second}
> > 
> > ### **Step 6: Convert MB/second to Bits per Second (bps)**
> > 
> > - **Bytes to bits conversion**: 1 byte = 8 bits.
> > - **Total bits per second**:
> > 1,500,000MB/second×8bits/byte=12,000,000Mbits/second (Mbps)
> >     1,500,000 MB/second×8 bits/byte=12,000,000 Mbits/second (Mbps)1,500,000 \, \text{MB/second} \times 8 \, \text{bits/byte} = 12,000,000 \, \text{Mbits/second (Mbps)}
> > 
> > ### **Step 7: Convert Mbps to Gbps and Tbps**
> > 
> > - **Mbps to Gbps**: 1 Gbps = 1,000 Mbps.
> > 12,000,000Mbps÷1,000=12,000Gbps
> >     12,000,000 Mbps÷1,000=12,000 Gbps12,000,000 \, \text{Mbps} \div 1,000 = 12,000 \, \text{Gbps}
> > - **Gbps to Tbps**: 1 Tbps = 1,000 Gbps.
> > 12,000Gbps÷1,000=12Tbps
> >     12,000 Gbps÷1,000=12 Tbps12,000 \, \text{Gbps} \div 1,000 = 12 \, \text{Tbps}
> > 
> > ### 
> 
> > [!note]+ Number of servers: 
> > A server can handle 8000 request per second
> > 
> > No of server: No of active user / queries handled per server: 500m / 8000 = 62.5k
> 
> **Note:** In a real-world scenario, YouTube’s design requires storage for thumbnails, users’ data, video metadata, users’ channel information, and so on. Since the storage requirement for these data sets will not be significant compared to video files, we ignore it for simplicity’s sake.
> 
> 

> [!note]+ High-level design
> ![](images/youtube-06.png)
> 
> 1. The user uploads a video to the server.
> 2. The server stores the metadata and the accompanying user data to the database and, at the same time, hands over the video to the encoder for encoding (see 2.1 and 2.2 in the illustration above).
> 3. The encoder, along with the transcoder, compresses the video and transforms it into multiple resolutions (like 2160p, 1440p, 1080p, and so on). The videos are stored on blob storage (similar to GFS or S3).
> 4. Some popular videos may be forwarded to the CDN, which acts as a cache.
> 5. The CDN, because of its vicinity to the user, lets the user stream the video with low latency. However, CDN is not the only infrastructure for serving videos to the end user, which we will see in the detailed design.

> [!note]+ API design
> ![](images/youtube-07.png)
> 
> > [!note]+ Upload
> > The video file is broken down into smaller packets and uploaded to the server in order. In case of failure, YouTube can store data for a limited time and resume the upload if the user retries.
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `user_id` | This is the user that is uploading the video. |
> > | `video_file` | This is the video file that the user wants to upload. |
> > | `category_id` | This refers to the category a video belongs to. Typical categories can be “Entertainment,” “Engineering,” “Science,” and so on. |
> > | `title` | This is the title of the video. |
> > | `description` | This is the description of the video. |
> > | `tags` | This refers to the specific topics the content of the video covers. The `tags` can improve search results. |
> > | `default_language` | This is the default language a page will show to the user when the video is streamed. |
> > | `privacy_settings` | This refers to the privacy of the video. Generally, videos can be a public asset or private to the uploader. |
> 
> > [!note]+ Stream video
> > The server will store different qualities of the same video in its storage and serve users based on their transmission rate.
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `screen_resolution` | The server can best optimize the video if the user's screen resolution is known. |
> > | `user_bitrate` | The transmission capacity of the user is required to understand which quality of video chunks should be transferred to the client or user. |
> > | `device_chipset` | Many YouTube users watch content on handheld devices, which makes it important to know the handling capabilities of these devices to better serve the users. |
> 
> > [!note]+ Search
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `search_string` | This is the string used for searching videos by their title. |
> > | `length` (optional) | This is used to filter videos based on their length in terms of time. |
> > | `quality` (optional) | This is used to filter videos based on the resolution, like 2048p, 1440p, 1080p, and so on. |
> > | `upload_date` (optional) | This is used to filter videos based on their upload date to YouTube. |
> 
> > [!note]+ Like - Dislike
> 
> 
> > [!note]+ Comment
> 
> 
> > [!note]+ View thumbnail
> 

> [!note]+ Database schema
> ![](images/youtube-01.png)

> [!note]+ Detailed design components
> ![](images/youtube-08.png)
> 
> - **Load balancers**: To divide a large number of user requests among the web servers, we require load balancers.
> - **Web servers**: Web servers take in user requests and respond to them. These can be considered the interface to our API servers that entertain user requests.
> - **Application server**: The application and business logic resides in application servers. They prepare the data needed by the web servers to handle the end users’ queries.
> - **User and metadata storage**: Since we have a large number of users and videos, the storage required to hold the metadata of videos and the content related to users must be stored in different storage clusters. This is because a large amount of not-so-related data should be decoupled for scalability purposes.
> - **Bigtable**: For each video, we’ll require multiple thumbnails. Bigtable is a good choice for storing thumbnails because of its high throughput and scalability for storing key-value data. Bigtable is optimal for storing a large number of data items each below 10 MB. Therefore, it is the ideal choice for YouTube’s thumbnails.
> - **Upload storage**: The upload storage is temporary storage that can store user-uploaded videos.
> - **Encoders**: Each uploaded video requires compression and transcoding into various formats. Thumbnail generation service is also obtained from the encoders. **Encoders** and transcoders compress videos and transform them into different formats and qualities to support varying numbers of devices according to their screen resolution and bandwidth.
> - **CDN and colocation sites**: CDNs and colocation sites store popular and moderately popular content that is closer to the user for easy access. Colocation centers are used where it’s not possible to invest in a data center facility due to business reasons.

> [!note]+ Design flow and technology usage
> 1. The user can upload a video by connecting to the web servers. The web server can run Apache or Lighttpd. Lighttpd is preferable because it can serve static pages and videos due to its fast speed.
> 2. Requests from the web servers are passed onto application servers that can contact various data stores to read or write user, videos, or videos’ metadata. There are separate web and application servers because we want to decouple clients’ services from the application and business logic. Different programming languages can be used on this layer to perform different tasks efficiently. For example, the C programming language can be used for encryption. Moreover, this gives us an additional layer of caching, where the most requested objects are stored on the application server while the most frequently requested pages will be stored on the web servers.
> 3. Multiple storage units are used. Let’s go through each of these:
>     1. Upload storage is used to store user-uploaded videos temporarily before they are encoded.
>     2. User account data is stored in a separate database, whereas videos metadata is stored separately. The idea is to separate the more frequently and less frequently accessed storage clusters from each other for optimal access time. We can use MySQL if there are a limited number of concurrent reads and writes. However, as the number of users—and therefore the number of concurrent reads and writes—grows, we can move towards NoSQL types of data management systems.
>     3. Since Bigtable is based on Google File System (GFS), it is designed to store a large number of small files with low retrieval latency. It is a reasonable choice for storing thumbnails.
> 4. The encoders generate thumbnails and also store additional metadata related to videos in the metadata database. It will also provide popular and moderately popular content to CDNs and colocation servers, respectively.
> 5. The user can finally stream videos from any available site.

> [!note]+ Search
> Each new video uploaded to YouTube will be processed for data extraction. We can use a JSON file to store extracted data, which includes the following:
> 
> - Title of the video.
> - Channel name.
> - Description of the video.
> - The content of the video, possibly extracted from the transcripts.
> - Video length.
> - Categories.
> 
> ![](images/youtube-02.png)
> 
> Each of the JSON files can be referred to as a document. Next, keywords will be extracted from the documents and stored in a key-value store. The *key* in the key-value store will hold all the keywords searched by the users, while the *value* in the key-value store will contain the occurrence of each key, its frequency, and the location of the occurrence in the different documents. When a user searches for a keyword, the videos with the most relevant keywords will be returned.
> 
> The approach above is simplistic, and the relevance of keywords is not the only factor affecting search in YouTube. In reality, a number of other factors will matter. The processing engine will improve the search results by filtering and ranking videos. It will make use of other factors like view count, the watch time of videos, and the context, along with the history of the user, to improve search results.

> [!note]+ Fulfilling requirements
> 
> 1. **Low latency/Smooth streaming** can be achieved through these strategies:
>     - Geographically distributed cache servers at the ISP level to keep the most viewed content.
>     - Choosing appropriate storage systems for different types of data.
> For example, we’ll can use Bigtable for thumbnails, blob storage for
> videos, and so on.
>     - Using caching at various layers via a distributed cache management system.
>     - Utilizing content delivery networks (CDNs) that make heavy use of
> caching and mostly serve videos out of memory. A CDN deploys its
> services in close vicinity to the end users for low-latency services.
> 2. **Scalability**: We’ve taken various steps to ensure
> scalability in our design as depicted in the table below. The horizontal scalability of web and application servers will not be a problem as the users grow. However, MySQL storage cannot scale beyond a certain point. As we’ll see in the coming sections, that may require some
> restructuring.
> 3. **Availability**: The system can be made available
> through redundancy by replicating data to as many servers as possible to avoid a single point of failure. Replicating data across data centers
> will ensure high availability, even if an entire data center fails
> because of power or network issues. Furthermore, local load balancers
> can exclude any dead servers, and global load balancers can steer
> traffic to a different region if the need arises.
> 4. **Reliability**: YouTube’s system can be made reliable
> by using data partitioning and fault-tolerance techniques. Through data
> partitioning, the non-availability of one type of data will not affect
> others. We can use redundant hardware and software components for fault
> tolerance. Furthermore, we can use the heartbeat protocol to monitor the health of servers and omit servers that are faulty and erroneous. We can use a variant of consistent hashing to add or remove servers seamlessly and reduce
> the burden on specific servers in case of non-uniform load.
> 
> ![](images/youtube-03.png)

> [!note]+ Trade off solution
> > [!note]+ Consistency
> > Prefers high availability and low latency. However, strong consistency can take a hit because of high availability. Nonetheless, for a system like YouTube, we can afford to let go of strong consistency. This is because we don’t need to show a consistent feed to all the users. For example, different users subscribed to the same channel may not see a newly uploaded video at the same time. It’s important to mention that we’ll maintain strong consistency of user data. This is another reason why we’ve decoupled user data from video metadata.
> 
> > [!note]+ Bigtable versus MySQL
> > The primary reason for the choice is performance and flexibility. The number of users in YouTube may not scale as much as the number of videos and thumbnails do. Moreover, we require storing the user and metadata in structured form for convenient searching. Therefore, MySQL is a suitable choice for such cases.
> > 
> > However, the number of videos uploaded and the thumbnails for each video would be very large in number. Scalability needs would force us to use a custom or NoSQL type of design for that storage. One could use alternatives to GFS and Bigtable, such as HDFS and Cassandra.
> 
> > [!note]+ Duplicated videos
> > The current YouTube design doesn’t handle duplicate videos that have been uploaded by a user or spammers. Duplicated videos take extra space, which leads to a trade-off. As a result, we either waste storage space or face an additional complexity to the upload process for handling duplicate videos.
> > 
> > Assume that 50 out of 500 hours of videos uploaded to YouTube are duplicates. Considering that one minute of video requires 6 MB of storage space, the duplicated content will take up the following storage space:  `(50 x 60) minutes x 6 MB/min = 18 GB`
> > 
> > If we avoid video duplication, we can save up to 9.5 petabytes of storage space in a year. The calculations are as follows:
> >     `18 GB/min x (60 x 24 x 365) total minutes in an year = 9.5 Peta Bytes`
> > 