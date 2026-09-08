---
---
# distributed-logging
> [!note]+ Definition
> A **log file** records details of events occurring in a software application. The details may consist of microservices, transactions, service actions, or anything helpful to debug the flow of an event in the system. Logging is crucial to monitor the application’s flow
> 
> Logging is an I/O-intensive operation that is time-consuming and slow. It is essential to handle it carefully and not affect the critical path of other services’ execution.
> 
> For applications like banking and financial apps, the logs must be very secure so hackers cannot steal the data. The common practice is to encrypt the data and log. In this way, no one can decrypt the encrypted information using the data from logs.
> 
> Logs also have an expiration date. We can delete regular logs after a few days or months. Compliance logs are usually stored for up to three to five years. It depends on the requirements of the application.
> 
> Log analysis helps us with the following scenarios:
> 
> - To troubleshoot applications, nodes, or network issues.
> - To adhere to internal security policies, external regulations, and compliance.
> - To recognize and respond to data breaches and other security problems.
> - To comprehend users’ actions for input to a recommender system.

> [!note]+ Introduction
> > [!note]+ Restrain the log size
> > The number of logs increases over time. At a time, perhaps hundreds of concurrent messages need to be logged. But the question is, are they all important enough to be logged? To solve this, logs have to be structured. We need to decide what to log into the system on the application or logging level.
> > 
> > > [!note]+ Use sampling
> > > Instead of logging all the information, we can use a sampler service that only logs a smaller set of messages from a larger chunk. This way, we can decide on the most important messages to be logged.
> > > 
> > > We can also categorize the types of messages and apply a filter that identifies the important messages and only logs them to the system.
> > > 
> > > > [!note]+ What is a scenario where the sampling approach will not work?
> > > > Let’s consider an application that processes a financial ATM transaction. It runs various services like fraud detection, expiration time checking, card validation, and many more. If we start to miss out logging of any service, we cannot identify an end-to-end flow that affects the debugging in case an error occurs. Using sampling, in this case, is not ideal and results in the loss of useful data.
> > 
> > > [!note]+ Use categorization / level
> > 

> [!note]+ Requirements
> > [!note]+ Functional
> > - **Writing logs**: The services of the distributed system must be able to write into the logging system.
> > - **Searchable logs**: It should be effortless for a system to find logs. Similarly, the application’s flow from end-to-end should also be effortless.
> > - **Storing logging**: The logs should reside in distributed storage for easy access.
> > - **Centralized logging visualizer**: The system should provide a unified view of globally separated services.
> 
> > [!note]+ Non-functional
> > - **Low latency**: Logging is an I/O-intensive operation that is often much slower than CPU operations. We need to design the system so that logging is not on an application’s critical path.
> > - **Scalability and Throughput:** We want our logging system to be scalable. It should be able to handle the increasing amounts of logs over time and a growing number of concurrent users.
> > - **Availability:** The logging system should be highly available to log the data.

> [!note]+ Estimation
> How many logs per second will the system handle? (e.g., 1 million logs/second)
> 
> What’s the average log size? (e.g., 1 KB per log)
> 
> Total daily log volume? (e.g., 1 million logs/second × 86,400 seconds = ~86 billion logs/day, ~86 TB/day at 1 KB/log)
> 
> How long do logs need to be retained? (e.g., 7 days for indexing, 30 days for archival)
> 
> What’s the acceptable latency for log ingestion? (e.g., <1 second)
> 
> How quickly must logs be searchable? (e.g., within 5 seconds)

> [!note]+ Design
> > [!note]+ Building block
> > The design of a distributed logging system will utilize the following building blocks:
> > 
> > - [**Pub-sub system**](https://www.educative.io/courses/grokking-the-system-design-interview/system-design-the-pub-sub-abstraction): We’ll use a pub-sub- system to handle the huge size of logs.
> > - [**Distributed search**](https://www.educative.io/courses/grokking-the-system-design-interview/system-design-the-distributed-search): We’ll use distributed search to query the logs efficiently.
> 
> - **Log accumulator**: An agent that collects logs from each node and dumps them into storage. So, if we want to know about a particular event, we don’t need to visit each node, and we can fetch them from our storage.
> - **Storage**: The logs need to be stored somewhere after accumulation. We’ll choose blob storage to save our logs.
> - **Log indexer**: The growing number of log files affects the searching ability. The log indexer will use the distributed search to search efficiently.
> - **Visualizer**: The visualizer is used to provide a unified view of all the logs
> - **Filterer**: It identifies the application and stores the  logs in the blob storage reserved for that application since we do not  want to mix logs of two different applications.
> - **Error aggregator**: It is critical to identify an error as quickly as possible. We use a service that picks up the error messages from the pub-sub system and informs the respective client. It saves us the trouble of searching the logs.
> 
> We use the pub-sub system to cater to our scalability issue. Now, each server has its log accumulator (or multiple accumulators) push the data to pub-sub. The pub-sub system is capable of managing a huge amount of logs.
> 
> ![](images/distributed-logging-01.png)
> 
> > [!note]+ Components and their roles
> > ### **1. Clients**
> > 
> > - **Role**: These are the sources of logs, such as applications, servers, or devices (e.g., web servers, mobile apps, IoT devices).
> > - **Interaction**: Clients generate logs (e.g., info, debug, error logs) and send them to the logging system.
> > - **Design Considerations**:
> >     - Logs are typically sent over HTTP/HTTPS, TCP, or UDP to a load balancer.
> >     - Clients may use a lightweight logging library (e.g., Fluentd, Logstash agents) to format and transmit logs.
> >     - Logs should include metadata like timestamps, log levels, source IDs, and application context.
> > 
> > ### **2. Load Balancer**
> > 
> > - **Role**: Distributes incoming log messages across multiple log accumulator servers to ensure scalability and avoid bottlenecks.
> > - **Interaction**: Receives logs from clients and routes them to one of the available log accumulators.
> > - **Design Considerations**:
> >     - Use a load balancing algorithm like round-robin, least connections, or hash-based routing (e.g., based on client ID for consistency).
> >     - Must handle high throughput since logs can arrive at a massive scale (e.g., millions of logs per second).
> >     - Should support failover to handle server failures.
> >     - Technologies: HAProxy, Nginx, or cloud-based load balancers like AWS Elastic Load Balancer (ELB).
> > 
> > ### **3. Log Accumulator (Server Cluster)**
> > 
> > - **Role**: Collects logs from clients, performs initial processing, and forwards them to the pub-sub system.
> > - **Interaction**: Receives logs from the load balancer, buffers them, and publishes them to the pub-sub system.
> > - **Design Considerations**:
> >     - **Scalability**: Deploy multiple log accumulator servers to handle load. Use auto-scaling to add/remove servers based on traffic.
> >     - **Buffering**: Logs are temporarily stored in memory or disk to handle bursts of traffic.
> >     - **Preprocessing**: Basic validation and formatting (e.g., adding timestamps, normalizing log formats).
> >     - **Fault Tolerance**: Accumulators should be stateless to allow easy scaling and failover.
> >     - **Technologies**: Custom servers using languages like Go (for performance), or tools like Fluentd/Fluent Bit for log collection.
> > 
> > ### **4. Pub-Sub System**
> > 
> > - **Role**: Acts as a messaging layer to decouple log accumulators from downstream components (e.g., filters, aggregators).
> > - **Interaction**: Log accumulators publish logs to the pub-sub system, which then distributes them to subscribers (e.g., filters, error aggregators).
> > - **Design Considerations**:
> >     - **Asynchronous Processing**: Ensures that log accumulators are not blocked by slow downstream components.
> >     - **Scalability**: Must handle high message throughput and support multiple topics (e.g., one for raw logs, one for errors).
> >     - **Durability**: Messages should be persisted to avoid data loss if subscribers are temporarily down.
> >     - **Technologies**: Apache Kafka, RabbitMQ, or cloud-based solutions like AWS Kinesis or Google Pub/Sub.
> >     - **Partitioning**: Logs can be partitioned by log type, client ID, or timestamp to optimize processing.
> > 
> > ### **5. Filter**
> > 
> > - **Role**: Processes logs to extract relevant information, transform them, or route them to appropriate storage or aggregators.
> > - **Interaction**: Subscribes to the pub-sub system, processes logs, and forwards them to the blob store or aggregators.
> > - **Design Considerations**:
> >     - **Transformation**: Parse unstructured logs into structured formats (e.g., JSON), enrich logs with metadata, or filter out irrelevant logs.
> >     - **Routing**: Send logs to different destinations based on rules (e.g., error logs to error aggregator, all logs to blob store).
> >     - **Scalability**: Deploy multiple filter instances to handle load, with each instance processing a subset of logs (e.g., based on Kafka partitions).
> >     - **Technologies**: Custom processing pipelines using Apache Spark, Flink, or simple scripts in Python/Go.
> > 
> > ### **6. Blob Store**
> > 
> > - **Role**: Provides long-term storage for raw logs, enabling archival and retrieval.
> > - **Interaction**: Receives processed logs from the filter and stores them for future access.
> > - **Design Considerations**:
> >     - **Cost-Effective Storage**: Use cheap, scalable storage like AWS S3, Google Cloud Storage, or Hadoop HDFS.
> >     - **Partitioning**: Store logs by date, client, or application to optimize retrieval.
> >     - **Retention Policy**: Define how long logs are kept (e.g., 30 days, 1 year) to manage storage costs.
> >     - **Compression**: Compress logs to save space (e.g., using gzip).
> >     - **Access**: Logs in blob store are typically accessed infrequently, often for audits or historical analysis.
> > 
> > ### **7. Error Aggregator**
> > 
> > - **Role**: Analyzes logs to detect and aggregate errors for alerting and monitoring.
> > - **Interaction**: Subscribes to the pub-sub system, processes error logs, and forwards critical issues to the alert aggregator.
> > - **Design Considerations**:
> >     - **Error Detection**: Identify error logs based on log levels (e.g., ERROR, FATAL) or patterns (e.g., stack traces).
> >     - **Aggregation**: Group similar errors to reduce noise (e.g., count occurrences of the same error within a time window).
> >     - **Performance**: Must process logs in real-time to ensure timely error detection.
> >     - **Technologies**: Stream processing frameworks like Apache Flink or custom scripts with in-memory storage (e.g., Redis for counting).
> > 
> > ### **8. Alert Aggregator**
> > 
> > - **Role**: Generates alerts based on aggregated errors or predefined thresholds.
> > - **Interaction**: Receives error aggregates from the error aggregator and triggers alerts (e.g., emails, Slack notifications).
> > - **Design Considerations**:
> >     - **Thresholds**: Trigger alerts when error rates exceed a threshold (e.g., 100 errors/minute).
> >     - **Deduplication**: Avoid sending duplicate alerts for the same issue.
> >     - **Integration**: Integrate with notification systems like PagerDuty, Slack, or email.
> >     - **Technologies**: Custom alerting logic or tools like Prometheus with Alertmanager.
> > 
> > ### **9. Log Indexer**
> > 
> > - **Role**: Indexes logs for fast search and retrieval, enabling efficient querying.
> > - **Interaction**: Subscribes to the pub-sub system, indexes logs, and makes them searchable for the visualizer.
> > - **Design Considerations**:
> >     - **Indexing**: Create indices on fields like timestamp, log level, client ID, or keywords for fast querying.
> >     - **Scalability**: Use a distributed search engine to handle large volumes of logs.
> >     - **Technologies**: Elasticsearch, OpenSearch, or Solr.
> >     - **Retention**: Index only recent logs (e.g., last 7 days) to manage storage, with older logs in blob store.
> > 
> > ### **10. Visualizer**
> > 
> > - **Role**: Provides a user interface to search, visualize, and analyze logs.
> > - **Interaction**: Queries the log indexer to retrieve logs and displays them in dashboards or graphs.
> > - **Design Considerations**:
> >     - **Search**: Allow users to search logs by keywords, time ranges, or metadata.
> >     - **Dashboards**: Display metrics like error rates, log volume, or trends over time.
> >     - **Technologies**: Kibana (with Elasticsearch), Grafana, or custom web applications.
> > 
> > ### **11. Expiry Checker**
> > 
> > - **Role**: Manages log retention by deleting expired logs from storage.
> > - **Interaction**: Periodically checks the blob store and log indexer, removing logs older than the retention period.
> > - **Design Considerations**:
> >     - **Scheduling**: Run as a cron job or scheduled task.
> >     - **Retention Policy**: Enforce policies (e.g., delete logs older than 30 days).
> >     - **Technologies**: Custom scripts or cloud-native solutions like AWS Lifecycle Policies for S3.
> 
> > [!note]+ Design Considerations
> > ### **Scalability**
> > 
> > - **Horizontal Scaling**: Add more instances of log accumulators, filters, and indexers to handle increased load.
> > - **Partitioning**: Use the pub-sub system to partition logs by client, application, or time to distribute processing.
> > - **Load Balancing**: Ensure the load balancer can scale to handle millions of log messages per second.
> > 
> > ### **Fault Tolerance**
> > 
> > - **Replication**: Replicate data in the pub-sub system (e.g., Kafka topics with replication factor > 1) to avoid data loss.
> > - **Stateless Components**: Design log accumulators and filters to be stateless, so they can be restarted or replaced without losing data.
> > - **Retries**: Implement retry mechanisms for failed log transmissions (e.g., clients retry sending logs if the load balancer is down).
> > 
> > ### **Performance**
> > 
> > - **Batching**: Accumulators and filters should batch logs to reduce network overhead.
> > - **Asynchronous Processing**: Use the pub-sub system to decouple components and process logs asynchronously.
> > - **Indexing Optimization**: Index only necessary fields in the log indexer to reduce storage and improve query performance.
> > 
> > ### **Monitoring and Debugging**
> > 
> > - **System Logs**: The logging system should log its own operations (e.g., accumulator errors, filter latency) for debugging.
> > - **Metrics**: Collect metrics like log ingestion rate, error rates, and processing latency, and visualize them in the visualizer.
> > - **Alerts**: Set up alerts for system failures (e.g., pub-sub system down, indexer out of storage).
> > 
> > ### **Security**
> > 
> > - **Encryption**: Encrypt logs in transit (e.g., TLS between clients and load balancer) and at rest (e.g., in blob store).
> > - **Access Control**: Restrict access to the visualizer and blob store using role-based access control (RBAC).
> > - **Log Sanitization**: Ensure sensitive data (e.g., passwords, PII) is redacted before storage.
> 
> > [!note]+ Data flow
> > client generates an error log: ERROR: Database connection failed.The log is sent to the load balancer, which routes it to a log accumulator.The log accumulator validates the log, adds a timestamp, and publishes it to the pub-sub system.The filter subscribes to the pub-sub system, parses the log, and sends it to both the blob store (for archival) and the error aggregator.The error aggregator detects the error, increments a counter, and forwards it to the alert aggregator.The alert aggregator triggers an alert if the error rate exceeds a threshold.The log indexer indexes the log, making it searchable.A user queries the visualizer for “database errors” and sees the log in a dashboard.The expiry checker later deletes the log from the blob store after 30 days.
> > 
> > - client generates an error log: ERROR: Database connection failed.
> > - The log is sent to the load balancer, which routes it to a log accumulator.
> > - The log accumulator validates the log, adds a timestamp, and publishes it to the pub-sub system.
> > - The filter subscribes to the pub-sub system, parses the log, and sends it to both the blob store (for archival) and the error aggregator.
> > - The error aggregator detects the error, increments a counter, and forwards it to the alert aggregator.
> > - The alert aggregator triggers an alert if the error rate exceeds a threshold.
> > - The log indexer indexes the log, making it searchable.
> > - A user queries the visualizer for “database errors” and sees the log in a dashboard.
> > - The expiry checker later deletes the log from the blob store after 30 days.
> 
> > [!note]+ Potential Performance Impacts
> > 
> > 1. **Network Latency**:
> > 
> >     ◦ HTTP requests to App Insights (or any distributed system) involve network communication, which introduces latency.
> >     ◦ If the App Insights endpoint (e.g., dc.services.visualstudio.com) is far from the application’s region, latency can increase (e.g., 50-200 ms per request).
> >     ◦ Frequent log calls amplify this latency, especially for high-throughput applications.
> > 2. **Synchronous Logging**:
> > 
> >     ◦ If logs are sent synchronously (i.e., the application waits for the HTTP request to complete), each log operation blocks the application’s thread.
> >     ◦ Example: A web API handling 1,000 requests/second, with each request logging 5 messages synchronously at 100 ms per HTTP call, adds 500 ms of latency per request—unacceptable for most applications.
> > 3. **Resource Contention**:
> > 
> >     ◦ HTTP requests consume CPU, memory, and network bandwidth on the application’s host.
> >     ◦ In high-traffic scenarios, this can lead to contention, slowing down the application’s core functionality (e.g., processing user requests).
> > 4. **Backpressure from the Distributed System**:
> > 
> >     ◦ If App Insights or the load balancer is slow or overwhelmed (e.g., during traffic spikes), the application may experience delays or timeouts.
> >     ◦ This can lead to queuing of log messages in memory, increasing memory usage and potentially causing out-of-memory errors.
> > 5. **Volume of Logs**:
> > 
> >     ◦ High log volumes (e.g., verbose debugging logs) increase the number of HTTP requests, amplifying the above issues.
> >     ◦ Example: Logging 10,000 messages/second with a 100 ms latency per request could add a cumulative 1,000 seconds (16 minutes) of delay per second if done synchronously.
> 
> > [!note]+ Strategy for Sending Logs
> > ### **1. Asynchronous Sending**
> > 
> > - Logs are sent asynchronously to avoid blocking the application’s main thread.
> > - When a log is captured (e.g., via ILogger or TelemetryClient), it’s queued in memory and sent in the background by a separate thread.
> > - This ensures that logging doesn’t slow down the application’s core functionality (e.g., processing HTTP requests).
> > 
> > ### **2. Batching**
> > 
> > - Logs are batched to reduce the number of HTTP requests.
> > - The SDK buffers telemetry items (including logs) in memory and sends them in batches:
> >     - **Default Batch Size**: Up to 500 items or 64 KB of data (whichever comes first).
> >     - **Default Interval**: Batches are sent every 30 seconds (configurable via MaxTelemetryBufferDelay).
> > - Example: If your app logs 1,000 messages in 30 seconds, the SDK sends 2 HTTP requests (500 items each), not 1,000 individual requests.
> > 
> > ### **3. In-Memory Buffering**
> > 
> > - Logs are stored in an in-memory queue (via InMemoryChannel) before transmission.
> > - This buffering prevents the application from being directly affected by network latency or transient failures.
> > - If the queue fills up (e.g., due to network issues), older logs may be dropped to avoid memory exhaustion, but this is rare in typical scenarios.
> > 
> > ### **4. Compression**
> > 
> > - Telemetry data, including logs, is compressed using gzip before being sent over HTTPS.
> > - This reduces network bandwidth usage and speeds up transmission.
> > 
> > ### **5. Retry Mechanism**
> > 
> > - The SDK includes a built-in retry mechanism for transient failures (e.g., network errors, App Insights throttling).
> > - If a transmission fails, the SDK retries sending the batch with exponential backoff (e.g., waits 1 second, then 2 seconds, etc., up to a few retries).
> > - Persistent failures may result in dropped telemetry, but the SDK prioritizes application stability over log delivery.
> > 
> > ### **6. Sampling (Optional, Configurable)**
> > 
> > - By default, sampling is disabled, but App Insights supports adaptive sampling to reduce log volume if needed.
> > - Sampling can be enabled to send only a percentage of logs (e.g., 10%), which reduces the number of HTTP requests and ingestion costs.
> > 
> > ### **Performance Impact**
> > 
> > - **Minimal Impact**: The default strategy (asynchronous, batched, compressed, retry-enabled) ensures that logging has a negligible impact on application performance.
> > - **Latency**: Log calls are non-blocking, typically taking <1 ms to queue the log in memory.
> > - **Network**: Batching reduces HTTP requests (e.g., 1 request every 30 seconds instead of 1 per log).
> > - **Resource Usage**: CPU and memory usage are low due to compression and background processing.
> 

> [!note]+ API design
> > [!note]+ write(unique_ID, message_to_be_logged)
> > | **Parameter** | **Description** |
> > | --- | --- |
> > | `unique_ID` | It is a numeric ID containing `application-id`, `service-id,` and a time stamp. |
> > | `message_to_be_logged` | It is the log message stored against a unique key. |
> 
> > [!note]+ searching(keyword)
> 

> [!note]+ Logging at various level
> > [!note]+ In a server
> > Each service will push its data to the **log accumulator** service. It is responsible for these actions:
> > 
> > - Receiving the logs.
> > - Storing the logs locally.
> > - Pushing the logs to a [pub-sub system](https://www.educative.io/collection/page/10370001/4941429335392256/4996814243889152).
> > 
> > ![](images/distributed-logging-02.png)
> > 
> 
> > [!note]+ At data center
> > ![](images/distributed-logging-03.png)
> > 

> [!note]+ Point to consider while logging
> > [!note]+ What are some security concerns to consider when designing a distributed logging system? How would you mitigate them?
> > **Sensitive data**: It’s important to avoid logging personally identifiable information (PII) or other sensitive data directly. If logging such information is unavoidable, you should mask or encrypt sensitive fields to protect the data from unauthorized access. 
> >     Avoid logging personally identifiable information (PII), such as names, addresses, emails, and so on.
> > Avoid logging sensitive information like credit card numbers, passwords, and so on.
> > Avoid excessive information. Logging all information is unnecessary. It only takes up more space and affects performance. Logging, being an I/O-heavy operation, has its performance penalties.
> > 
> > 
> > **Access control:** Implementing strong authentication and authorization mechanisms is essential to restrict access to log data. Only authorized personnel should have the ability to view or modify logs to prevent potential security breaches.
> > **System hardening:** The logging system itself should be secured against unauthorized access. This includes ensuring that the system is up to date with the latest security patches and configured to minimize vulnerabilities.
> > **Secure storage & transmission**: Logs should be encrypted both at rest and in transit. This helps to ensure that even if the data is intercepted, it cannot be read without the appropriate decryption keys.
> > **Auditing**: Regular audits of the logging system can help identify any anomalies or potential security breaches. This allows for timely intervention to mitigate any identified risks.
> 
> > [!note]+ What are the challenges in using traditional logging in a distributed system?
> > The main challenges when using traditional logging in a distributed system include:
> > 
> > - Difficulty in tracing logs across multiple services and nodes.
> > - Huge volume of logs generated, making it hard to manage.
> > - Ensuring security and privacy of sensitive data in logs.
> > - Ensuring logs are available and searchable across globally distributed systems.
> 
> > [!note]+ We learned earlier that a simple user-level API call to a large service might involve hundreds of internal microservices and thousands of nodes. How can we stitch together logs end-to-end for one request with causality intact?
> > Most complex services use a front-end server to handle an end user’s request. On reception of a request, the front-end server can get a unique identifier using a sequencer. This unique identifier will be appended to all the fanned-out services. Each log message generated anywhere in the system also emits the unique identifier.
> > Later, we can filter the log (or preprocess it) based on the unique identifiers. At this step, we are able to collect all the logs across microservices against a unique request. In the Sequencer building block, we discussed that we can get unique identifiers that maintain happens-before causality. Such an identifier has the property that if ID 1 is less than ID 2, then ID 1 represents a time that occurred before ID 2. Now, each log item can use a time- stamp, and we can sort log entries for a specific request in ascending order.
> > Correctly ordering the log in a chronological (or causal) order simplifies log analyses.