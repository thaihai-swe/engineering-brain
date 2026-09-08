---
---
# quora
> [!note]+ Requirements
> > [!note]+ Functional
> > - **Questions and answers**: Users can ask questions and give answers. Questions and answers can include images and videos.
> >     - An answer is the core response to a question, intended to directly address the query with a detailed, structured, and comprehensive solution.
> >     - Answers are typically longer, more formal, and aim to provide value by solving the problem or sharing expertise.
> >     - A comment is a secondary interaction, often used to provide feedback, ask for clarification, or add minor supplementary information to an answer or question. Comments are typically short, informal, and conversational.
> > - **Upvote/downvote and comment**: It is possible for users to upvote, downvote, and comment on answers.
> > - **Search**: Users should have a search feature to find questions already asked on the platform by other users.
> > - **Recommendation system**: A user can view their feed, which includes topics they’re interested in. The feed can also include questions that need answers or answers that interest the reader. The system should facilitate user discovery with a recommender system.
> > - **Ranking answers**: We enhance user experience by ranking answers according to their usefulness. The most helpful answer will be ranked highest and listed at the top.
> > 
> 
> > [!note]+ Non-functional
> > - **Scalability**: The system should scale well as the number of features and users grow with time. It means that the performance and usability should not be impacted by an increasing number of users.
> > - **Consistency**: The design should ensure that different users’ views of the same content should be consistent. In particular, critical content like questions and answers should be the same for any collection of viewers. However, it is not necessary that all users of Quora see a newly posted question, answer, or comment right away.
> > - **Availability**: The system should have high availability. This applies to cases where servers receive a large number of concurrent requests.
> > - **Performance**: The system should provide a smooth experience to the user without a noticeable delay.
> 
> ![](images/quora-05.png)

> [!note]+ Resource estimation
> > [!note]+ Assumptions
> > **User Base**
> > 
> > - Total users: 1 billion.
> > - Daily active users (DAU): 300 million.
> > 
> > **Usage Patterns**
> > 
> > - Each active user posts 1 question per day.
> > - Each question receives 2 responses (answers) on average.
> > - Each question receives 10 upvotes on average.
> > - Each question receives 2 searches per day on average.
> > - Each question receives 5 comments in total.
> > - Each active user views 20 questions per day.
> > 
> > **Data Characteristics**
> > 
> > - Collective storage for textual content (question + answers + comments) per question: 100 KB.
> > - 15% of questions have an image (estimated at 250 KB per image).
> > - 5% of questions have a video (estimated at 5 MB per video).
> > - Text encoding: 1 byte per character (ASCII/UTF-8 English), with 100 KB ≈ 102,400 characters total per question (question + 2 answers + 5 comments).
> > - Video streaming bandwidth: 10 MB/minute
> 
> > [!note]+ Daily load
> > **Questions Posted** = 300 million DAU × 1 question/user/day = 300 million questions/day.
> > 
> > **Answers Posted = **300 million questions × 2 answers/question = 600 million answers/day.
> > 
> > - **Upvotes = **300 million questions × 10 upvotes/question = 3 billion upvotes/day.
> > - **Comments = **300 million questions × 5 comments/question = 1.5 billion comments/day.
> > - **Searches = **300 million questions × 2 searches/question = 600 million searches/day.
> > - **Question Views = **300 million DAU × 20 views/user/day = 6 billion question views/day.
> > 
> > ### **Total Actions**:
> > 
> > - Questions: 300 million.
> > - Answers: 600 million.
> > - Upvotes: 3 billion.
> > - Comments: 1.5 billion.
> > - Searches: 600 million.
> > - Views: 6 billion.
> > - **Total**: 300M + 600M + 3,000M + 1,500M + 600M + 6,000M = 11,000 million = 11 billion actions/day.
> 
> > [!note]+ Storage estimation
> > ### **Textual Data per Question**
> > 
> > - **Text Size**: 100 KB per question (includes question + 2 answers + 5 comments).
> > - **Daily Text Data**:
> >     - 300 million questions × 100 KB = 30,000,000 KB = 30,000 MB = 30 GB/day.
> > 
> > ### **Media Data per Question**
> > 
> > - **Images**:
> >     - 15% of questions have an image.
> >     - 300 million × 0.15 = 45 million questions with images.
> >     - 45 million × 250 KB = 11,250,000 KB = 11,250 MB = 11.25 GB/day.
> > - **Videos**:
> >     - 5% of questions have a video.
> >     - 300 million × 0.05 = 15 million questions with videos.
> >     - 15 million × 5 MB = 75,000 MB = 75 GB/day.
> > - **Total Media Data**:
> >     - 11.25 GB (images) + 75 GB (videos) = 86.25 GB/day.
> > 
> > ### **Total Data Generated per Day**
> > 
> > - Text: 30 GB.
> > - Media: 86.25 GB.
> > - **Total**: 30 GB + 86.25 GB = 116.25 GB/day.
> > 
> 
> > [!note]+ Bandwidth
> > > [!note]+ Incoming (Uploads)
> > > - **Data from Questions/Answers/Comments**:
> > >     - Text: 30 GB/day.
> > >     - Images: 11.25 GB/day.
> > >     - Videos: 75 GB/day.
> > >     - Total: 116.25 GB/day.
> > > - **Rate**: 116.25 GB ÷ 86,400 seconds/day ≈ 1.346 MB/second.
> > > - **Convert to Mbps**: 1.346 MB/second * 8 bits/byte
> > 
> > > [!note]+ Outgoing (Streaming / Search / Views)
> > > **Text and Image Views**
> > > 
> > > - Assume views involve retrieving text (100 KB) and images (250 KB for 15% of views).
> > > - Total view data = 6 billion views × 100 KB = 600,000 MB = 600 GB/day (text only).
> > > - Images in 15% of views = 6B × 0.15 × 250 KB = 225,000 MB = 225 GB/day.
> > > - Total text + images = 600 GB + 225 GB = 825 GB/day.
> > > - Rate = 825 GB ÷ 86,400 ≈ 9.55 MB/second.
> > > - Peak Rate = 9.55 MB/second × 2 ≈ 19.1 MB/second.
> > > - Mbps = 19.1 MB/second × 8 = 152.8 Mbps.
> > > 
> > > **Video Streaming**
> > > 
> > > - 5% of questions have videos (15 million videos).
> > > - With 1:300 upload:view ratio (from prior lesson), 15M × 300 = 4.5 billion video views/day.
> > > - Each video minute streamed = 10 MB/minute.
> > > - Assuming each video is 5 minutes (5 MB upload), streamed at 10 MB/5 minutes = 2 MB/view.
> > > - Total video data = 4.5B × 2 MB = 9,000,000 MB = 9,000 GB/day.
> > > - Rate = 9,000 GB ÷ 86,400 ≈ 104.17 MB/second.
> > > - Peak Rate = 104.17 MB/second × 2 ≈ 208.34 MB/second.
> > > - bps = 208.34 MB/second × 8 = 1,666.72 Mbps = 1.667 Gbps.
> 
> > [!note]+ Server
> > Total actions: 11 billion/day ÷ 86,400 seconds/day ≈ 127,315 requests/second.
> > 
> > Peak: 127,315 × 2 ≈ 254,630 requests/second.
> > 
> > Assume 1 server handles 1,000 requests/second.
> > 
> > - **Required Servers**: 254,630 ÷ 1,000 ≈ 255 servers at peak.
> > - **Redundancy**: 2x for failover = 510 servers.
> > - **CPU/Memory**: Each server with 4 vCPUs, 8 GB RAM.

> [!note]+ Design
> ![](images/quora-06.png)
> 
> ![](images/quora-07.png)
> 
> > [!note]+ Component breakdown
> > ### **1. Client**
> > 
> > - **Description**: Users accessing Quora via web or mobile apps.
> > - **Role**: Initiates requests (e.g., POST questions, GET feeds) and receives responses.
> > - **Details**: Supports rich media uploads (e.g., 250 KB images, 5 MB videos) and interacts with the CDN for media.
> > - **Interaction**: Sends requests to the load balancer; fetches static content via the CDN.
> > 
> > ### **2. Load Balancer**
> > 
> > - **Description**: Distributes incoming traffic across service hosts.
> > - **Role**: Ensures load balancing and high availability.
> > - **Details**: Handles 254,630 requests/second peak using algorithms like least connections. Deployed across multiple nodes (e.g., AWS ELB).
> > - **Interaction**: Routes requests to service hosts, with fallback to CDN for static content.
> > 
> > ### **3. CDN (Content Delivery Network)**
> > 
> > - **Description**: A global network of edge servers for caching and delivering static content.
> > - **Role**: Serves images (11.25 GB/day), videos (75 GB/day, 1.667 Gbps peak), and cached pages.
> > - **Details**: Pulls media from blob storage, reducing latency (<100 ms) and offloading web servers.
> > - **Interaction**: Clients access CDN directly for static content; CDN fetches from blob storage on cache misses.
> > 
> > ### **4. Service Hosts**
> > 
> > - **Description**: Consolidated servers combining web and application server functionalities (as per the updated design).
> > - **Role**: Processes HTTP requests, generates pages, and executes business logic.
> > - **Details**:
> >     - **Manager Processes**: Oversees task distribution, enqueuing tasks into queues using a routing library.
> >         - Tasks are prioritized (e.g., high-priority for database writes, low-priority for analytics).
> >     - **Worker Processes**: Dequeue and execute tasks (e.g., save questions, update views), handling 1,000 requests/second per host.
> >     - **Scaling**: 510 service hosts (4 vCPUs, 8 GB RAM each) to manage the peak load.
> >     - **Functionality**: Generates static page parts (e.g., HTML skeleton) and dynamic content (e.g., question data).
> > - **Interaction**: Receives requests from the load balancer, processes them, and interacts with databases, caches, and Kafka.
> > 
> > ### **5. Kafka**
> > 
> > - **Description**: A distributed streaming platform for handling real-time data feeds.
> > - **Role**: Manages asynchronous task queues, logs, notifications, and views.
> > - **Details**:
> >     - **Topics**: Streams data like stats (e.g., view counts), notifications (e.g., new answers), logs (e.g., user actions), and views (e.g., 6B/day).
> >     - **Throughput**: Handles high-volume data (e.g., 69,444 views/second) with parallelism.
> >     - **Integration**: Feeds data to feature extraction, ML engine, and analytics.
> > - **Interaction**: Service hosts publish events to Kafka; downstream components (e.g., feature extraction) consume them.
> > 
> > > [!note]+ Use case
> > > - **View Counter (Sharded Counters)**:
> > >     - **Purpose**: Tracks the number of views for questions and answers (6 billion views/day).
> > >     - **Implementation**: Kafka streams view events from service hosts. These events are sharded across topics or partitions to distribute the load (e.g., by question ID). A cron job processes these streams periodically (e.g., every minute) to update view counts in Redis or the partitioned database.
> > >     - **Why Kafka?**: Sharding ensures scalability for high-throughput view tracking, avoiding bottlenecks on service hosts. The async nature prevents real-time contention.
> > >     - **Example**: A user views question “123”; service host publishes to Kafka topic “views”; cron job increments the counter in Redis.
> > > - **Notification System**:
> > >     - **Purpose**: Sends notifications (e.g., “New answer to your question”) to users.
> > >     - **Implementation**: Service hosts publish notification events to a Kafka topic (e.g., “notifications”). A cron job consumes these events, batches them, and sends emails or push notifications via an external service.
> > >     - **Why Kafka?**: Offloads notification generation from the critical path, allowing service hosts to focus on user requests. Batching reduces load on notification services.
> > >     - **Example**: A new answer is posted; Kafka queues the event; cron job sends a notification every 5 minutes.
> > > - **Analytics**:
> > >     - **Purpose**: Generates statistics (e.g., most viewed questions, user engagement) for business insights.
> > >     - **Implementation**: Service hosts log user actions (e.g., searches, upvotes) to a Kafka topic (e.g., “analytics”). A cron job processes these logs offline, aggregating data into a data warehouse or dashboard.
> > >     - **Why Kafka?**: Handles high-volume data (e.g., 11 billion actions/day) with parallelism, avoiding real-time processing overhead on service hosts.
> > >     - **Example**: User upvotes an answer; Kafka logs the event; cron job updates daily engagement stats.
> > > - **Highlight Topics to the User**:
> > >     - **Purpose**: Suggests trending or relevant topics (e.g., “machine learning”) in the user feed.
> > >     - **Implementation**: Service hosts publish topic interaction data to a Kafka topic (e.g., “topics”). A cron job analyzes trends (e.g., based on views, searches) and updates a topic highlight list in Redis or the partitioned database.
> > >     - **Why Kafka?**: Enables offline trend analysis without impacting real-time feed generation, ensuring scalability for 300M DAU.
> > >     - **Example**: Users search “system design”; Kafka queues the data; cron job highlights it as a trending topic.
> > 
> > > [!note]+ Cron Jobs for Task Execution
> > > ```c#
> > > using Confluent.Kafka;
> > > using Microsoft.Extensions.DependencyInjection;
> > > using Microsoft.Extensions.Hosting;
> > > using StackExchange.Redis;
> > > using System;
> > > using System.Collections.Generic;
> > > using System.Threading;
> > > using System.Threading.Tasks;
> > > 
> > > namespace QuoraCronJobs
> > > {
> > >     // Interfaces for simulated dependencies
> > >     public interface INotificationService
> > >     {
> > >         Task SendNotificationAsync(string message);
> > >     }
> > > 
> > >     public interface IAnalyticsStore
> > >     {
> > >         Task SaveAnalyticsAsync(string metric, long value);
> > >     }
> > > 
> > >     // Simulated implementations
> > >     public class NotificationService : INotificationService
> > >     {
> > >         public async Task SendNotificationAsync(string message)
> > >         {
> > >             // Simulate sending notification (e.g., email, push)
> > >             await Task.Delay(1);
> > >             Console.WriteLine($"Sent notification: {message}");
> > >         }
> > >     }
> > > 
> > >     public class AnalyticsStore : IAnalyticsStore
> > >     {
> > >         public async Task SaveAnalyticsAsync(string metric, long value)
> > >         {
> > >             // Simulate saving to a data store
> > >             await Task.Delay(1);
> > >             Console.WriteLine($"Saved analytics: {metric} = {value}");
> > >         }
> > >     }
> > > 
> > >     // Kafka consumer configuration
> > >     public class KafkaConsumerConfig
> > >     {
> > >         public string BootstrapServers { get; set; } = "localhost:9092";
> > >         public string GroupId { get; set; }
> > >     }
> > > 
> > >     // Cron job scheduler and task processor
> > >     public class CronJobService : BackgroundService
> > >     {
> > >         private readonly IConnectionMultiplexer _redis;
> > >         private readonly INotificationService _notificationService;
> > >         private readonly IAnalyticsStore _analyticsStore;
> > >         private readonly KafkaConsumerConfig _kafkaConfig;
> > > 
> > >         // Timers for each cron job (simulating cron intervals)
> > >         private readonly TimeSpan _viewCounterInterval = TimeSpan.FromMinutes(1); // Every minute
> > >         private readonly TimeSpan _notificationInterval = TimeSpan.FromMinutes(5); // Every 5 minutes
> > >         private readonly TimeSpan _analyticsInterval = TimeSpan.FromHours(1); // Hourly
> > >         private readonly TimeSpan _topicHighlightInterval = TimeSpan.FromMinutes(10); // Every 10 minutes
> > > 
> > >         public CronJobService(IConnectionMultiplexer redis, INotificationService notificationService, IAnalyticsStore analyticsStore)
> > >         {
> > >             _redis = redis;
> > >             _notificationService = notificationService;
> > >             _analyticsStore = analyticsStore;
> > >             _kafkaConfig = new KafkaConsumerConfig { GroupId = "quora-cron-group" };
> > >         }
> > > 
> > >         protected override async Task ExecuteAsync(CancellationToken stoppingToken)
> > >         {
> > >             // Start cron jobs with different intervals
> > >             await Task.WhenAll(
> > >                 RunCronJobAsync("ViewCounter", _viewCounterInterval, ProcessViewCounterAsync, stoppingToken),
> > >                 RunCronJobAsync("NotificationSystem", _notificationInterval, ProcessNotificationsAsync, stoppingToken),
> > >                 RunCronJobAsync("Analytics", _analyticsInterval, ProcessAnalyticsAsync, stoppingToken),
> > >                 RunCronJobAsync("TopicHighlight", _topicHighlightInterval, ProcessTopicHighlightsAsync, stoppingToken)
> > >             );
> > >         }
> > > 
> > >         private async Task RunCronJobAsync(string jobName, TimeSpan interval, Func<CancellationToken, Task> jobAction, CancellationToken stoppingToken)
> > >         {
> > >             while (!stoppingToken.IsCancellationRequested)
> > >             {
> > >                 Console.WriteLine($"Starting cron job: {jobName} at {DateTime.UtcNow}");
> > >                 try
> > >                 {
> > >                     await jobAction(stoppingToken);
> > >                 }
> > >                 catch (Exception ex)
> > >                 {
> > >                     Console.WriteLine($"Error in {jobName}: {ex.Message}");
> > >                 }
> > >                 await Task.Delay(interval, stoppingToken);
> > >             }
> > >         }
> > > 
> > >         // Process view counter updates
> > >         private async Task ProcessViewCounterAsync(CancellationToken stoppingToken)
> > >         {
> > >             var consumerConfig = new ConsumerConfig
> > >             {
> > >                 BootstrapServers = _kafkaConfig.BootstrapServers,
> > >                 GroupId = _kafkaConfig.GroupId + "-views",
> > >                 AutoOffsetReset = AutoOffsetReset.Earliest
> > >             };
> > > 
> > >             using var consumer = new ConsumerBuilder<Ignore, string>(consumerConfig).Build();
> > >             consumer.Subscribe("views");
> > > 
> > >             var viewCounts = new Dictionary<string, long>();
> > >             var consumeTimeout = TimeSpan.FromSeconds(10); // Process for 10 seconds per cron run
> > > 
> > >             try
> > >             {
> > >                 var endTime = DateTime.UtcNow + consumeTimeout;
> > >                 while (DateTime.UtcNow < endTime && !stoppingToken.IsCancellationRequested)
> > >                 {
> > >                     var result = consumer.Consume(TimeSpan.FromMilliseconds(100));
> > >                     if (result?.Message != null)
> > >                     {
> > >                         var message = result.Message.Value; // e.g., { "event": "view", "questionId": "123" }
> > >                         var questionId = ExtractQuestionId(message);
> > >                         viewCounts[questionId] = viewCounts.GetValueOrDefault(questionId, 0) + 1;
> > >                     }
> > >                 }
> > > 
> > >                 // Update Redis with aggregated view counts
> > >                 var db = _redis.GetDatabase();
> > >                 foreach (var (questionId, count) in viewCounts)
> > >                 {
> > >                     await db.StringIncrementAsync($"view:{questionId}", count);
> > >                     Console.WriteLine($"Updated view count for question {questionId}: +{count}");
> > >                 }
> > >             }
> > >             finally
> > >             {
> > >                 consumer.Close();
> > >             }
> > >         }
> > > 
> > >         // Process notifications
> > >         private async Task ProcessNotificationsAsync(CancellationToken stoppingToken)
> > >         {
> > >             var consumerConfig = new ConsumerConfig
> > >             {
> > >                 BootstrapServers = _kafkaConfig.BootstrapServers,
> > >                 GroupId = _kafkaConfig.GroupId + "-notifications",
> > >                 AutoOffsetReset = AutoOffsetReset.Earliest
> > >             };
> > > 
> > >             using var consumer = new ConsumerBuilder<Ignore, string>(consumerConfig).Build();
> > >             consumer.Subscribe("notifications");
> > > 
> > >             var messages = new List<string>();
> > >             var consumeTimeout = TimeSpan.FromSeconds(10);
> > > 
> > >             try
> > >             {
> > >                 var endTime = DateTime.UtcNow + consumeTimeout;
> > >                 while (DateTime.UtcNow < endTime && !stoppingToken.IsCancellationRequested)
> > >                 {
> > >                     var result = consumer.Consume(TimeSpan.FromMilliseconds(100));
> > >                     if (result?.Message != null)
> > >                     {
> > >                         messages.Add(result.Message.Value); // e.g., "Notify followers about question 123"
> > >                     }
> > >                 }
> > > 
> > >                 // Batch send notifications
> > >                 foreach (var message in messages)
> > >                 {
> > >                     await _notificationService.SendNotificationAsync(message);
> > >                 }
> > >             }
> > >             finally
> > >             {
> > >                 consumer.Close();
> > >             }
> > >         }
> > > 
> > >         // Process analytics
> > >         private async Task ProcessAnalyticsAsync(CancellationToken stoppingToken)
> > >         {
> > >             var consumerConfig = new ConsumerConfig
> > >             {
> > >                 BootstrapServers = _kafkaConfig.BootstrapServers,
> > >                 GroupId = _kafkaConfig.GroupId + "-analytics",
> > >                 AutoOffsetReset = AutoOffsetReset.Earliest
> > >             };
> > > 
> > >             using var consumer = new ConsumerBuilder<Ignore, string>(consumerConfig).Build();
> > >             consumer.Subscribe("analytics");
> > > 
> > >             long totalUpvotes = 0;
> > >             var consumeTimeout = TimeSpan.FromSeconds(10);
> > > 
> > >             try
> > >             {
> > >                 var endTime = DateTime.UtcNow + consumeTimeout;
> > >                 while (DateTime.UtcNow < endTime && !stoppingToken.IsCancellationRequested)
> > >                 {
> > >                     var result = consumer.Consume(TimeSpan.FromMilliseconds(100));
> > >                     if (result?.Message != null)
> > >                     {
> > >                         if (result.Message.Value.Contains("upvote"))
> > >                         {
> > >                             totalUpvotes++;
> > >                         }
> > >                     }
> > >                 }
> > > 
> > >                 // Save analytics
> > >                 await _analyticsStore.SaveAnalyticsAsync("total_upvotes", totalUpvotes);
> > >             }
> > >             finally
> > >             {
> > >                 consumer.Close();
> > >             }
> > >         }
> > > 
> > >         // Process topic highlights
> > >         private async Task ProcessTopicHighlightsAsync(CancellationToken stoppingToken)
> > >         {
> > >             var consumerConfig = new ConsumerConfig
> > >             {
> > >                 BootstrapServers = _kafkaConfig.BootstrapServers,
> > >                 GroupId = _kafkaConfig.GroupId + "-topics",
> > >                 AutoOffsetReset = AutoOffsetReset.Earliest
> > >             };
> > > 
> > >             using var consumer = new ConsumerBuilder<Ignore, string>(consumerConfig).Build();
> > >             consumer.Subscribe("topics");
> > > 
> > >             var topicCounts = new Dictionary<string, long>();
> > >             var consumeTimeout = TimeSpan.FromSeconds(10);
> > > 
> > >             try
> > >             {
> > >                 var endTime = DateTime.UtcNow + consumeTimeout;
> > >                 while (DateTime.UtcNow < endTime && !stoppingToken.IsCancellationRequested)
> > >                 {
> > >                     var result = consumer.Consume(TimeSpan.FromMilliseconds(100));
> > >                     if (result?.Message != null)
> > >                     {
> > >                         var topic = ExtractTopic(result.Message.Value); // e.g., "system design"
> > >                         topicCounts[topic] = topicCounts.GetValueOrDefault(topic, 0) + 1;
> > >                     }
> > >                 }
> > > 
> > >                 // Update Redis with trending topics
> > >                 var db = _redis.GetDatabase();
> > >                 foreach (var (topic, count) in topicCounts)
> > >                 {
> > >                     await db.StringSetAsync($"topic:{topic}", count);
> > >                     Console.WriteLine($"Updated topic highlight: {topic} with {count} interactions");
> > >                 }
> > >             }
> > >             finally
> > >             {
> > >                 consumer.Close();
> > >             }
> > >         }
> > > 
> > >         private string ExtractQuestionId(string message)
> > >         {
> > >             // Simulate parsing message for questionId
> > >             return message.Contains("questionId") ? message.Split("questionId\": \"")[1].Split("\"")[0] : "unknown";
> > >         }
> > > 
> > >         private string ExtractTopic(string message)
> > >         {
> > >             // Simulate parsing message for topic
> > >             return message.Contains("system design") ? "system design" : "unknown";
> > >         }
> > >     }
> > > 
> > >     public class Program
> > >     {
> > >         public static void Main(string[] args)
> > >         {
> > >             CreateHostBuilder(args).Build().Run();
> > >         }
> > > 
> > >         public static IHostBuilder CreateHostBuilder(string[] args) =>
> > >             Host.CreateDefaultBuilder(args)
> > >                 .ConfigureServices((hostContext, services) =>
> > >                 {
> > >                     // Register dependencies
> > >                     services.AddSingleton<IConnectionMultiplexer>(ConnectionMultiplexer.Connect("localhost:6379"));
> > >                     services.AddSingleton<INotificationService, NotificationService>();
> > >                     services.AddSingleton<IAnalyticsStore, AnalyticsStore>();
> > >                     services.AddHostedService<CronJobService>();
> > >                 });
> > >     }
> > > }
> > > ```
> > 
> > ### **6. Feature Extraction**
> > 
> > - **Description**: A preprocessing component for ML.
> >     Our updated design reduces the request load on service hosts by separating not-so-urgent tasks from the regular API calls. For this purpose, we use Kafka, which can disseminate jobs among various queues for tasks such as the view counter (see Sharded Counters), notification system, analytics, and highlight topics to the user. Each of these jobs is executed through cron jobs.
> > - **Role**: Extracts features (e.g., keywords, user engagement) from questions, answers, and views.
> > - **Details**: Processes Kafka streams, stores features in MyRocks or partitioned database, and forwards to the ML engine.
> > - **Interaction**: Consumes Kafka topics, writes to databases, and sends features to the ML engine.
> > 
> > ### **7. Memcached**
> > 
> > - **Description**: A distributed in-memory cache.
> > - **Role**: Caches frequently accessed data from MyRocks (e.g., questions, answers).
> > - **Details**: Optimized for high-speed reads (~100,000 operations/second), reducing database load.
> > - **Interaction**: Service hosts query Memcached for cached data before hitting MyRocks.
> > 
> > ### **8. ML Engine**
> > 
> > - **Description**: A machine learning service for recommendations and rankings.
> > - **Role**: Ranks answers and generates personalized feeds using extracted features.
> > - **Details**: Processes features from feature extraction, outputs rankings/feeds, and stores results in Redis.
> > - **Interaction**: Receives features, computes recommendations, and updates Redis.
> > 
> > ### **9. MyRocks Database**
> > 
> > - **Description**: A RocksDB-based storage engine integrated with MySQL.
> > - **Role**: Stores critical data (e.g., questions, answers, comments, upvotes) with high performance.
> > - **Details**:
> >     - **Data**: 300M questions/day, 600M answers/day, 1.5B comments/day, 3B upvotes/day.
> >     - **Consistency**: Provides strong consistency for critical data via ACID compliance.
> >     - **Partitioned**: Sharded by key (e.g., question ID) to handle 27,778 writes/second peak.
> >     - **Storage**: 30 GB/day text, searchable for 30 days (900 GB), archival for 1 year (10.95 TB).
> > - **Interaction**: Service hosts write/read critical data; Memcached caches frequent queries.
> > 
> > ### **10. Partitioned Database**
> > 
> > - **Description**: A distributed database (likely HBase or a similar NoSQL store).
> > - **Role**: Stores non-critical data like views, ranking scores, and extracted features.
> > - **Details**:
> >     - **Data**: 6B views/day, ranking scores, ML features.
> >     - **Throughput**: High read/write bandwidth for big data processing.
> >     - **Consistency**: Eventual consistency for non-critical data.
> > - **Interaction**: Feature extraction writes features; ML engine reads for recommendations.
> > 
> > ### **11. Blob Storage**
> > 
> > - **Description**: Object storage for unstructured data.
> > - **Role**: Stores images (11.25 GB/day) and videos (75 GB/day).
> > - **Details**: 116.25 GB/day, searchable for 30 days (3.5 TB), archival for 1 year (42.4 TB).
> > - **Interaction**: Service hosts upload media; CDN serves it to clients.
> > 
> > ### **12. Zookeeper**
> > 
> > - **Description**: A coordination service for distributed systems.
> > - **Role**: Manages configuration, synchronization, and leader election for Kafka and databases.
> > - **Details**: Ensures consistency across Kafka topics and database partitions.
> > - **Interaction**: Coordinates Kafka, MyRocks, and partitioned database operations.
> > 
> > ### **13. Redis Server**
> > 
> > - **Description**: An in-memory data store with atomic operations.
> > - **Role**: Stores view counters, recommendation feeds, and cached search results.
> > - **Details**: Handles 6B views/day with atomic increments (e.g., INCR), ~1 TB cache.
> > - **Interaction**: Service hosts update view counts, fetch feeds; ML engine stores recommendations.
> > 
> > ---
> 
> > [!note]+ ServiceHost implementation
> > ```c#
> > public interface IBlobStorage
> > {
> >     Task<string> UploadMediaAsync(string mediaId, byte[] mediaData);
> > }
> > 
> > public interface IKafkaProducer
> > {
> >     Task PublishEventAsync(string topic, string message);
> > }
> > 
> > // Simulated implementations
> > public class MyRocksDatabase : IMyRocksDatabase
> > {
> >     public async Task SaveQuestionAsync(string questionId, string text)
> >     {
> >         // Simulate database write (1-2 ms)
> >         await Task.Delay(1);
> >         Console.WriteLine($"Saved question {questionId} to MyRocks: {text}");
> >     }
> > }
> > 
> > public class BlobStorage : IBlobStorage
> > {
> >     public async Task<string> UploadMediaAsync(string mediaId, byte[] mediaData)
> >     {
> >         // Simulate blob storage upload
> >         await Task.Delay(2);
> >         string url = $"https://blob.storage/{mediaId}";
> >         Console.WriteLine($"Uploaded media {mediaId} to Blob Storage: {url}");
> >         return url;
> >     }
> > }
> > 
> > public class KafkaProducer : IKafkaProducer
> > {
> >     public async Task PublishEventAsync(string topic, string message)
> >     {
> >         // Simulate Kafka publish
> >         await Task.Delay(1);
> >         Console.WriteLine($"Published to Kafka topic {topic}: {message}");
> >     }
> > }
> > 
> > // Task types for prioritization
> > public enum TaskPriority
> > {
> >     High,
> >     Low
> > }
> > 
> > public class ServiceTask
> > {
> >     public TaskPriority Priority { get; set; }
> >     public string TaskType { get; set; }
> >     public object Data { get; set; }
> > }
> > 
> > // Manager process for task queuing
> > public class TaskManager
> > {
> >     private readonly ConcurrentQueue<ServiceTask> _highPriorityQueue = new ConcurrentQueue<ServiceTask>();
> >     private readonly ConcurrentQueue<ServiceTask> _lowPriorityQueue = new ConcurrentQueue<ServiceTask>();
> > 
> >     public void EnqueueTask(ServiceTask task)
> >     {
> >         if (task.Priority == TaskPriority.High)
> >         {
> >             _highPriorityQueue.Enqueue(task);
> >             Console.WriteLine($"Enqueued high-priority task: {task.TaskType}");
> >         }
> >         else
> >         {
> >             _lowPriorityQueue.Enqueue(task);
> >             Console.WriteLine($"Enqueued low-priority task: {task.TaskType}");
> >         }
> >     }
> > 
> >     public bool TryDequeue(out ServiceTask task)
> >     {
> >         // Prioritize high-priority tasks
> >         if (_highPriorityQueue.TryDequeue(out task))
> >         {
> >             return true;
> >         }
> >         return _lowPriorityQueue.TryDequeue(out task);
> >     }
> > }
> > 
> > // Worker process for task execution
> > public class WorkerService : BackgroundService
> > {
> >     private readonly TaskManager _taskManager;
> >     private readonly IMyRocksDatabase _myRocks;
> >     private readonly IBlobStorage _blobStorage;
> >     private readonly IKafkaProducer _kafkaProducer;
> >     private readonly IConnectionMultiplexer _redis;
> > 
> >     public WorkerService(TaskManager taskManager, IMyRocksDatabase myRocks, IBlobStorage blobStorage, IKafkaProducer kafkaProducer, IConnectionMultiplexer redis)
> >     {
> >         _taskManager = taskManager;
> >         _myRocks = myRocks;
> >         _blobStorage = blobStorage;
> >         _kafkaProducer = kafkaProducer;
> >         _redis = redis;
> >     }
> > 
> >     protected override async Task ExecuteAsync(CancellationToken stoppingToken)
> >     {
> >         while (!stoppingToken.IsCancellationRequested)
> >         {
> >             if (_taskManager.TryDequeue(out var task))
> >             {
> >                 await ProcessTaskAsync(task);
> >             }
> >             await Task.Delay(1, stoppingToken); // Simulate processing delay
> >         }
> >     }
> > 
> >     private async Task ProcessTaskAsync(ServiceTask task)
> >     {
> >         switch (task.TaskType)
> >         {
> >             case "SaveQuestion":
> >                 var questionData = task.Data as dynamic;
> >                 string questionId = questionData.QuestionId;
> >                 string text = questionData.Text;
> >                 byte[] mediaData = questionData.MediaData;
> > 
> >                 // Save to MyRocks
> >                 await _myRocks.SaveQuestionAsync(questionId, text);
> > 
> >                 // Upload media to blob storage
> >                 string mediaUrl = mediaData != null ? await _blobStorage.UploadMediaAsync(questionId, mediaData) : null;
> > 
> >                 // Cache in Redis
> >                 var db = _redis.GetDatabase();
> >                 await db.StringSetAsync($"question:{questionId}", text);
> > 
> >                 // Publish event to Kafka
> >                 await _kafkaProducer.PublishEventAsync("new-questions", $"Question {questionId} posted");
> >                 break;
> > 
> >             case "SendNotification":
> >                 // Low-priority task
> >                 await _kafkaProducer.PublishEventAsync("notifications", task.Data.ToString());
> >                 break;
> >         }
> >     }
> > }
> > 
> > public class Program
> > {
> >     public static void Main(string[] args)
> >     {
> >         CreateHostBuilder(args).Build().Run();
> >     }
> > 
> >     public static IHostBuilder CreateHostBuilder(string[] args) =>
> >         Host.CreateDefaultBuilder(args)
> >             .ConfigureWebHostDefaults(webBuilder =>
> >             {
> >                 webBuilder.UseStartup<Startup>();
> >             });
> > }
> > 
> > public class Startup
> > {
> >     public void ConfigureServices(IServiceCollection services)
> >     {
> >         // Register dependencies
> >         services.AddSingleton<TaskManager>();
> >         services.AddSingleton<IMyRocksDatabase, MyRocksDatabase>();
> >         services.AddSingleton<IBlobStorage, BlobStorage>();
> >         services.AddSingleton<IKafkaProducer, KafkaProducer>();
> > 
> >         // Redis connection
> >         services.AddSingleton<IConnectionMultiplexer>(ConnectionMultiplexer.Connect("localhost:6379"));
> > 
> >         // Background worker
> >         services.AddHostedService<WorkerService>();
> > 
> >         // Add controllers for HTTP endpoints
> >         services.AddControllers();
> >     }
> > 
> >     public void Configure(IApplicationBuilder app, IWebHostEnvironment env)
> >     {
> >         if (env.IsDevelopment())
> >         {
> >             app.UseDeveloperExceptionPage();
> >         }
> > 
> >         app.UseRouting();
> >         app.UseEndpoints(endpoints =>
> >         {
> >             endpoints.MapControllers();
> >         });
> >     }
> > }
> > 
> > // Controller for handling HTTP requests
> > [Route("api/[controller]")]
> > [ApiController]
> > public class QuestionsController : ControllerBase
> > {
> >     private readonly TaskManager _taskManager;
> > 
> >     public QuestionsController(TaskManager taskManager)
> >     {
> >         _taskManager = taskManager;
> >     }
> > 
> >     [HttpPost]
> >     public IActionResult PostQuestion([FromBody] dynamic request)
> >     {
> >         string questionId = Guid.NewGuid().ToString();
> >         string text = request.Text;
> >         byte[] mediaData = request.MediaData != null ? Convert.FromBase64String(request.MediaData.ToString()) : null;
> > 
> >         // Enqueue high-priority task
> >         _taskManager.EnqueueTask(new ServiceTask
> >         {
> >             Priority = TaskPriority.High,
> >             TaskType = "SaveQuestion",
> >             Data = new { QuestionId = questionId, Text = text, MediaData = mediaData }
> >         });
> > 
> >         // Enqueue low-priority notification task
> >         _taskManager.EnqueueTask(new ServiceTask
> >         {
> >             Priority = TaskPriority.Low,
> >             TaskType = "SendNotification",
> >             Data = $"Notify followers about question {questionId}"
> >         });
> > 
> >         // Static page part (simulated)
> >         string staticPagePart = "<html><body><h1>Question Posted</h1>";
> >         string dynamicPagePart = $"<p>{text}</p></body></html>";
> > 
> >         return Ok(staticPagePart + dynamicPagePart);
> >     }
> > }
> > ```

> [!note]+ Workflow
> - **Posting question, answers, comments**: The web servers receive user requests through the load balancer and direct them to the application servers. Meanwhile, the web servers generate part of the web page and let the worker process in the application servers do the rest of the page generation. The questions and answers data is stored in a MySQL database, whereas any videos and images are stored in the blob storage. A similar approach is used to post comments and upvote or downvote answers. Task prioritization is performed by employing different queues for different tasks. We perform prioritization because certain tasks require immediate attention—for example, fetching data from the database for a user request—while others are not so urgent—for example, sending a weekly email digest. The worker processes will perform tasks by fetching from these queues.
> - Notification
> ![](images/quora-01.png)
>     - **Answer ranking system**: Answers to questions can be sorted based on date. Although it is convenient to develop a ranking system on the basis of date (using time stamps), users prefer to see the most appropriate answer at the top. Therefore, Quora uses ML to rank answers. Different features are extracted over time and stored in the HBase for each type of question. These features are forwarded to the ML engine to rank the most useful answer at the top. We cannot use the number of upvotes as the only metric for ranking answers because a good number of answers can be jokes—and such answers also get a lot of upvotes. It is good to implement the ranking system offline because good answers get upvotes and views over time. Also, the offline mode poses a lesser burden on the infrastructure. Implementing the ranking system offline and the need for special ML hardware makes it suitable to use some public cloud elastic services.
>     - **Recommendation system**: The recommendation system is responsible for several features. For example, we might need to develop a user feed, find related questions and ads, recommend questions to potential respondents, and even highlight duplicate content and content in violation of the service’s terms of use. Unlike the answer ranking system, the recommendation system must provide both online and offline services. This system receives requests from the application server and forwards selected features to the ML engine.
>     - **Search feature**: Over time, as questions and answers are fed to the Quora system, it is possible to build an index in the HBase. User search queries are matched against the index, and related content is suggested to the user. Frequently accessed indexes can be served from cache for low latency. The index can be constructed from questions, answers, topics labels, and usernames. Tokenization of the search index returns the same results for reordered words also (see [Scaling Search and Indexing](https://www.educative.io/courses/grokking-modern-system-design-interview-for-engineers-managers/scaling-search-and-indexing) in **Distributed Search** chapter for more details).
> 

> [!note]+ API Design
> > [!note]+ Post question
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `user_id` | This is the unique identification of the user that posts the question. |
> > | `question` | This is the text of the question posed by the user. |
> > | `description` | This is the description of a question. This is an optional field. |
> > | `topic_label` | This represents a list of domains to which the user’s question is related. |
> > | `video` | This is a video file embedded in a user question. |
> > | `image` | This is an image that is a part of a user question. |
> > 
> > 
> 
> > [!note]+ Answer
> > `(user_id, question_id, answer_text, video, image)`
> 
> > [!note]+ Upvote
> > `upvote(user_id, question_id, answer_id)`
> 
> > [!note]+ Reply answer
> 
> 
> > [!note]+ Search
> 
> 

> [!note]+ Technology usage
> Features like comments, upvotes, and downvotes require frequent page updates from the client side. **Polling** is a technique where the client (browser) frequently requests the server for new updates. The server may or may not have any updates but still responds to the client. Therefore, the server may get uselessly overburdened. To resolve this issue, Quora uses a technique called **long polling**, where if a client requests for an update, the server may not respond for as long as 60 seconds if there are no updates. However, if there is an update, the server will reply immediately and allow the client to make new requests.
> 
> ![](images/quora-03.png)
> 
> ![](images/quora-04.png)
> 
> ![](images/quora-02.png)
> 
> > [!note]+ What is the main advantage of using long polling instead of polling?
> > Long polling transfers the control to the server side instead of the client, which has no information about the updates in content. If the server is in control, it can reply as soon as there is fresh content. As a result, it reduces the request load on itself. However, long polling is a resource-intensive solution because it keeps the connection persistent or alive for a longer period of time.
> > 
> > WebSockets are another low-latency solution with low overhead. However, WebSockets might be an overkill for the features offered by Quora.
> > 
> > `Websocket and long polling??`
> > 

> [!note]+ Fulfilling requirements
> **Consistency:** Due to the variety of functionalities offered by Quora, different consistency schemes may be selected for different types of data. For example, certain critical data like questions and answers should be stored synchronously. In this case, performance can take a hit because users don’t expect instantaneous responses to their questions. It means that a user may get a reply in five minutes, one hour, one day, or no response at all, depending on the user’s question and the availability of would-be respondents.
> 
> Other data like view counts may not necessarily be stored synchronously because it is not a goal of the Quora service to ensure that all users see the same number of views as soon as the question is posted. For such cases, eventual consistency is favored for improved performance.
> 
> **Availability:** Some of the main ideas to improve availability include isolation between different components, keeping redundant instances, using CDN, using configuration services like ZooKeeper, and load balancers to hide failures from users.
> 
> | **Requirements** | **Techniques** |
> | --- | --- |
> | Scalability | • Based on AWS, which supports automatic scaling.<br>• Uses the same servers to reduce complexity in horizontal scalability<br>• sharding of MySQL database.<br>• Employs various data stores for different purposes.<br>• Asynq can enable developers to code quickly by batching cache requests,<br>• separate compute, and feature extraction modules. Therefore, a generic feature extraction facility allows scalability of different recommendation systems. |
> | Consistency | • Uses MySQL and synchronous replication within a data center for critical data.<br>• Offers eventual consistency for non-critical data like the view counter. |
> | Availability | • Use of different data stores prevents failure of multiple services at once by<br>• using database sharding and replicas.<br>• Uses CDN as a backup to serve static/dynamic data in case of failures.<br>• ZooKeeper enables service hosts to get updates about MySQL shards.<br>• Load balancers hide server failures from end users.<br>• AWS supports an availability above 99 percent.<br>• Thrift isolates services and therefore failures. |
> | Performance | • MyRocks has a much lower P99 latency.<br>• Uses the right programming language to deliver tasks quickly, such as C++ for the routing library.<br>• Uses `Multiget()`  to retrieve multiple entries from Memcached at once.<br>• Eliminates network round trip time with Asynq.<br>• Kafka improves the performance of service hosts.<br>• Sharding improves QPS of MySQL.<br>• Custom, in-memory caching system reduces the latency of frequently accessed data. |
> 
> ## 