---
---
# uber
> [!note]+ Functional requirements
> - **Update driver location**: The driver is a moving entity, so the driver’s location should be automatically updated at regular intervals.
> - **Find nearby drivers**: The system should find and show the nearby available drivers to the rider.
> - **Request a ride**: A rider should be able to request a ride, after which the nearest driver should be notified about the rider’s requests.
> - **Manage payments:** At the start of the trip, the system must initiate the payment process and manage the payments.
> - **Show driver estimated time of arrival (ETA):** The rider should be able to see the estimated time of arrival of the driver.
> - **Confirm pickup:** Drivers should be able to confirm that they have picked up the rider.
> - **Show trip updates**: Once a driver and a rider accept a ride, they should be able to constantly see trip updates like ETA and current location until the trip finishes.
> - **End the trip:** The driver marks the journey complete upon reaching the destination, and they then become available for the next ride.
> 
> > [!note]+ What if two drivers are at the same distance from the rider? How will we select the driver to whom we’ll send the request?
> > This decision will be made on multiple factors, such as the distance, type of vehicle, rank of the driver, and so on. Still, if two drivers are identical, we can randomly select one and send a request to that driver. If one driver doesn’t accept the ride within a few seconds, we retract the ride offer from this driver and present it to a new one.

> [!note]+ Non-functional requirements
> - **Availability:** The system should be highly available. The downtime of even a fraction of a second can result in a trip failure, in the driver being unable to locate the rider, or in the rider being unable to contact the driver.
> - **Scalability:** The system should be scalable to handle an ever-increasing number of drivers and riders with time.
> - **Reliability:** The system should provide fast and error-free services. Ride requests and location updates should happen smoothly.
> - **Consistency:** The system must be strongly consistent. The drivers and riders in an area should have a consistent view of the system.
> - **Fraud detection:** The system should have the ability to detect any fraudulent activity related to payment.

> [!note]+ Resource estimation
> 500m users
> 
> 5m drivers
> 
> 20m daily active user
> 
> 3m daily active drivers
> 
> 20m daily daily trips
> 
> All active drivers send a notification of their current location every four seconds.
> 
> > [!note]+ Storage
> > > [!note]+ User’s metadata
> > > 1000B to store user/s information (Id, name, mail,..)
> > > 
> > > 500m users * 1000B = 500GB
> > > 
> > > Additionally, if we have around 500,000 new riders registered daily, we’ll need a further 500 MB to store them.
> > 
> > > [!note]+ Driver’s metadata
> > > 5m * 1000B = 5GB
> > > 
> > > Additionally, if we have around 100,00 new drivers registered daily, we’ll need around 100 MB to store them.
> > 
> > > [!note]+ Driver location metadata
> > > 36B for location (latitude, longitude, timestamp)
> > > 
> > > 5m * 36B = 180MB
> > 
> > > [!note]+ Trip metadata
> > > 100B (trip id, user id, driver id, …)
> > > 
> > > 20m daily rides * 100B = 2GB per day
> > 
> > > [!note]+ Total storage: 
> > > 180MB driver location + 500MB user register daily + 100 MB driver register daily + 2GB trip per day = 2.78GB
> > > 
> > > 2.78GB * 365 day/year = 1.01TB
> 
> > [!note]+ Bandwidth
> > Trips per second = 20m daily daily rides / 86400 = 232 trip per second
> > 
> > Each trip take 100B
> > 
> > 232 trip per second * 100B = 23KB * 8 = 185 kbps
> > 
> > Driver’s location is updated every 4 seconds
> > 
> > Data receive: driver ID (3B), location (16B)
> > 
> > 3M active drivers *  (3+ 16)B = 57MB  * 8 = 456 / 4 = 114Mbps
> > 
> > Ignored the bandwidth from the Uber service to users because it was very small
> 
> > [!note]+ No of server estimations
> > DAU / RPS = 20m DAU / 8000 = 2500

> [!note]+ Workflow
> All the nearby drivers except those already serving rides can be seen when the user starts our application.
> 
> The user enters the drop-off location and requests a ride.
> 
> The application receives the request and finds a suitable driver.
> 
> Until a matching driver is found, the status will be “Waiting for the driver to respond.”
> 
> The drivers report their location every four seconds. The application finds the trip information and returns it to the driver.
> 
> The driver accepts or rejects the request:
>     ◦ The driver accepts the request, and status information is modified on both the rider’s and the driver’s applications. The rider finds that they have successfully matched and obtains the driver’s information.
>     ◦ The driver refuses the ride request. The rider restarts from step 2 and rematches to another driver.
> 
> ![](images/uber-01.png)
> 
> ![](images/uber-02.png)
> 
> ![](images/uber-03.png)

> [!note]+ API design
> > [!note]+ `updateDriverLocation(driverID, oldlat, oldlong, newlat, newlong )`
> > | Parameter | Description |
> > | --- | --- |
> > | `driverID` | The ID of the driver |
> > | `oldlat` | The previous latitude of the driver |
> > | `oldlong` | The previous longitude of the driver |
> > | `newlat` | The new latitude of the driver |
> > | `newlong` | The new longitude of the driver |
> > 
> > The `updateDriverLocation` API is used to send the driver’s coordinates to the driver location servers. This is where the location of the driver is updated and communicated to the users. Sending `oldlat` and `oldlong` in the API call simplifies the server-side logic by reducing the need to fetch this data from the database. It also enables the service to track the actual route taken, even when the client couldn’t send this data and was queuing locally. For clients with very low bandwidth, an alternate API without `oldlat` and `oldlong` can be used.
> 
> > [!note]+ `findNearbyDrivers(userID, lat, long)`
> 
> 
> > [!note]+ `requestRide(userID, lat, long, dropOfflat,dropOfflong, typeOfVehicle)`
> 
> 
> > [!note]+ `showETA(driverID, eta)`
> > The `showEta` API is used to show the estimated time of arrival to the user.
> 
> > [!note]+ `confirmPickup(driverID, userID, timestamp)`
> 
> 
> > [!note]+ `showTripUpdates(tripID, riderID, driverID, driverlat, driverlong, time_elapsed, time_remaining)`
> > | Parameter | Description |
> > | --- | --- |
> > | `tripID` | The ID of the trip |
> > | `driverlat` | The latitude of the driver |
> > | `driverlong` | The longitude of the driver |
> > | `time_elapsed` | The total time of the trip |
> > | `time_remaining` | The time remaining (extract the current time from the ETA) to reach the destination |
> > 
> > The `showTripUpdates` API is used to show the updates of the trip, including the position of the driver and the time remaining to reach the destination.
> 
> > [!note]+ `endTrip(tripID, riderID, driverID ,time_elapsed, lat, long)`
> 
> 

> [!note]+ Detail design
> ![](images/uber-04.png)
> 
> > [!note]+ Location manager
> > Tracks and records the current position of drivers and the paths they take during the trips
> > 
> > Storing information in a database for various purposes such as ride tracking, billing, analytics
> > 
> > Maintaining the latest driver’s location to their availability to nearby user
> 
> > [!note]+ Quad Tree map service
> > The **QuadTree map service** updates the location of the drivers. The main problem is how we deal with finding nearby drivers efficiently.
> > 
> > We’ll modify the solution discussed in the [Yelp](https://www.educative.io/courses/grokking-modern-system-design-interview-for-engineers-managers/design-considerations-of-yelp) chapter according to our requirements. We used QuadTrees on Yelp to find the location. QuadTrees help to divide the map into segments. If the number of drivers exceeds a certain limit, for example, 500, then we split that segment into four more child nodes and divide the drivers into them.
> > 
> > Each leaf node in QuadTrees contains segments that can’t be divided further. We can use the same QuadTrees for finding the drivers. The most significant difference we have now is that our QuadTree wasn’t designed with regular upgrades in consideration. So, we have the following issues with our dynamic segment solution.
> > 
> > We must update our data structures to point out that all active drivers update their location every four seconds. It takes a longer amount of time to modify the QuadTree whenever a driver’s position changes. To identify the driver’s new location, we must first find a proper grid depending on the driver’s previous position. If the new location doesn’t match the current grid, we should remove the driver from the current grid and shift it to the correct grid. We have to repartition the new grid if it exceeds the driver limit, which is the number of drivers for each region that we set initially. Furthermore, our platform must tell both the driver and the rider, of the car’s current location while the ride is in progress.
> > 
> > To overcome the above problem, we can use a hash table to store the latest position of the drivers and update our QuadTree occasionally, say after 10–15 seconds. We can update the driver’s location in the QuadTree around every 15 seconds instead of four seconds, and we use a hash table that updates every four seconds and reflects the drivers’ latest location. By doing this, we use fewer resources and time.
> 
> > [!note]+ Request vehicle
> > The rider contacts the **request vehicle** service to request a ride. The rider adds the drop-off location here. The request vehicle service then communicates with the find driver service to book a vehicle and get the details of the vehicle using the location manager service.
> 
> > [!note]+ Find driver
> > The **find driver** service finds the driver who can complete the trip. It sends the information of the selected driver and the trip information back to the request vehicle service to communicate the details to the rider. The find driver service also contacts the trip manager to manage the trip information.
> 
> > [!note]+ Trip manager
> > The **trip manager** service manages all the trip-related tasks. It creates a trip in the database and stores all the information of the trip in the database.
> 
> > [!note]+ ETA service
> > The **ETA service** deals with the estimated time of arrival. It shows riders the pickup ETA when their trip is scheduled. This service considers factors such as route and traffic. The two basic components of predicting an ETA given an origin and destination on a road network are the following:
> > 
> > - Calculate the shortest route from origin to destination.
> > - Compute the time required to travel the route.
> > 
> > The whole road network is represented as a graph. Intersections are represented by nodes, while edges represent road segments. The graph also depicts one-way streets, turn limitations, and speed limits.
> > 
> > Graph representation
> > 
> > To identify the shortest path between source and destination, we can utilize routing algorithms such as Dijkstra’s algorithm. However, Dijkstra, or any other algorithm that operates on top of an unprocessed graph, is quite slow for such a system. Therefore, this method is impractical at the scale at which these ride-hailing platforms operate.
> > 
> > To resolve these issues, we can split the whole graph into partitions. We preprocess the optimum path inside partitions using **contraction hierarchies** and deal with just the partition boundaries. This strategy can considerably reduce the time complexity since it partitions the graph into layers of tiny cells that are largely independent of one another. The preprocessing stage is executed in parallel in the partitions when necessary to increase speed. In the illustration below, all the partitions process the best route in parallel. For example, if each partition takes one second to find the path, we can have the complete path in one second since all partitions work in parallel.
> > 
> > Partitioning the graph
> > 
> > Once we determine the best route, we calculate the expected time to travel the road segment while accounting for traffic. The traffic data will be the edge weights between the nodes.
> 
> > [!note]+ Database
> > - The database must be able to scale horizontally. There are new customers and drivers on a regular basis, so we should be able to add more storage without any problems.
> > - The database should handle a large number of reads and writes because the location of drivers is updated every four seconds.
> > - Our system should never be down.
> > 
> > So, according to our understanding and requirements (high availability, high scalability, and fault tolerance), we can use Cassandra to store the driver’s last known location and the trip information after the trip has been completed, and there will be no updates to it. We use Cassandra because the data we store is enormous and it increases continuously.
> > 
> > We can use a MySQL database to store trip information while it’s in progress. We use MySQL for in-progress trips for frequent updates since the trip information is relational, and it needs to be consistent across tables.
> > 
> > > [!note]+ Why haven’t we used only the Cassandra database?
> > > The data we store for each trip is highly relational, it’s spread over multiple tables, and it must be identical among all tables. MySQL helps to store this relational data and keep it consistent across tables.
> > 
> > > [!note]+ Schema
> > > ![](images/uber-05.png)
> 

> [!note]+ Payment Service
> > [!note]+ Functional
> > - **New payment options**: It adds new payment options for users.
> > - **Authorization**: It authorizes the payments for transactions.
> > - **Refund**: It refunds a payment that was authorized before.
> > - **Charging:** It moves money from a user account to Uber.
> 
> > [!note]+ What to prevent
> > - Lack of payment
> > - Duplicate payments
> > - Incorrect payment
> > - Incorrect currency conversion
> > - Dangling authorization
> 
> > [!note]+ Design
> > ![](images/uber-06.png)
> > 
> > - **API**: The Uber API is used to access the payment service.
> > - **Order store**: This stores all the orders. Orders collect payments and contain information regarding money flow between different riders and drivers.
> > - **Account store**: This stores all the accounts of riders and drivers.
> > - **Risk engine**: The risk engine analyzes different risks involved in collecting payment from a particular rider. It checks the history of the rider—for example, the rating of the rider, if the rider has sufficient funds in their rider account, any pending dues, if the rider cancels the rides frequently, and so on.
> > - **Payment profile service**: This provides information on the payment mechanisms, such as credit and debit cards.
> > - **User profile service**: This provides information regarding users’ payments.
> > - **Payment authorization service**: This offers payment authentication services.
> > - **PSP gateways**: This connects with payment service providers
> 
> > [!note]+ Workflow
> > 1. When a rider requests a ride, the Uber application uses the Uber API to request the risk engine to check the risks involved.
> > 2. The risk engine obtains user information from the user profile service and evaluates the risk involved.
> > 3. If the risks are high, the rider’s request isn’t entertained.
> > 4. If the risks are low, the risk engine creates an authorization token and sends it to the payment profile service (for record-keeping), which fetches that token and sends it to the payment authorization service.
> > 5. The payment authorization service sends that request to the PSP gateway, which contacts the service provider for authorization.
> > 6. The PSP gateway sends the authorization token back to the payment authorization service, which sends the token back to the Uber application that the trip request is approved.
> > 7. After the trip is completed, the Uber application uses the API to send the payment request to the PSP gateway with authorization data.
> > 8. The PSP gateway contacts the service provider and sends the status back to the Uber application through the API.
> 
> > [!note]+ Payment with Kafka
> > ![](images/uber-07.png)
> > 
> > The order creator gets a business event—for example, the trip is finished. The order creator creates the money movement information and the metadata. This order creator publishes that information to Kafka. Kafka processes that order and sends it to the order processor. The order processor then takes that information from Kafka, processes it, and sends it as intent to Kafka. From that, the order processor again processes and contacts the PSP. The order processor then takes the answer from PSP and transmits it to Kafka as a result. The result is then saved by the order writer.
> > 
> > The key capabilities of Kafka that the payment service uses are the following:
> > 
> > - It works like message queues to publish and subscribe to message queues.
> > - It stores the records in a way that is fault tolerant.
> > - It processes the payment records asynchronously.
> 

> [!note]+ Evaluation
> 
> ### **Availability**
> 
> Our system is highly available. We used WebSocket servers. If a user gets disconnected, the session is recreated via a load balancer with a different server. We’ve used multiple replicas of our databases with a primary-secondary replication model. We have the Cassandra database, which provides highly available services and no single point of failure. We used a CDN, cache, and load balancers, which increase the availability of our system.
> 
> ### **Scalability**
> 
> Our system is highly scalable. We used many independent services so that we can scale these services horizontally, independent of each other as per our needs. We used QuadTrees for searching by dividing the map into smaller segments, which shortens our search space. We used a CDN, which increases the capacity to handle more users. We also used a NoSQL database, Cassandra, which is horizontally scalable. Additionally, we used load balancers, which improve speed by distributing read workload among different servers.
> 
> ### **Reliability**
> 
> Our system is highly reliable. The trip can continue even if the rider’s or driver’s connection is broken. This is achieved by using their phones as local storage. The use of multiple WebSocket servers ensures smooth, nearly real-time operations. If any of the servers fail, the user is able to reconnect with another server. We also used redundant copies of the servers and databases to ensure that there’s no single point of failure. Our services are decoupled and isolated, which eventually increases the reliability. Load balancers help move the requests away from any failed servers to healthy ones.
> 
> ### **Consistency**
> 
> We used storage like MySQL to keep our data consistent globally. Moreover, our system does synchronous replication to achieve strong consistency. Because of a limited number of data writers and viewers for a trip (rider, driver, some internal services), the usage of traditional databases doesn’t become a bottleneck. Also, data sharding is easier in this scenario.
> 
> ### **Fraud detection**
> 
> Our system is able to detect any fraudulent activity related to payment. We used the RADAR system to detect any suspicious activity. RADAR recognizes the beginning of a fraud attempt and creates a rule to prevent it.
> 
> ## **Meeting Non-functional Requirements**
> 
> | **Requirements** | **Techniques** |
> | --- | --- |
> | Availability | • Using server replicas<br>• Using database replicas with Cassandra database<br>• Load balancers hide server failures from end users |
> | Scalability | • Horizontal sharding of the database<br>• The Cassandra NoSQL database |
> | Reliability | • No single point of failure<br>• Redundant components |
> | Consistency | • Strong consistency using synchronous replications |
> | Fraud detection | • Using RADAR to recognize and prevent any fraud related to payments |

> [!note]+ Question
> > [!note]+ How will we handle a driver’s slow and disconnecting network?
> > We can use the driver’s phone as local storage and save the state of a trip every few seconds there. All requests and the last recorded state are stored on a local disk, which ensures that they’re preserved even if the application is restarted. Suppose the driver exits the application while there are a few requests waiting to be synchronized with the server. The requests and last known state are loaded from the local disk upon relaunch. When the driver relaunches the application, they remain in the same situation as before. The requests are queued in order to keep the server up to date.