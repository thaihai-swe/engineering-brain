---
---
# distributed-task-scheduler
> [!note]+ Definition
> A **task** is a piece of computational work that requires resources (CPU time, memory, storage, network bandwidth, and so on) for some specified time.

> [!note]+ When to use
> A task scheduler is a critical component of a system for getting work done efficiently. It allows us to complete a large number of tasks using limited resources. It also aids in fully utilizing the system’s resources, provides users with an uninterrupted execution experience, and so on. 

> [!note]+ Functional requirement
> - **Submit tasks**: The system should allow the users to submit their tasks for execution.
> - **Allocate resources**: The system should be able to allocate the required resources to each task.
> - **Remove tasks**: The system should allow the users to cancel the submitted tasks.
> - **Monitor task execution**: The task execution should be adequately monitored and rescheduled if the task fails to execute.
> - **Efficient resource utilization**: The resources (CPU and memory) must be used efficiently in terms of time, cost, and fairness. Efficiency means that we do not waste resources. For example, if we allocate a heavy resource to a light task that can easily be executed on a cheap resource, it means that we have not efficiently utilized our resources. Fairness is all tenants’ ability to get the resources with equally likely probability in a certain cost class.
> - **Release resources**: After successfully executing a task, the system should take back the resources assigned to the task.
> - **Show task status**: The system should show the users the current status of the task.

> [!note]+ Non-functional requirement
> - **Availability:** The system should be highly available to schedule and execute tasks.
> - **Durability:** The tasks received by the system should be durable and should not be lost.
> - **Scalability:** The system should be able to schedule and execute an ever-increasing number of tasks per day. Fault-tolerance: The system must be fault-tolerant by providing services uninterrupted despite faults in one or more of its components.
> - **Bounded waiting time:** This is how long a task needs to wait before starting execution. We must not execute tasks much later than expected. Users shouldn’t be kept on waiting for an infinite time. If the waiting time for users crosses a certain threshold, they should be notified.

> [!note]+ Components
> ![](images/distributed-task-scheduler-03.png)
> 
> - **Clients:** They initiate the task execution.
> - **Resources:** The task is executed on these components.
> - **Scheduler**: A scheduler performs processes between clients and resources and decides which task should get resources first.

> [!note]+ Design detail
> - **Resource requirements:** The requirements include how many CPU cores it needs, how much RAM is required to execute this task, how much disk space is required, what should the disk access rate be (input/output rate per second, or IOPS), and how many TCP ports the task needs for the execution, and so on. But, it is difficult for the clients to quantify these requirements. To remedy this situation, we have different tiers of resources like basic, regular, and premium. The client can specify the requirement in terms of these tiers.
> - **Dependency:** Broadly, tasks can be of two types: dependent and independent.
>     - **Dependent tasks** require executing one or more additional tasks for their complete execution. These tasks must run in a sequence. For a dependent task, the client should provide a list of the tasks on which a given task is dependent.
>     - **Independent task**s don’t depend on the execution of any other task. Independent tasks can run in parallel. We should know whether a task is dependent or independent. The dependency information helps to execute both dependent tasks in order and independent tasks in parallel for efficient utilization of resources.
> - **Clients**: The clients of the cloud providers are individuals or organizations from small to large businesses who want to execute their tasks.
> - **Rate limiter**: The resources available for a client depend on the cost they pay. It is important to limit the number of tasks for the reliability of our service. For instance, *X* number of tasks per hour are allowed to enter the system. Others will get a message like “Limit exceeded” instead of accepting the task and responding late. A rate limiter limits the number of tasks the client schedules based on its subscription. If the limit is exceeded, it returns an error message to the client that the rate limit has been exceeded.
> - **Task submitter**: The task submitter admits the task if it successfully passes through the rate limiter. There isn’t a single task submitter. Instead, we have a cluster of nodes that admit the increasing number of tasks.
> - **Unique ID generator**: It assigns unique IDs to the newly admitted tasks.
> - **Database**: All of the tasks taken by the task submitter are stored in a distributed database. For each task, we have some attributes, and all of the attributes except one are stored in the relational database.
> - **Distributed queue**: It consists of a queue and a queue manager. The queue manager adds, updates, or deletes tasks in the queue. It keeps track of the types of queues we use. It is also responsible for keeping the task in the queue until it executes successfully. In case a task execution fails, that task is made visible in the queue again. The queue manager knows which queue to run during the peak time and which queue to run during the off-peak time.
> ![](images/distributed-task-scheduler-02.png)
> - **Queue manager**: The queue manager deletes a task from the queue if it executes successfully. It also makes the task visible if its previous execution failed. It retries for the allowed number of attempts for a task in case of a failed execution.
> - **Resource manager**: The resource manager knows which of the resources are free. It pulls the tasks from the distributed queue and assigns them resources. The resource manager keeps track of the execution of each task and sends back their statuses to the queue manager. If a task goes beyond its promised or required resource use, that task will be terminated, and the status is sent back to the task submitter, which will notify the client about the termination of the task through an error message.
> - **Monitoring service**: It is responsible for checking the health of the resource manager and the resources. If some resource fails, it alerts the administrators to repair the resource or add new resources if required. If resources are not being used, it alerts the administrators to remove them or power them off. Here’s [a detailed discussion](https://www.educative.io/collection/page/10370001/4941429335392256/6310983387840512) on the design of monitoring services.
> - **Batching and prioritization**: After we store the tasks in the RDB, the tasks are grouped into batches. Prioritization is based on the attributes of the tasks, such as delay tolerance or the tasks with short execution cap, and so on. The top KK priority tasks are pushed into the distributed queue, where KK limits the number of elements we can push into the queue. The value of KK depends on many factors, such as currently available resources, the client or task priority, and subscription level.
> 
> ![](images/distributed-task-scheduler-01.png)

> [!note]+ Database schema
> | Column Name | Datatype | Description |
> | --- | --- | --- |
> | TaskID | Integer | Uniquely identifies each task. |
> | UserID | Integer | This is the ID of the task owner. |
> | SchedulingType | VarChar | This can be either once, daily, weekly, monthly, or annually. |
> | TotalAttempts | Integer | This is the maximum number of retries in case a task execution fails. |
> | ResourceRequirements | VarChar | Clients have to specify the type of the offered resource categories, such as Basic, Regular, or Premium. The specified resource category is saved in the form of a string in the RDB. |
> | ExecutionCap | Time | This is the maximum time allowed for the task execution. (This time starts when a resource is allocated to the task.) |
> | Status | VarChar | This can be waiting, in progress, done, or failed. |
> | DelayTolerance | Time | This indicates how much delay we can sustain before starting a task. |
> | ScriptPath | VarChar | The path of the script that needs to be executed. The script is a file placed in a file system. The file should be made accessible so that it can be executed, just like how we mount Google Drive in the Google Colaboratory and then execute our code files there. |