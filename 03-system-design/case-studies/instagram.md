---
---
# instagram
> [!note]+ Functional
> - **Post photos and videos**: The users can post photos and videos on Instagram.
> - **Follow and unfollow users**: The users can follow and unfollow other users on Instagram.
> - **Like or dislike posts**: The users can like or dislike posts of the accounts they follow.
> - **Search photos and videos**: The users can search photos and videos based on captions and location.
> - **Generate news feed**: The users can view the news feed consisting of the photos and videos (in chronological order) from all the users they follow. Users can also view suggested and promoted photos in their news feed.
> 

> [!note]+ Non-functional
> - **Scalability**: The system should be scalable to handle millions of users in terms of computational resources and storage.
> - **Latency**: The latency to generate a news feed should be low.
> - **Availability**: The system should be highly available.
> - **Durability** Any uploaded content (photos and videos) should never get lost.
> - **Consistency**: We can compromise a little on consistency. It is acceptable if the content (photos or videos) takes time to show in followers’ feeds located in a distant region.
> - **Reliability**: The system must be able to tolerate hardware and software failures.

> [!note]+ Resource estimation
> 1b users
> 
> 500m daily active users
> 
> 60m photos and 35m videos are shared per day
> 
> 3MB as the maximum size of each photo
> 
> 150MB as the maximum size of each video
> 
> Each user sends 20 requests per day to the service
> 
> Ratio of readers to writers 100:1
> 
> A server can handle 8k rps
> 
> > [!note]+ Storage
> > 60m photos/day * 3MB = 180TB/day
> > 
> > 35m photos/day * 150MB = 5.250TB/day
> > 
> > Total space for a year: 5430TB/day  * 365day = 1981950 TB
> > 
> > Besides photos and videos, we have ignored comments, status sharing data, and so on. Moreover, we also have to store users’ information and post metadata, for example, userID, photo, and so on. So, to be precise, we need more than 5430 TB/day, but to keep our design simple, let’s stick to the 5430 TB/day.
> > 
> 
> > [!note]+ Bandwidth
> > 5430TB/day / 86400s = 62.84GB/s ~ 502.8Gbps
> > 
> > Incoming: 502.8 Gbps
> > 
> > Outgoing: 100 * 502.8 Gbps ~ 50.28 Tbps
> > 
> > Outgoing bandwidth is fairly high. We can use compression to reduce the media size substantially. Moreover, we’ll place content close to the users via CDN and other caches in IXP and ISPs to serve the content at high speed and low latency.
> > 
> 
> > [!note]+ No of server
> > Queries handled by a server perday: 8k rps * 60 * 60 * 24 = 691.200.000
> > 
> > (No of active daily user * request by each user per day) / no of queries handled per server a day = 15

> [!note]+ API design
> > [!note]+ `postMedia(userID, media_type, list_of_hashtags, caption)`
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `media_type` | It indicates the type of media (photo or video) in a post. |
> > | `list_of_hashtags` | It represents all hashtags (maximum limit 30 hashtags) in a post. |
> > | `caption` | It is a text (maximum limit is 2,200 characters) in a user’s post. |
> 
> > [!note]+ `followUser(userID, target_userID)`
> 
> 
> > [!note]+ `likePost(userID, post_id)`
> 
> 
> > [!note]+ `searchMedias(userID, keyword)`
> 
> 
> > [!note]+ `viewNewsfeed(userID, generate_timeline)`
> > It indicates the time when a user requests news feed generation. Instagram shows the posts that are not seen by the user between the last news feed request and the current news feed request.

> [!note]+ Storage schema
> ![](images/instagram-01.png)
> 
> We’ll store the photos and videos in a blob store (like S3) and save the path of the photo or video in the table as it is efficient to save larger data in a distributed storage.

> [!note]+ Data estimation
> ![](images/instagram-02.png)
> 

> [!note]+ Detail design
> > [!note]+ Upload, view, search photo
> > ![](images/instagram-03.png)
> 
> > [!note]+ Generate timeline
> > > [!note]+ Pull approach
> > > When a user opens their Instagram, we send a request for timeline generation. First, we fetch the list of people the user follows, get the photos they recently posted, store them in queues, and display them to the user. But this approach is slow to respond as we generate a timeline every time the user opens Instagram.
> > > 
> > > We can substantially reduce user-perceived latency by generating the timeline offline. For example, we define a service that fetches the relevant data for the user before, and as the person opens Instagram, it displays the timeline. This decreases the latency rate to show the timeline. Let’s take a look at the slides below to understand the problem and its solution.
> > > 
> > > ![](images/instagram-04.png)
> > > 
> > > > What are the shortcomings of the pull approach?
> > > 
> > > is a read-heavy system. Many people don’t post any photos and instead just view others’ posts. So, the calls we make to fetch the recent posts from every follower will usually return nothing. Hence, we should keep in mind that it is not a write-heavy system and should develop a possible solution to cater to it.
> > > 
> > > 
> > > 
> > > 
> > 
> > > [!note]+ Push
> > > In a **push approach**, every user is responsible for pushing the content they posted to the people’s timelines who are following them. In the previous approach, we pulled the post from each follower, but in the current approach, we push the post to each follower.
> > > 
> > > ![](images/instagram-05.png)
> > > 
> > > > What are the shortcomings of the push approach?
> > > 
> > > Consider an account that belongs to a celebrity, like Cristiano Ronaldo, who has over 400 million followers. So if he posts a photo or a video, we will push the links of the photo/video to 400 million+ users, which is inefficient.
> > 
> > > [!note]+ Hybrid
> > > - **Push-based users**: The users who have a followers count of hundreds or thousands.
> > > - **Pull-based users**: The users who are celebrities and have followers count of a hundred thousand or millions.
> > > 
> > > The timeline service pulls the data from pull-based followers and adds it to the user’s timeline. The push-based users push their posts to the timeline service of their followers so the timeline service can add to the user’s timeline.
> > > 
> > > ![](images/instagram-06.png)
> > > 
> 
> ![](images/instagram-07.png)

> [!note]+ Point to ponder
> How can we count millions of interactions (like or view) on a celebrity post?
> 
> We can use [sharded counters](https://www.educative.io/collection/page/10370001/4941429335392256/6126387596886016) to count the number of multiple interactions for a particular user. Each counter has a number of shards distributed across various edge servers to reduce the load on the application server and latency. Users nearest to the edge server get the updated count frequently on a specific post compared to those in distant regions.

> [!note]+ Fulfill non-functional requirements
> - **Scalability**: We can add more servers to application service layers to make the scalability better and handle numerous requests from the clients. We can also increase the number of databases to store the growing users’ data.
> - **Latency**: The use of cache and CDNs have reduced the content fetching time.
> - **Availability**: We have made the system available to the users by using the storage and databases that are replicated across the globe.
> - **Durability:** We have persistent storage that maintains the backup of the data so any uploaded content (photos and videos) never gets lost.
> - **Consistency**: We have used storage like blob stores and databases to keep our data consistent globally.
> - **Reliability**: Our databases handle [replication](https://www.educative.io/courses/grokking-modern-system-design-interview-for-engineers-managers/data-replication) and redundancy, so our system stays reliable and data is not lost. The load balancing layer routes requests around failed servers.