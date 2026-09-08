---
---
# twitter
> [!note]+ Functional requirements
> - **Post Tweets**: Registered users can post one or more Tweets on Twitter.
> - **Delete Tweets**: Registered users can delete one or more of their Tweets on Twitter.
> - **Like or dislike Tweets**: Registered users can like and dislike public and their own Tweets on Twitter.
> - **Reply to Tweets**: Registered users can reply to the public Tweets on Twitter.
> - **Search Tweets**: Registered users can search Tweets by typing keywords, hashtags, or usernames in the search bar on Twitter.
> - **View user or home timeline**: Registered users can view the user’s timeline, which contains their own Tweets. They can also view the home’s timeline, which contains followers’ Tweets on Twitter.
> - **Follow or unfollow the account**: Registered users can follow or unfollow other users on Twitter.
> - **Retweet a Tweet**: Registered users can Retweet public Tweets of other users on Twitter.

> [!note]+ Non-functional requirements
> **Availability**: Many people and organizations use Twitter to communicate time-sensitive information (service outage messages). Therefore, our service must be highly available and have a good uptime percentage.
> **Latency**: The latency to show the most recent top Tweets in the home timeline could be a little high. However, near real-time services, such as Tweet distribution to followers, must have low latency.
> **Scalability**: The workload on Twitter is read-heavy, where we have many readers and relatively few writers, which eventually requires the scalability of computational resources. Some estimates suggest a 1:1000 write-to-read ratio for Twitter. Although the Tweet is limited to 280 characters, and the video clip is limited to 140s by default, we need high storage capacity to store and deliver Tweets posted by public figures to their millions of followers.
> **Reliability**: All Tweets remain on Twitter. This means that Twitter never deletes its content. So there should be a promising strategy to prevent the loss or damage of the uploaded content.
> **Consistency**: There’s a possibility that a user on the east coast of the US does not get an immediate status (like, reply, and so on.) update on the Tweet, which is liked or Retweeted by a user on the west coast of the US. However, the user on the west coast of the US needs an immediate status update on his like or reply. An effective technique is needed to offer rapid feedback to the user (who liked someone’s post), then to other specified users in the same region, and finally to all worldwide users linked to the Tweet.

> [!note]+ API Design
> > [!note]+ Post
> > - `postTweet(user_id, access_type, tweet_type, content, tweet_length, media_field, post_time, tweet_location, list_of_used_hashtags, list_of_tagged_people)`
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `user_id` | It indicates the unique ID of the user who posted the Tweet. |
> > | `access_type` | It tells us whether the Tweet is protected (that is, only visible to followers) or public. |
> > | `tweet_type` | It indicates whether the Tweet is text-based, video-clip based, image(s)-based, or consisting of different types. |
> > | `content` | It specifies the Tweet’s actual content (text). |
> > | `tweet_length` | It represents the text length in the Tweet. In the case of video, it tells us the duration and size of a video. |
> > | `media_field` | It specifies the type of media (image, video, GIF, and so on) delivered in each Tweet. |
> 
> > [!note]+ Like Dislike
> > - `likeTweet(user_id, tweet_id, tweeted_user_id, user_location)`
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `user_id` | It indicates the unique ID of the user who liked the Tweet. |
> > | `tweet_id` | It indicates the Tweet's unique ID. |
> > | `tweeted_user_id` | This is the unique ID of the user who posted the Tweet. |
> > | `user_location` | It denotes the location of the user who liked the Tweet. |
> 
> > [!note]+ Reply
> > - `replyTweet(user_id, tweet_id, tweeted_user_id, reply_type, reply_content, reply_length)`
> > 
> 
> > [!note]+ Search
> > `searchTweet(user_id, search_term, max_result, exclude, media_field, expansions, sort_order, next_token, user_location)`
> > 
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `search_term` | It is a string containing the search keyword or phrase. |
> > | `max_result` | It is the number of Tweets returned per response page. By default, the Tweets per response is 10. |
> > | `exclude` | It specifies what to exclude from the returned Tweets, that is, replies and retweets. The maximum limit on returned Tweets is 3200, but when we exclude replies, the maximum limit is reduced to 800 Tweets. |
> > | `media_field` | It specifies the media (image, video, GIF) delivered in each returned Tweet. |
> > | `expansions` | It enables us to request additional data objects in the returned Tweets, such as any mentioned user, referenced Tweet, attached media, attached places objects, and so on. |
> > | `sort_order` | It specifies the order in which Tweets are returned. By default, it will return the most recent Tweets first. |
> > | `next_token` | It is used to get the next page of results. For instance, if `max_result` is set to 100 Tweets, and the result set contains 200 Tweets, then the value of `next_token` is directly pulled from the response to request the next page containing the following 100 Tweets. The last result (page) will not have a `next_token`. |
> 
> > [!note]+ Home timeline
> > `viewHome_timeline(user_id, tweets_count, max_result, exclude, next_token, user_location)`
> > 
> > 
> > 
> > 
> > 
> > 
> 
> > [!note]+ Follow
> > `followAccount(account_id, followed_account_id)`
> 
> > [!note]+ Retweet
> > retweet(user_id, tweet_id, retweet_user_id)

> [!note]+ Q&A
> > [!note]+ It’s New Year’s Eve, and Twitter is expecting a huge surge in traffic. As a system design engineer, what changes would you make to the high-level design to ensure the system is ready for this traffic and does not experience downtime?
> > 1. **Caching**: Implement caching strategies for frequently accessed data to reduce the load on the database and ensure faster response times.
> > 2. **Database Scaling**: Add more database servers to distribute the load more effectively, preventing any single database from becoming a bottleneck.
> > 3. **Load Balancing**: Optimize the load balancers to evenly distribute the increased traffic across all servers, ensuring no single server is overwhelmed.
> > 4. **Failover Strategy**: Have a backup plan in case of a failure, including standby servers or systems that can quickly take over in case the primary system fails.
> > 5. **Sharded Counters**: Increase the number of shards in its sharded counters to handle the expected burst of writes during interactions with tweets, which helps in managing high write loads more efficiently.