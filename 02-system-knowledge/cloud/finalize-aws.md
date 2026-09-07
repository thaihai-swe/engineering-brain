---
Tags:
---
> [!note]+ **EC2**
> **Launch template** = **AMI** Launch 
> 
> **configuration** = **EC2**
> 
> Cannot launch instances in multiple Regions from a single Auto Scaling group.
> 
> **An Elastic Fabric Adapter is an AWS Elastic Network Adapter (ENA) with added capabilities. The EFA lets you apply the scale, flexibility, and elasticity of the AWS Cloud to tightly-coupled HPC applications**. It is ideal for tightly coupled app as it uses the Message Passing Interface
> 
> *Elastic Network Adapter (ENA). *The ENA, which provides Enhanced Networking, provides high bandwidth and low inter-instance latency, but it does not support the features for a tightly-coupled app that the EFA does.
> 
> Configure AWS Systems Manager Patch Manager to apply the patch to all EC2 instances. Patch Manager automates the process of patching Windows and Linux managed instances. Use this feature of AWS Systems Manager to scan your instances for missing patches or scan and install missing patches. You can install patches individually or to large groups of instances by using Amazon EC2 tags.

> [!note]+ **Auto Scaling - LB**
> The Proxy Protocol header helps you identify the IP address of a client when you have a load balancer that uses TCP for back-end connections.
> 
> **The cooldown period **is a configurable setting for your Auto Scaling group that helps **ensure that it doesn’t launch or terminate additional instances before the previous scaling activity takes effect**, so using it would help. After the Auto Scaling group dynamically scales using a simple scaling policy, it waits for the cooldown period to complete before resuming scaling activities.
> 
> **A Network Load Balancer can be configured with a single static IP address (the other types of ELB cannot) for each AZ**. However, using an NLB is not an appropriate solution as the connections are being made outbound from the EC2 instances to the SaaS app, and ELBs are used for distributing inbound connection requests to EC2 instances (only the return traffic goes back through the ELB).
> 
> Connection draining is enabled by default and provides a period of time for existing connections to close cleanly. When connection draining is in action an CLB will be in the status “InService: Instance deregistration currently in progress”.
> 
> **Session stickiness uses cookies and ensures a client is bound to an individual back-end instance for the duration of the cookie lifetime.**
> 
> **EC2 Auto Scaling does not support multiple regions**
> 
> An ALB does not support static IP addresses and is not suitable for a proxy function.
> 
> ![](images/finalize-aws-22.png)
> 
> ![](images/finalize-aws-05.png)

> [!note]+ **Storage**
> The transition should be to **Standard-IA** rather than One Zone-IA. Though One Zone-IA would be cheaper, it also offers lower availability and the question states the objects “**must remain immediately available**”. Therefore the availability is a consideration.
> 
> Note that you **cannot use client-side encryption** with **keys managed by Amazon S3.**
> 
> With S3 Object Lambda you can add your own code to S3 GET requests to modify and process data as it is returned to an application. For the first time, you can use custom code to modify the data returned by standard S3 GET requests to filter rows, dynamically resize images, redact confidential data, and much more. Powered by AWS Lambda functions, your code runs on infrastructure that is fully managed by AWS, eliminating the need to create and store derivative copies of your data or to run expensive proxies, all with no changes required to your applications.
> 
> The solution uses Amazon EFS, and the files are only accessed for a few days. To reduce storage costs the Solutions Architect can configure the AFTER_7_DAYS lifecycle policy to transition the files to the IA storage class 7 days after the files are last accessed.
> 
> You define when Amazon EFS transitions files an IA storage class by setting a lifecycle policy. A file system has one lifecycle policy that applies to the entire file system. If a file is not accessed for the period of time defined by the lifecycle policy that you choose, Amazon EFS transitions the file to the IA storage class that is applicable to your file system.
> 
> EFS However, it doesn't support cross-Region data replication, making it unsuitable for the given requirement.
> 
> **AWS DataSync can be used to move large amounts of data online between on-premises storage and Amazon S3 or Amazon Elastic File System (Amazon EFS)**
> 
> **AWS Snowball is a hardware device that is used for migrating data into AWS**
> 
> **There is no lifecycle policy available for deleting files on EBS. The Amazon Data Lifecycle Manager (DLM)** feature automates the creation, retention, and deletion of **EBS snapshots** but not the individual files within an EBS volume.
> 
> **The Glacier storage class does not provide immediate access. You can retrieve it within hours or minutes, but you need to submit a job to retrieve the data.**
> 
> **Glacier is “designed for” availability of 99.99%**
> 
> **Data is not resilient to the failure of an entire region.**
> 
> **Amazon S3 Transfer Acceleration i**s used to **accelerate uploads of data to Amazon S3 buckets. **It is **not used for downloading data.**
> 
> **You can use an OAI to restrict access to content in Amazon S3 but not on EC2 or ELB**.
> 
> The solution requires that the storage layer be immutable. This immutability can only be delivered by Amazon Quantum Ledger Database (QLDB), as Amazon QLDB has a built-in **immutable** journal that stores an accurate and sequenced entry of every data change. The journal is append-only, meaning that data can only be added to a journal, and it cannot be overwritten or deleted. Ledger Database (QLDB) is a fully managed ledger database that provides a transparent, immutable, and cryptographically verifiable transaction log. It is not suitable for directly retrieving data from MySQL on RDS and using the data for a Machine learning use case.
> 
> Secondly the compute layer needs to not only be containerized, and implemented with the least possible operational overhead. The option that best fits these requirements is Amazon ECS on AWS Fargate, as AWS Fargate is a Serverless, containerized deployment option.
> 
> 
> Amazon FSx for Windows File Server provides a fully managed native Microsoft Windows file system so you can easily move your Windows-based applications that require shared file storage to AWS. This solution integrates with **Windows file shares, not with Amazon S3.**
> 
> ![](images/finalize-aws-03.png)
> 
> ![](images/finalize-aws-28.png)
> 
> ![](images/finalize-aws-27.png)

> [!note]+ **VPC**
> A VPC automatically comes with a **default network ACL** which** allows all inbound/outbound **traffic. A **custom NACL** **denies all** traffic both inbound and outbound by default.
> 
> Virtual Private Gateway A VPG is used to setup an AWS VPN which you can use in combination with Direct Connect to encrypt all data that traverses the Direct Connect link. This combination provides an IPsec-encrypted private connection that also reduces network costs, increases bandwidth throughput, and provides a more consistent network experience than internet-based VPN connections.
> 
> An **AWS Direct Connect **Gateway is used to connect to VPCs across multiple AWS regions. **It is not involved with encryption.**
> 
> Cannot create VPN connections between VPCs (using AWS VPNs).
> 
> **Explanation:** A VPC peering connection is a networking connection between two VPCs that enables you to route traffic between them using private IPv4 addresses or IPv6 addresses. Instances in either VPC can communicate with each other as if they are within the same network.
> 
> You can create a VPC peering connection between your own VPCs, or with a VPC in another AWS account. The VPCs can be in different regions (also known as an inter-region VPC peering connection).
> 
> It is not possible to use transitive peering relationships with VPC peering, and therefore you must create an additional VPC peering connection between VPC-A and VPC-C.
> 
>  A **VPC endpoint** is used to access public **services from a VPC without traversing the Internet.**
> 
> **To publish messages to Amazon SNS topics from an Amazon VPC**, create an **interface VPC endpoint**. Then, you can publish messages to SNS topics while keeping the traffic within the network that you manage with the VPC. This is the most secure option as traffic does not need to traverse the Internet.
> 
>  **Internet gateways are used by instances in public subnets to access the Internet, which is less secure than a VPC endpoint.**
> 
> **A NAT gateway is used by instances in private subnets to access the Internet, which is less secure than a VPC endpoint.**
> 
> There are two different types of VPC endpoints: interface endpoint and gateway endpoint. **With an interface endpoint, you use an ENI in the VPC**. **With a gateway endpoint, you configure your route table to point to the endpoint.** Amazon S3 and DynamoDB use gateway endpoints. This solution means that all traffic will go through the VPC endpoint straight to DynamoDB using private IP addresses.
> 
> **You cannot add a route to an internet gateway to a private subnet route table (private EC2 instances don’t even have public IP addresses).**
> 
> **You do not create NAT instances in private subnets, they must be created in public subnets.**
> 
> ![](images/finalize-aws-18.png)
> 
> ![](images/finalize-aws-16.png)
> 
> ![](images/finalize-aws-13.png)
> 
> ![](images/finalize-aws-07.png)

> [!note]+ **IAM**
> To apply the restrictions across multiple member accounts you must use a Service Control Policy (**SCP**) in the AWS Organization. The way you would do this is to **create a deny rule** that applies to anything that does not equal the specific instance type you want to allow.
> 
> **INCORRECT:** "Create an SCP with an allow rule that allows launching the specific instance types" is incorrect as a deny rule is required.
> 
> The ***AmazonECSTaskExecutionRolePolicy*** policy is the Task Execution IAM Role. This is used by the **container agent to be able to pull container images, write log file** etc.
> 
> To sp**ecify permissions for a specific task on Amazon ECS **you should use IAM Roles for Tasks. The permissions policy can be applied to tasks when creating the task definition, or by using an IAM task role override using the AWS CLI or SDKs. T**he *****taskRoleAr*****n parameter is used to specify the policy.**
> 
> ![](images/finalize-aws-17.png)
> 
> ![](images/finalize-aws-10.png)
> 
> ![](images/finalize-aws-11.png)
> 
> AWS **Resource Access Manager **(RAM) is a service that allows you to easily and securely **share AWS resources with any AWS account or within your AWS Organization**. It is not used for restricting access or permissions.
> 
> Create an Identity and Access Management **(IAM) role **with the necessary permissions to access the **DynamoDB table**, and** assign the role to the Lambda function.** **Explanation:** The most secure method is to use an IAM role so you don’t need to embed any credentials in code and can tightly control the services that your Lambda function can access. You need to assign the role to the Lambda function and **not** to the DynamoDB table.
> 
> ![](images/finalize-aws-06.png)

> [!note]+ **Database**
> **RDS does not have standby  replica.** RDS for DR just use backup
> 
> **Aura Multi master only works within a Region** it **does not work across Regions.** 
> 
> You can restore a DB instance to a specific point in time, creating a new DB instance. When you restore a DB instance to a point in time, **the default DB security group is applied to the new DB instance**. If you need custom DB security groups applied to your DB instance, you must apply them explicitly using the AWS Management Console, the AWS CLI modify-db-instance command, or the Amazon RDS API ModifyDBInstance operation after the DB instance is available.
> 
> Restored DBs will always be a new RDS instance with a new DNS endpoint and you can **restore up to the last 5 minutes.**
> 
> Db on ec2- optimize ebs, provisional IOPS
> 
> You cannot configure a multi-AZ DB instance to run in another Region, it must be in the same Region but in a different Availability Zone.
> 
> You cannot create an RDS Read Replica of a database that is running on Amazon EC2. You can only create read replicas of databases running on Amazon RDS.
> 
> You do not need to use the SCT as you are migrating into the same destination database engine (RDS is just the platform).
> 
> Redis AUTH command  **Explanation:** Redis authentication tokens enable Redis to require a token (password) before allowing clients to execute commands, thereby improving data security.
> 
> You **cannot** create a** multi-Region Aurora MySQL DB cluster**. **Multi master only works within a Region** it does not work across Regions.
> 
> ![](images/finalize-aws-37.png)
> 
> ![](images/finalize-aws-36.png)
> 
> Amazon DynamoDB Time to Live (TTL) allows you to define a per-item timestamp to determine when an item is no longer needed. Shortly after the date and time of the specified timestamp, DynamoDB deletes the item from your table without consuming any write throughput. TTL is provided at no extra cost to reduce stored data volumes by retaining only the items that remain current for your workload’s needs.
> 
> ![](images/finalize-aws-25.png)
> 
> ![](images/finalize-aws-21.png)
> 
> ![](images/finalize-aws-14.png)
> 
> ![](images/finalize-aws-12.png)
> 
> There are some [limitations](https://docs.aws.amazon.com/AmazonRDS/latest/UserGuide/Overview.Encryption.html#Overview.Encryption.Limitations) for encrypted Amazon RDS DB Instances: you can’t modify **an existing unencrypted Amazon RDS DB instance to make the instance encrypted**, and you **can’t create an encrypted read replica from an unencrypted instance.**
> 
> However, you can use the Amazon RDS snapshot feature to encrypt an unencrypted snapshot taken from the RDS database that you want to encrypt. Restore a new RDS DB instance from the encrypted snapshot to deploy a new encrypted DB instance. Finally, switch your connections to the new DB instance.
> 
> When you restore a DB instance to a point in time, the default DB security group is applied to the new DB instance. If you need custom DB security groups applied to your DB instance, you must apply them explicitly using the AWS Management Console, the AWS CLI modify-db-instance command, or the Amazon RDS API ModifyDBInstance operation after the DB instance is available.
> 
> **RDS with Multi-AZ is not multi-master (only one DB can be written to at a time) and does not span regions.**
> 
> You cannot create an RDS Read Replica of a database that is running on Amazon EC2.
> 
> ![](images/finalize-aws-24.png)
> 
> ![](images/finalize-aws-04.png)

> [!note]+ **Data**
> Amazon Kinesis **Firehose **can be used to** receive streaming data from Data Streams** and then **load the data into Amazon S3** for future processing.
> 
> Hadoop -HDD EMR
> 
> Kinesis **Data Streams **is used for **processing data** rather than extracting and transforming it.
> 
> Amazon Kinesis Data Streams enables real-time processing of streaming big data. It provides an ordering of records, as well as the ability to read and/or replay records in the same order to multiple Amazon Kinesis Applications.
> 
> Amazon Kinesis enables you to ingest, buffer, and process streaming data in real-time. Kinesis can handle any amount of streaming data and process data from hundreds of thousands of sources with very low latencies. This is an ideal solution for data ingestion.
> 
> **AWS Glue** is a fully managed extract, transform, and load (**ETL**) service that makes it easy for customers to prepare and load their data for analytics.
> 
> **Amazon Redshift** is a fast, fully managed **data warehouse** that makes it simple and cost-effective to a**nalyze all your data using standard SQL** and existing **Business Intelligence (BI) tools.**
> 
> **RedShift** is used for **running complex analytic queries against petabytes of structured data**, using sophisticated query optimization, columnar storage on high-performance local disks, and massively parallel query execution.
> 
> With RedShift you can load data from Amazon S3 and perform analytics queries. RedShift Spectrum can analyze data directly in Amazon S3, but was not presented as an option.
> 
> **Amazon Redshift Spectrum allows you to directly run SQL queries against exabytes of unstructured data in Amazon S3 with no loading or ETL required**. However, RedShift nodes run on EC2 instances, so for infrequent queries, this will not minimize infrastructure costs.
> 
> **Amazon S3 Select is designed to help analyze and process data within an object in Amazon S3 buckets, faster and cheaper.** It works by providing the ability to retrieve a subset of data from an object in Amazon S3 using simple SQL expressions
> 
> Amazon Athena is an interactive query service that makes it easy to analyze data in Amazon S3 using standard SQL. Athena is serverless, so there is no infrastructure to manage, and you pay only for the queries that you run — this satisfies the requirement to minimize infrastructure costs for infrequent queries.
> 
> **AWS Data Pipeline is used to process and move data**. You can move data into DynamoDB, but this is not a good storage solution for these log files. Also, there is no analytics solution in this option.
> 
> Amazon Kinesis enables you to ingest, buffer, and process streaming data in real-time. Kinesis can handle any amount of streaming data and process data from hundreds of thousands of sources with very low latencies. This is an ideal solution for data ingestion.
> 
> ![](images/finalize-aws-01.jpeg)
> 
> ![](images/finalize-aws-26.png)

> [!note]+ **EBS**
> **EBS Throughput Optimized HDD** is good for the following use cases (and is the most cost-effective option:
> 
> - Frequently accessed, throughput intensive workloads with** large datasets** and** large I/O sizes,** such as MapReduce, Kafka, log processing, data warehouse, and ETL workloads.
> 
> **Provisioned IOPS EBS volumes allow you to specify the amount of IOPS you require up to 50 IOPS per GB.** Within this limitation you can therefore choose to select the IOPS required to improve the performance of your volume.
>     RAID can be used to increase IOPS, however RAID 1 does not. For example:
>     – RAID 0 = 0 striping – data is written across multiple disks and increases performance but no redundancy.
>     – RAID 1 = 1 mirroring – creates 2 copies of the data but does not increase performance, only redundancy.
> 

> [!note]+ **Message Queue**
> ![](images/finalize-aws-35.png)
> 
> ![](images/finalize-aws-19.png)
> 
> ![](images/finalize-aws-08.png)

> [!note]+ **Other**
> In this case **Lambda@Edge can compress the files before they are sent to users** which will reduce data egress costs.
> 
> AWS Serverless Application Model (AWS SAM) is an extension of AWS CloudFormation that is used to package, test, and deploy serverless applications.
> 
> **AWS Systems Manager Run command **is designed to** run commands across a large group of instances **without having to SSH into all your instances and run the same command multiple times. You can easily run the same command to all the managed nodes as part of the workload, without having to maintain access keys or individual access for each instance.
> 
> The maximum execution time for a Lambda function is 15 minutes, making it unsuitable for tasks running on a one-hour schedule.
> 
> AWS Compute Optimizer helps you identify the optimal AWS resource configurations, such as Amazon Elastic Compute Cloud (EC2) instance types, Amazon Elastic Block Store (EBS) volume configurations, and AWS Lambda function memory sizes, using machine learning to analyze historical utilization metrics. AWS Compute Optimizer provides a set of APIs and a console experience to help you reduce costs and increase workload performance by recommending the optimal AWS resources for your AWS workloads.
> 
> **You cannot install a Linux-based software application on AWS Lambda.** The software application must be installed on a Linux operating system so we must use Amazon EC2 or an on-premises VM
> 
> Lambda has a maximum execution time of 900 seconds (15 minutes), so it is not possible to use AWS Lambda functions for processing the data.
> 
> When a user requests your content, CloudFront typically serves the requested content regardless of where the user is located. If you need to prevent users in specific countries from accessing your content, you can use the CloudFront geo restriction feature to do one of the following:
> 
> Allow your users to access your content only if they're in one of the countries on a whitelist of approved countries.
> 
> Prevent your users from accessing your content if they're in one of the countries on a blacklist of banned countries.
> 
> For example, if a request comes from a country where, for copyright reasons, you are not authorized to distribute your content, you can use CloudFront geo restriction to block the request.
> 
> This is the easiest and most effective way to implement a geographic restriction for the delivery of content.
> 
> You can set up CloudFront with origin failover for scenarios that require high availability. To get started, you create an *origin group* with two origins: a primary and a secondary. If the primary origin is unavailable or returns specific HTTP response status codes that indicate a failure, CloudFront automatically switches to the secondary origin.
> 
> AWS **CloudFormation** uses **templates** to **deploy infrastructure as code.** It is not a PaaS service like Elastic Beanstalk and is more **focused on infrastructure than applications** and management of applications.
> 
> **AWS OpsWorks is a configuration management service that provides managed instances of Chef and Puppet.**
> 
> Amazon **CloudFront** can be used to **stream video to users across the globe **using a wide variety of protocols that are layered on top of HTTP. This can include both on-demand video as well as real-time streaming video. CloudFront cannot expose static public IP addresses.
> 
> **Explanation:** Amazon CloudTrail can be used to log activity on the reports. The key difference between the two answers that include CloudTrail is that one references data events, whereas the other references management events.
> 
> Data events provide visibility into the resource operations performed on or within a resource. These are also known as data plane operations. Data events are often high-volume activities.
> 
> Example data events include:
> 
> - Amazon S3 object-level API activity (for example, GetObject, DeleteObject, and PutObject API operations)
> - AWS Lambda function execution activity (the Invoke API)
> 
> Management events provide visibility into management operations that are performed on resources in your AWS account. These are also known as control plane operations. Example management events include:
> 
> - Configuring security (for example, IAM AttachRolePolicy API operations)
> - Registering devices (for example, Amazon EC2 CreateDefaultVpc API operations)
> 
> Therefore, to log data about access to the S3 objects, the solutions architect should log read and write data events.
> 
> **CloudFront signed cookies are a method to control who can access your content.** When a user authenticates and is verified as an enrolled student, the application can set a cookie in the student's browser. The cookie contains the same information that can be included in a signed URL but applies to multiple files in one or multiple directories.
> 
> 
> Lambda@Edge is a feature of Amazon CloudFront that lets you run code closer to users of your application, which improves performance and reduces latency. Lambda@Edge runs code in response to events generated by the Amazon CloudFront.
> 
> You simply upload your code to AWS Lambda, and it takes care of everything required to run and scale your code with high availability at an AWS location closest to your end user.
> 
> In this case Lambda@Edge can compress the files before they are sent to users which will reduce data egress costs.
> 
> **Amazon Macie is a security service that uses machine learning to automatically discover, classify, and protect sensitive data like PHI.** An Amazon EventBridge rule can be created to filter specific event types from Macie findings. When Macie identifies PHI in the S3 bucket, the EventBridge rule triggers an Amazon SES notification to the compliance team.
> 
> **CORRECT: **"Use Amazon Macie. Create an Amazon EventBridge rule to filter the ‘SensitiveData:S3Object/Health’ event type from Macie findings and trigger an Amazon Simple Email Service (Amazon SES) notification to the compliance team" is the correct answer (as explained above.)
> 
> 
> ![](images/finalize-aws-33.png)

> [!note]+ **Security**
> TCP/realtime should use Accelator instead of CloudFront
> 
> AWS Shield is enabled by default
> 
> AWS Config is a service that enables you to assess, audit, and evaluate the configurations of your AWS resources
> 
> To specify permissions for a specific task on Amazon ECS you should use IAM Roles for Tasks. The permissions policy can be applied to tasks when creating the task definition, or by using an IAM task role override using the AWS CLI or SDKs. The *taskRoleAr*n parameter is used to specify the policy.
> 
> The *AmazonECSTaskExecutionRolePolicy* policy is the Task Execution IAM Role. This is used by the container agent to be able to pull container images, write log file etc.
> 
> Secrets manager supports Autorotation unlike Parameter store.
> 
> AWS Organizations provides policy-based management for multiple AWS accounts. With Organizations, you can create member accounts that are part of your organization and centrally manage your accounts.
> 
> AWS Directory Service allows you to connect your AWS resources with an existing on-premises Microsoft Active Directory or to set up a new, stand-alone directory in the AWS Cloud. AWS Identity Center makes it easy to centrally manage access to multiple AWS accounts and business applications and provide users with single sign-on access to all their assigned accounts and applications from one place.
> 
> The AWS Network Firewall is a managed service that makes it easy to deploy essential network protections for all your Amazon Virtual Private Clouds, and you can then use domain list rules to block HTTP or HTTPS traffic to domains identified as low-reputation, or that are known or suspected to be associated with malware or botnets.
> 
> **CORRECT: **"Configure the route table for the private subnet so that it routes the outbound traffic to an AWS Network Firewall firewall then configure domain list rule groups" is the correct answer (as explained above.)
> 
> **IAM roles should be used in place of storing credentials on Amazon EC2 instances.** This is the most secure way to provide permissions to EC2 as no credentials are stored and short-lived credentials are obtained using AWS STS. Additionally, the policy attached to the role should provide least privilege permissions.
> 
> You can use two types of VPC endpoints to access Amazon S3: *gateway endpoints* and *interface endpoints* (using AWS PrivateLink). A *gateway endpoint* is a gateway that you specify in your route table to access Amazon S3 from your VPC over the AWS network. *Interface endpoints* extend the functionality of gateway endpoints by using private IP addresses to route requests to Amazon S3 from within your VPC, on premises, or from a VPC in another AWS Region using VPC peering or AWS Transit Gateway.
> 
> Using an Interface endpoint to grant access to your S3 bucket from your EC2 instance is a safe and reliable way of traversing the AWS Global Backbone, instead of moving data over the public internet. Adding a resource policy to only allow the EC2 instance IAM role will lockdown the access to this EC2 instance only.
> 
> The AWS Web Application Firewall (WAF) is available on the Application Load Balancer (ALB). You can use AWS WAF directly on Application Load Balancers (both internal and external) in a VPC to protect your websites and web services.
> 
> Network Firewall** is a stateful, managed network firewall and intrusion detection and prevention service for your virtual private cloud (VPC) that you created in Amazon Virtual Private Cloud (Amazon VPC). With Network Firewall, you can filter traffic at the perimeter of your VPC. This includes filtering traffic going to and coming from an internet gateway, NAT gateway, or over VPN or AWS Direct Connect.
> 
> C**annot use AWS WAF with a Classic Load Balancer , NLB**
> 
> ![](images/finalize-aws-02.jpeg)
> 
> ![](images/finalize-aws-34.png)
> 
> ![](images/finalize-aws-32.png)
> 
> ![](images/finalize-aws-31.png)
> 
> **Shield** is used to protect against **DDoS attacks.**
> 
> ![](images/finalize-aws-30.png)
> 
> ![](images/finalize-aws-29.png)
> 
> ![](images/finalize-aws-20.png)

> [!note]+ **Networking**
> 
> **INCORRECT:** "Implement Amazon CloudFront and cache the content at Edge Locations" is incorrect. **CloudFront is good for getting media closer to users but in this case we’re trying to improve performance within the data center moving data from S3 to the media catalog server.**
> 
> You can use** VPC Flow Logs** to **capture detailed information** about the **traffic** going to and from your **Elastic Load Balancer**. Create a flow log for each network interface for your load balancer. There is one network interface per load balancer subnet.
> 
>  
> 
> **Enhanced networking **provides higher bandwidth, **higher packet-per-second (PPS) **performance, and consistently lower inter-instance latencies. If your packets-per-second rate appears to have reached its ceiling, you should consider moving to enhanced networking because you have likely reached the upper thresholds of the VIF driver. It is only available for certain instance types and only supported in VPC. You must also launch an HVM AMI with the appropriate drivers.
> 
> A gateway VPC endpoint can be used to access an Amazon S3 bucket using private IP addresses. To further secure the solution an S3 bucket policy can be created that restricts access to the VPC endpoint so connections cannot be made to the bucket from other source
> 
> **An Internet gateway is a horizontally scaled, redundant, and highly available VPC component that allows communication between your VPC and the Internet.**
> 
> An Internet gateway serves two purposes: to provide a target in your VPC route tables for internet-routable traffic and to perform network address translation (NAT) for instances that have been assigned public IPv4 addresses.
> 
> An Internet gateway supports IPv4 and IPv6 traffic. It does not cause availability risks or bandwidth constraints on your network traffic.
> 
> **AWS Direct Connect is a private connection between your data center and an AWS VPC.It is not used from one VPC to another**.
> 
> **AWS Global Accelerator** is used for i**mproving availability and performance for Amazon EC2 instances or Elastic Load Balancers (ALB and NLB)**. It is **NOT used for improving Amazon S3 performance.**
> 
> A NAT gateway is used for **outbound** **traffic** not inbound traffic and cannot make the application available to internet-based clients.
> 
> ![](images/finalize-aws-23.png)
> 
> ![](images/finalize-aws-15.png)
> 
> ![](images/finalize-aws-09.png)

> [!note]+ **Monitoring**
> **CloudTrail logs** are **stored** natively within an **S3** bucket , which can then be **easily integrated with Amazon QuickSight.** Amazon QuickSight is a data visualization tool which will show any IAM permissions-related Access Denied errors and Unauthorized errors.
> 
> There is no **SwapUsage metric in CloudWatch**. **All memory metrics must be custom metrics.**
> 
> Below is the sequence for sharing the dashboard from Cloud watch console.
> 
> CloudWatch > Dashboard > Select your board > Share Dashboard>Share your dashboard and require a username and password>Enter mail address
> 
> You can share your CloudWatch dashboards with people who do not have direct access to your AWS account. This enables you to share dashboards across teams, with stakeholders, and with people external to your organization. You can even display dashboards on big screens in team areas or embed them in Wikis and other webpages.
> 
> You can configure a CloudWatch Logs log group to stream data it receives to your Amazon OpenSearch Service cluster in near real-time through a CloudWatch Logs subscription. This is the solution that requires the least operational overhead. Subscription filters can also be created for Kinesis, Kinesis Data Firehose, and AWS Lambda.
> 
> 
> 
> 

# AWS EC2 instance types

### Security group:

- All inbound traffic is **blocked **by default
-  All outbound traffic is **authorized **by default

NOTE:
-  one Placement group is only for a single AZ
- **out-of-the-box metrics for EC2** – the disk ( read/writes ), CPU Utilization, network (high level) for memory utilization, etc, custom metrics need to be set up

- The EC2 instance launched from the oldest launch configuration will be terminated first in ASG

Get EC2’s enhanced network capabilities through Elastic Network Adapter ( ENA ).
Elastic Fabric Adapter ( EFA ) is similar to ENA with OS bypass functionality.
In the Windows instance, only ENA is supported. If you attach EFA, it will act as ENA.

| EC2 Instance Type | Description | Trick to Remember |
| --- | --- | --- |
| On-Demand Instances | Pay as you go | No commitment, like buying something at full price |
| Reserved Instances | Upfront payment for discounted hourly rates<br><br>Unused Standard Reserved Instances can later be sold at the Reserved Instance Marketplace.<br><br>Convertible Reserved Instances allow you to exchange for another convertible reserved instance of a different instance family. | Commitment to a lower price, like buying something in bulk |
| Spot Instances | Bid on unused EC2 capacity | Cheapest, but not always available, like a clearance sale |
| Dedicated Hosts | Physical server for your use | Maximum control and security, like renting a private room |
| dedicated instances | no customers will share your hardware |   |

different placement groups and their characteristics:

| Placement Group | Description | Limitations |
| --- | --- | --- |
| Cluster | Clusters instances into a low-latency group in a single Availability Zone | No instances can span across multiple AZs |
| Spread | Spreads instances across underlying hardware, limiting to a **maximum of 7 instances** per group per AZ | Instances are spread across different racks for higher fault tolerance |
| Partition | Spreads instances across many different partitions within an AZ, allowing scaling to hundreds of EC2 instances per group | Suitable for applications like Hadoop, Cassandra, and Kafka, which rely on different sets of racks for distributed processing |

different types of EBS volumes:

| EBS Volume Type | Description | Use Cases |
| --- | --- | --- |
| gp2 | General purpose SSD volume that balances price and performance for a wide variety of workloads | Suitable for most general-purpose applications and workloads |
| gp3 | General purpose SSD volume with enhanced performance and lower cost compared to gp2 | Suitable for workloads that require higher baseline performance and can benefit from cost optimization |
| io1 | Highest-performance SSD volume designed for mission-critical low-latency or high-throughput workloads | Suitable for databases, critical applications, and workloads requiring the highest level of performance and durability |
| io2 | An enhanced version of io1 with higher durability, more IOPS per volume, and a better price-to-performance ratio | Suitable for high-performance databases, critical business applications, and IO-intensive workloads |
| st1 | Low-cost HDD volume designed for frequently accessed, throughput-intensive workloads | Suitable for big data, data warehousing, log processing, and streaming workloads that require high throughput |
| sc1 | Lowest-cost HDD volume designed for less frequently accessed workloads | Suitable for infrequent access workloads, large data sets, and scenarios where cost optimization is a priority |

**EBS Multi-Attach** in the io1/io2 family allows multiple EC2 instances in the same AZ to concurrently read and write to the same high-performance volume, enabling **higher application availability for clustered Linux applications** (e.g., Teradata), supporting up to 16 EC2 instances, and requiring a cluster-aware file system.

**RAID 0:** Improve **performance**/throughput of storage volumes
**RAID 1:** Improve **data availability** by mirroring data in multiple volumes for critical applications

### **EFS:**

- EFS only works with Linux ( POSIX )

storage classes and their characteristics for EFS:

| Storage Class | Description | Use Cases |
| --- | --- | --- |
| Standard | Designed for frequently accessed files, offers **high availability** and durability with multi-AZ deployment | Suitable for production workloads and applications that require high performance and availability |
| Infrequent Access (EFS-IA) | Provides cost-effective storage with lower retrieval costs, designed for **less frequently accessed** files | Suitable for files that are accessed infrequently, where cost optimization is a priority. Can be enabled with a Lifecycle Policy |

### Scalability

**Vertical**: increase the size of the instance

**Horizontal**: add multiple instances

# Load Balancers

| Load Balancer Type | Description | Trick to Remember |
| --- | --- | --- |
| Classic Load Balancer (CLB) | Legacy load balancer that routes traffic based on either **HTTP/HTTPS or TCP/SSL** protocols | "Classic" refers to the older generation load balancer, still available but not the latest |
| Application Load Balancer (ALB) | **Layer 7 **load balancer that operates at the application level, intelligently routing traffic based on content and providing advanced features<br><br>Protocols supported: HTTP1, HTTP2, gRPC<br><br>Also supports **weighted target groups routing **( similar to Route 53 weighted routing policy ) | Think of ALB as the "App-Level Balancer" that provides enhanced application-level routing and features |
| Network Load Balancer (NLB) | **Layer 4 ( TCP/UDP )**load balancer that operates at the transport layer, handling high volumes of traffic with ultra-low latency<br><br>**BYOIP **- Bring Your Own IP to use trusted IPs as Elastic IPs. So they are **whitelisted**. | "Network" emphasizes its focus on efficient network-level traffic balancing and low latency |
| Gateway Load Balancer (GWLB) | **Layer 3 ( IP packets )** New addition to AWS load balancers, providing centralized management and scaling for **3rd party virtual appliances** | Think of GWLB as the "Gateway Manager" that centralizes the management and scaling of virtual appliances |

The a**pplication Load balance**r can link to different **Target Groups** ( EC2s, Lambdas, ECS tasks, etc )

**Network LB** target groups include ( EC2s, IP addresses, ALBs ) 

**Cross Zone LB:** traffic is distributed across AZs **( Enabled by default only for ALB )**

**Without Cross Zone LB:** just distributed within AZ

**SNI ( Server Name Indication ) **solves the problem of loading multiple SSL certificates onto one web server (to serve multiple websites) -** it does not work for ClassicLB**

**Connection Draining – for CLB
Deregistration Delay – for ALB & NLB**
Time to complete “in-flight requests” while the instance is de-registering or unhealthy

**Values:** 1-3600s, default 300s, can be disabled

**Sticky Sessions:** Requests coming from a client are always redirected to the same instance based on a cookie. ( Works with ALB - layer 7 )

# Auto Scaling Types

After a scaling activity happens, you are in the **cooldown period** **(default 300 seconds)**
• During the cooldown period, the ASG will not launch or terminate additional
instances (to allow for metrics to stabilize)

| Scaling Type | Description | Trick to Remember |
| --- | --- | --- |
| Scheduled Scaling | Scaling is based on a **predefined schedule**, allowing you to set specific scaling actions at predetermined times. | "Scheduled" is like setting an alarm clock for your scaling actions. |
| Predictive Scaling | Scaling is based on **machine learning **algorithms and predictive analysis to anticipate demand and scale proactively. | "Predictive" means it uses smart algorithms to forecast and scale ahead of time, like predicting the weather for planning your activities. |
| Simple Scaling | Scaling is based on a single scaling policy that uses a **specific threshold** to trigger scale-in or scale-out actions.<br><br>NOTE: you need to wait for the cooldown period to complete before initiating additional scaling activities | "Simple" refers to a straightforward approach with a single threshold for scaling actions. |
| Step Scaling | Scaling is based on **multiple predefined scaling steps** that trigger based on different thresholds.<br><br>Keyword: **scaling adjustments** | Think of "Step" as taking incremental steps with different thresholds for scaling actions. |
| Target Tracking Scaling | Scaling is based on **a target value for a specific metric,** automatically adjusting the capacity to **maintain **the target value. | "Target Tracking" means continuously tracking and adjusting to a specific target metric value. |

# AWS Databases

| Service | AWS RDS | AWS Aurora | AWS ElastiCache |
| --- | --- | --- | --- |
| Description | Managed relational database service | MySQL and PostgreSQL-compatible database | **In-memory data store and cache service** |
| Database | Supports various relational databases: | MySQL and PostgreSQL-compatible engine | Supports two engines: |
| Engines | MySQL, PostgreSQL, Oracle, SQL Server, and MariaDB | with performance improvements<br><br>ACID Compliant | **Redis**: In-memory key-value store<br>**Memcached**: In-memory object caching engine |
| Scaling | Vertical scaling (CPU, memory, storage) | Horizontal scaling (automated storage) | Horizontal scaling (sharding) |
|   | Read replicas for read scalability |   |   |
| Availability | **Multi-AZ for high availability** | **Multi-AZ for high availability** | Replication for high availability |
|   | Automated backups and automated software patching<br><br>**Enable Multi-AZ failover** for disaster events<br><br>This happens when:<br>Loss of availability of primary AZ/storage failure on the primary | Automated backups and automated software patching | Backup and restore functionality |
| Performance | Provisioned IOPS and storage options | High-performance storage | **In-memory caching for faster access** |
|   | Enhanced monitoring and performance |   |   |
|   | insights |   |   |
| Use cases | **Web applications, **mobile apps, | **High-performance** applications, | **Caching frequently accessed data,** |
|   | e-commerce platforms, analytics, | SaaS applications | **session management** |
|   | and content management systems |   | Gaming Leaderboards |
| Backups | **1- 35 days** - automated<br><br>Unlimited days - manual snapshots | same | supports backups |
| Additional: | No downtime to convert from single AZ to multi-AZ<br><br>**RDS Proxy: **Pool DB connections for load balancing<br><br>Enforce** IAM Authentication for DB** and securely store credentials in AWS **Secrets Manager<br><br>Enable Enhanced Monitoring **in RDS for additional metrics like data on threads, processes, etc<br><br>in Multi-AZ, If RDS primary instance fails, **CNAME is switched** from primary to standby instance | - **Reader **endpoints ( for read load balancing )<br>- **Writer **endpoint ( to write to master )<br>- **Custom **endpoints ( Run analytical queries on specific replicas)<br><br>**More Types:**<br>- Aurora Serverless<br>- Aurora Multi-Master<br>- Aurora Global DB ( across regions for low latency and high availability-   **RPO=1s RTO ≤1min** )<br>- Aurora ML<br><br>Supports **database cloning<br><br>**Supports native functions/procedures that trigger lambdas<br><br>Supports highly transactional workloads **OLTP<br><br>If you do not have an Aurora replica AND In case of primary failure, **Aurora creates a new DB instance in the same AZ as the original instance and is done on a best-effort basis | **Security using Redis AUTH**<br><br>Sets password or token during cluster creation |

More databases

| Database | Explanation |
| --- | --- |
| Amazon DocumentDB | Like MongoDB, but on AWS |
| Amazon Neptune | Fully managed graph database |
| Amazon Keyspaces (for Apache Cassandra) | Cassandra is an open-source **NoSQL **distributed database<br><br>Keyspaces is  **managed Apache Cassandra**-compatible database service<br><br>Use cases: store IoT devices info, time-series data |
| Amazon QLDB | QLDB stands for **”Quantum Ledger Database”**<br>A ledger is a book recording financial transactions<br><br>Use case: Crypto transactions |
| Amazon Timestream | Fully managed, fast, scalable, serverless **time series database<br><br>**Use cases: IoT apps, operational applications, real-time analytics |

# AWS Route 53 routing types

| Record Type | Description | Trick to Remember |
| --- | --- | --- |
| A | Maps a domain to an IPv4 address. | "A" for Address, mapping to **IPv4.** |
| AAAA | Maps a domain to an IPv6 address. | "AAAA" for **IPv6, **with each 'A' representing a group of hexadecimal digits in the address. |
| CNAME | Creates an alias that points to another domain name. | "CNAME" for creating a **Canonical NAME** alias. |
| NS | Specifies the authoritative name servers for the domain. | "NS" for** Name Servers**, indicating the authoritative servers. |

|   | Description | Limitations/Features |
| --- | --- | --- |
| CNAME | Points a hostname to **any other hostname.** | - **Only for non-root domains** (e.g., [something.mydomain.com](http://something.mydomain.com/)) |
|   |   | - Enables aliasing to any hostname (e.g., [app.mydomain.com](http://app.mydomain.com/) => [blabla.anything.com](http://blabla.anything.com/)) |
| Alias | Points a hostname to an** AWS Resource.** | - **Works for the root domain** and non-root domain (e.g., [mydomain.com](http://mydomain.com/)) |
|   |   | - Free of charge |
|   |   | - Includes native health checks |
|   |   | can be used for **(Zone Apex)**, e.g.:<br>[example.com](http://example.com/) |
|   |   | **Can’t set TTL<br>Can’t set the target as EC2 DNS ** |

AWS Route 53 routing policies:

| Route 53 Routing Policy | Description | Example/Trick |
| --- | --- | --- |
| Simple Routing | Used when you have a single resource that performs the function for your domain. It responds to DNS queries with the **same IP address for all requests.** | Think of it as a simple, **straightforward **route where all traffic follows the same path. |
| Weighted Routing | **Distributes traffic across multiple resources based on assigned weights**. Useful for conducting A/B testing or gradually rolling out new deployments. | Imagine **assigning weights** to different options like balancing weights on a scale. |
| Latency Routing | Routes traffic to the resource with the **lowest latency for the end user**. Ideal for applications where reducing latency is a critical factor. | Think of it as choosing the route with the least traffic or the shortest distance for faster response times. |
| Failover Routing | Provides an **active-passive** configuration, routing traffic to a standby resource **if the primary one fails**. Enables high availability and fault tolerance. | Think of it as having a **backup plan** where traffic is automatically rerouted if the primary resource fails. |
| Geolocation Routing | Directs traffic based on the **geographic location of the user.** Helpful for delivering **localized **content or customizing user experience by region. | Imagine routing traffic based on where the user is located on a global map, directing them to the **closest **or most relevant resource. |
| Geoproximity Routing (Traffic Flow Only) | Routes traffic based on the geographic location of the user **and resources**, taking network latency and **user-defined bias **into account.<br><br>Example: when a larger portion of traffic should be routed to some region for example ( bias ) | Visualize drawing a proximity circle on a map, considering **both distance and network performance** to determine the best routing decision. |
| Multivalue Answer Routing | Returns **multiple healthy records** selected at **random **to distribute traffic across multiple resources, improving availability and fault tolerance. | Think of it as having multiple options and randomly picking one each time, spreading the traffic load across multiple resources. |
| Weighted Multivalue Answer Routing | Combines weighted routing with multivalue answer routing, allowing you to assign different weights to each resource. | Combine the concepts of assigning weights to multiple options and randomly selecting among them to distribute traffic accordingly. |

# AWS S3

### Tiers

| S3 Tier | Description | Access | Trick to Remember |
| --- | --- | --- | --- |
| S3 Standard | **General-purpose storage** with high durability, availability, and performance, suitable for frequently accessed data | Frequent | The standard go-to option |
| S3 Intelligent-Tiering | **Automatically moves objects** between two tiers (frequent access and infrequent access) based on changing access patterns, optimizing costs | Frequent/Infrequent | The smart assistant moves things around |
| S3 Standard-Infrequent Access (S3 Standard-IA) | For long-lived, but **less frequently accessed data**, with lower retrieval fees and higher per-GB storage cost | Infrequent | Storage option for things you don't use all the time |
| S3 One Zone-Infrequent Access (S3 One Zone-IA) | Same as S3 Standard-IA, but stores data in a **single availability zone**, reducing costs but increasing the risk of data loss | Infrequent | A cheaper option that comes with some added risk |
| S3 Glacier<br><br>Instant and Flexible retreival | For data archiving and **long-term storage**, with retrieval times ranging from minutes to hours, and lower storage costs<br><br>**min storage 90 days** | Infrequent | Storage option for things you don't need to access very often, but still want to keep around for a long time |
| S3 Glacier Deep Archive | Similar to S3 Glacier, but with retrieval times ranging from **hours to days**, and the lowest storage costs<br><br>**min storage 180 days** | Infrequent | Storage option for things you want to keep around for a really long time, but don't need to access very often |

**Note:** Before you transfer data from S3 standard to S3 IA, you must store them in s3 standard for at least 30 days

S3 can handle up to **3500 PUT requests/sec** and **5500 GET requests/second**

**More S3 features**

| Feature | Explanation |
| --- | --- |
| AWS S3 Replication | **CRR **(Cross Region Replication) - Versioning should be enabled; no chaining allowed |
|   | **SRR **(Same Region Replication) - Versioning should be enabled; no chaining allowed |
| Multi-Part Upload | Recommended for files > 100MB; must use for files > **5GB**; can help **parallelize **uploads (speed up transfers) |
| S3 Transfer Acceleration | Increase transfer speed by **transferring **files to an AWS **edge location**; compatible with the multi-part upload |
| S3 Byte-Range Fetches | **Parallelize GETs** by requesting specific byte ranges; better **resilience **in case of failures |
| S3 Select & Glacier Select | Retrieve fewer data using **SQL **by performing **server-side filtering**; can filter by rows & columns; less network transfer, less CPU cost client-side |
| S3 Batch Operations | Perform **bulk operations **on **existing **S3 objects with a single request.<br>ex: Encrypt un-encrypted objects |

**S3 encryption types**
| S3 Encryption Type | Use Case | Trick to Remember |
| --- | --- | --- |
| SSE-S3 | Server-side encryption using S3-managed keys ( AES-256 )<br><br>*x-amz-server-side-encryption *header must be used | The encryption is managed by S3, so it's easy to use |
| SSE-KMS | Server-side encryption using KMS-managed keys<br><br>If you use SSE-KMS, you may be impacted by the KMS limits | The encryption is managed by KMS, providing more control and security |
| SSE-C | Server-side encryption using customer-provided keys<br><br>HTTPS must be used | The encryption is managed by the customer, providing maximum control and security |
| Client-Side Encryption | Client-side encryption before uploading to S3 | The encryption is done on the client side, providing additional security |
| In transit Encryption<br>( SSL/TLS)  | HTTP Endpoint – non-encrypted<br>HTTPS Endpoint – encryption in flight<br><br>Force Encryption in Transit using<br>**aws:SecureTransport ** set to true in the bucket policy | - |

| Concepts | Explanation |
| --- | --- |
| CORS / Cross-Origin Resource Sharing | If a client makes a **cross-origin request** on our S3 bucket, we need to enable the correct CORS headers.<br>The requests won’t be fulfilled unless the other origin allows for the requests, using CORS Headers (example: Access-Control-Allow-Origin). |
| S3 MFA Delete | Force users to generate a code on a device (usually a mobile phone or hardware) before doing important operations on S3 like deleting an object.<br>**Versioning must be enabled** for this! |
| S3 Access Logs | For **audit **purposes, you may want to log all access to S3 buckets. Any request made to S3, from any account, authorized or denied, will be logged into another S3 bucket. |
| S3 Pre-signed URL | Users given a pre-signed URL inherit the **permissions of the user that generated the URL** for GET / PUT. |
| S3 Glacier Vault Lock | Adopt a **WORM **(Write Once Read Many) model, for compliance and data retention. |
| S3 Object Lock | Block an object version for a **specific amount of time.**<br><br>Retention modes:<br> - **Compliance**: Object versions can't be overwritten or deleted by any user, including the root user.<br>- **Governance**: Most users can't overwrite or delete an object version or alter its lock settings, some can.<br><br>**Legal Hold:**  Protect the object indefinitely, independent from the retention period (`s3:PutObjectLegalHold` IAM permission). |
| Access Points | To simplify security management. Has own DNS name.<br>Can also have **VPC origin** to access it only from within VPC |
| S3 Lambda | Use AWS Lambda Functions to<br>change the object **before it is<br>retrieved** by the caller application<br>use case: data format conversion |

    Note: if you want to host the static website in S3, the bucket name must be the same as the domain name. Example: **hello.example.com** is the domain, the bucket name must be the same.
    # AWS CloudFront

| Concept | Explanation | Misc notes |
| --- | --- | --- |
| Cloudfront origin  | S3 Bucket<br>or<br>Custom origin ( HTTP ) | OAI ( origin access identity ) for access/security but the new one is OAC ( Origin Access Control ) |
| CloudFront Geo Restriction | You can restrict who can access your distribution with **Allowlist **and **Blocklist **countries | use case: copyright laws |
| TTL  | In **case **you **update the back-end**<br>origin, CloudFront doesn’t know<br>about it and will only get the<br>refreshed content after the TTL has expired | So, can manually do cache validation |

	- Improves performance for both cacheable content (such as images and videos)
	-  Dynamic content (such as API acceleration and dynamic site delivery)
	-  Content is served at the edge
	- When using Cloudfront, for member-only content access features, can use **signed cookies ( for multiple files ) and Signed URLs for individual objects.**

**AWS Global Accelerator**
	- Leverage the AWS internal network to route your application
	- Two **AnycastIP** are created for your application
	- Improves performance for a wide range of applications over TCP or UDP
	- Good fit for non-HTTP use cases, such as gaming (UDP), IoT (MQTT), or Voice over IP
	- Good for HTTP use cases that require **static IP** addresses
	- Good for HTTP use cases that require deterministic, fast regional failover
	- Not affected by the client's** DNS caching ( because anycast/static IPs )**
    **NOTE:** 
	- Unicast IP: one server holds one IP address
	- Anycast IP: all servers hold the same IP address and the client is routed to the nearest one

# AWS Snow Family

| Features | Snowcone | Snowball Edge | Snowmobile |
| --- | --- | --- | --- |
| Storage Capacity | 8 TB (4 TB usable) HDD / 14TB SSD | 80 TB usable HDD | Exabytes (100 PB) |
| Migration Size | Up to 8 TB, online and offline | Up to 80 TB, offline | Up to exabytes, offline |
| DataSync agent | Pre-installed | - | - |
| Storage Clustering | Up to 5 nodes | Up to 10 nodes | - |

Trick to Remember: Snowcone is the smallest device with 8 TB (4 TB usable) HDD and a pre-installed DataSync agent. Snowball Edge offers a larger storage capacity of 80 TB usable HDD and supports storage clustering with up to 10 nodes. Snowmobile is designed for massive data migrations, handling exabytes of data offline.

**Note: **you cannot directly transfer data from Snowball to S3 Glacier. You need to use the lifecycle policies of S3.

## Snow Family devices for edge computing:

| Snow Family Devices | Snowcone & Snowcone SSD | Snowball Edge - Compute Optimized | Snowball Edge - Storage Optimized |
| --- | --- | --- | --- |
| CPU | 2 CPUs | 104 vCPUs | Up to 40 vCPUs |
| Memory | 4 GB | 416 GiB | 80 GiB |
| Storage | - | 28 TB NVMe or 42 TB HDD | 80 TB |
| Optional GPU | - | Optional GPU | - |
| Object Storage Clustering | - | - | Available |
| EC2 Instance Support | Yes | Yes | Yes |
| AWS Lambda Support | Yes | Yes | Yes |
| Long-term Deployment | 1 and 3 years pricing | 1 and 3 years pricing | 1 and 3 years pricing |

# AWS Storage Summary

Here's a two-column table summarizing different AWS storage and data transfer services:

| Service | Description | Trick to Remember |
| --- | --- | --- |
| S3 | Object Storage | S3: giant bucket in the cloud for storing and retrieving any amount of data from anywhere on the web. |
| S3 Glacier | Object Archival | S3 Glacier: low-cost storage service for data archiving and long-term backup. |
| EBS volumes | Network storage for one EC2 instance at a time | EBS: virtual hard drive attached to EC2 instance. |
| Instance Storage | Physical storage for your EC2 instance (high IOPS) | Instance storage: temporary, high IOPS, low-latency performance for high-speed local storage. |
| EFS | Network File System for Linux instances, **POSIX **filesystem | EFS: shared file system in the cloud for multiple EC2 instances simultaneously. |
| FSx for Windows | Network File System for Windows servers<br>Protocols: **SMB and NTFS** | FSx for Windows: shared file system in the cloud for multiple Windows EC2 instances simultaneously. |
| FSx for Lustre | High-Performance Computing **HPC Linux **file system<br><br>Integrates seamlessly with S3<br><br>Note: can use this for hot storage and use S3 for cold storage | Can be used from on-premise servers |
| FSx for NetApp ONTAP | High OS Compatibility<br>NFS, SMB, **iSCSI **protocol | FSx for NetApp ONTAP: enterprise file storage service that supports multiple file protocols. |
| FSx for OpenZFS | Managed ZFS file system | managed file system based on ZFS technology that provides advanced data protection, storage efficiency, and performance tuning features. |
| Storage Gateway | **S3 File Gateway:** **NFS **and **SMB<br>**<br>**FSx File Gateway:** Native access to Amazon FSx for Windows File Server<br><br>**Volume Gateway**: Block storage backed by EBS (cache & stored) - **iSCSI **protocol<br><br>**Tape Gateway: **backup processes using physical tapes - iSCSI protocol | Storage Gateway: hybrid cloud storage service that bridges on-premises environment and AWS cloud storage. |
| Transfer Family | FTP, FTPS, and SFTP interface on top of Amazon S3 or Amazon EFS<br><br>**Use case:** company wants to use SFTP file transfer in uploading business-critical documents | Transfer Family:** fully managed service **to transfer files over the internet, into and out of S3 |
| DataSync | Schedule data sync from **on-premises to AWS, **or **AWS to AWS**<br>A l**arge amount of Data<br><br>**Can directly move data from **on-premises to S3 Glacier<br><br>**Can sync with** S3/EFS/FSx** | DataSync: fully managed service to **automate **and **accelerate **data transfer.<br> |
| Snowcone / Snowball / Snowmobile | Physical data transfer devices for moving large amounts of data to the cloud | Snowcone, Snowball, and Snowmobile: physical devices to transfer large amounts of data to and from AWS cloud storage. |
| Database | Specific workloads with indexing and querying | AWS database services: specialized tools for storing and retrieving data in specific formats and structures. |

# AWS Messaging

**SQS**

| Concept | Explanation |
| --- | --- |
| Message retention | 4-14 days ( default is 4 days ) |
| Process | Poll-consume-delete |
| Message Visibility Timeout | After a message is polled by a consumer, it becomes invisible to other consumers<br>• By **default**, the “message visibility timeout” is **30 seconds **( so if not processed within this time, it is processed twice! )<br><br>- If visibility timeout is **high **(hours), and the consumer crashes, re-processing will take time<br>- If visibility timeout is **too low **(seconds), we may get duplicates |
| Long polling | When a consumer requests messages from the queue, it can optionally “wait” for messages to<br>arrive if there are none in the queue<br><br>***ReceiveMessageWaitTimeSeconds *****>0** |
| FIFO Queue | Preserves order of messages<br>Exactly-once sending<br><br>name of the queue ends with **.fifo<br>throughput:**<br>300msg/s without batching<br>3000msgs/s with batching<br><br>can’t directly convert normal queue to FIFO queue |
| Dead Letter Queue (DLQ ) | Actual SQS queue set for sending undeliverable messages. Recommended to set 14 day of the retention period (max) |

**SNS**

| Concept | Explanation |
| --- | --- |
| Process | Pub-Sub |
| Fan Out | One SNS topic and multiple SQS queues subscribe to this<br>Also works cross-region |
| FIFO topic | Preserves order<br>prevents duplication<br><br>name ends with .fifo. can only have FIFO queues as subscribers |
| Message Filtering | Add a filter policy to filter messages sent to SNS topic subscriptions  |

**Kinesis**

| Service | Functionality | Notes |
| --- | --- | --- |
| Kinesis Data Streams | - Capture data streams | 1-365 days retention<br>Capacity mode: Provisioned and On demand  |
|   | - Process data streams | Ingest real-time at scale |
|   | - Store data streams |   |
| Kinesis Data Firehose | - Load data streams into AWS data stores<br><br>**Serverless** | Load streaming data to S3, redshift, etc<br>Fully managed, near real-time |
| Kinesis Data Analytics | - Analyze data streams with SQL or Apache Flink |   |
| Kinesis Video Streams | - Capture video streams |   |
|   | - Process video streams |   |
|   | - Store video streams |   |

# AWS Container Based

| Service | Explanation |
| --- | --- |
| ECS | Amazon's container orchestration service for running and managing Docker containers.<br><br>Only supports role-based policies<br>does NOT support resource-based policies |
| EKS | Amazon's managed Kubernetes service for deploying and scaling containerized applications. |
| ECR | Amazon's Docker container registry service for storing and deploying container images. |

Amazon EKS supports using AWS KMS keys for envelope encryption of Kubernetes secrets. To meet the requirement of encrypting Kubernetes Secrets at rest, we can use a customer managed AWS KMS key and enable secrets encryption while creating or updating an EKS cluster.

# AWS Serverless

| Service/Concept | Explanation |
| --- | --- |
| Lambda | Memory allocation: 128 MB – 10GB (1 MB increments)<br>• Maximum execution time: 900 seconds (15 minutes)<br>• Environment variables (4 KB)<br>• Disk capacity in the “function container” (in /tmp): 512 MB to 10GB<br>• Concurrency executions: 1000 (can be increased)<br><br>By default, your Lambda function is<br>launched **outside your own VPC<br><br>VPC-enabled lambdas can’t access anything. Network settings necessary<br><br>Encryption of ENV variables **is not by default. You need to enable encryption using KMS<br><br>**Lambda Layer** for reusable code across lambdas |
| Lambda@Edge | Many modern applications **execute **some form of** logic at the edge<br><br>**written in** NodeJS or Python<br><br>Viewer Request/Response<br>Origin Request/Response** |
| CloudFront Functions | Lightweight functions are written in **JavaScript**<br>• For **high-scale, latency-sensitive **CDN customizations<br><br>**Viewer Request/Response** |
| DynamoDB | **NoSQL**<br>Fully managed, highly available with replication across multiple AZs<br><br>Rapidly **evolve schemas<br><br>PITR 35 days **( manual backup retention unlimited )<br><br>To increase DB performance by distributing workload: Use partition keys with **high-cardinality** attributes, which have a **large number of distinct values for each item<br><br>ACID compliant** |
| DynamoDB Accelerator (DAX) | Fully-managed, highly available, seamless **in-memory cache** for DynamoDB<br>• Help solve read congestion by caching<br>• **Microseconds latency** for cached data |
| DynamoDB – Stream Processing | Ordered stream of **item-level modifications **(create/update/delete) in a table<br><br>**Invoke AWS Lambda** on changes<br>Works only on already present items<br><br> |
| DynaoDB global tables | Make a DynamoDB table accessible with low latency in **multiple-regions**<br>**Active-Active** replication<br><br>Enabling DynamoDB streams are prerequisite |
| AWS API Gateway | **Scalable APIs**<br>also supports **WebSockets**<br><br>link to Lambda/HTTP/AWS Service<br><br>Types:<br>Edge-Optimized ( default )<br>Regional ( clients within the region )<br>Private ( accessed with only VPC endpoint ENI ) |
| AWS Step Functions | Build a **serverless visual workflow** to<br>orchestrate your Lambda functions<br><br>( old: simple workflow service - SWF ) |
| Amazon Cognito | Give users an **identity **to interact with our web or mobile application<br><br>**Cognito vs IAM**: “hundreds of users”, ”mobile users”, “authenticate with SAML”<br><br>**Cognito User Pools:**<br>Sign-in functionality for app users.<br>Integrate with API Gateway & Application Load Balancer<br><br>**Cognito Identity Pools (Federated Identities)**<br>Get identities for “users” so they obtain temporary AWS credentials |
| Elastic beanstalk | Developer-centric way to deploy web applications without a lot of effort.<br><br>It is **not serverless** though! Beanstalk is free, but we need to pay for underlying instances. |

# AWS Analytics services

| AWS Data Analysis Service | Description |
| --- | --- |
| Amazon Athena | Interactive query service that allows you to **analyze data **in Amazon S3 using **SQL **queries.<br><br>**Serverless **query service<br>Exam Tip: analyze data in S3 using serverless SQL, using Athena<br><br>**Federated Query:** run a query on multiple types of databases  |
| Amazon QuickSight | **Business intelligence **(BI) service for visualizing and analyzing data with interactive dashboards. |
| Amazon Redshift | Fully-managed **data warehousing service** for analyzing large datasets using SQL and BI tools.<br><br>**OLAP:** OnLine Analytical Processing<br><br>( Don’t mix it up with OLTP, Aurora supports **OLTP** highly transactional workloads )<br><br>**vs Athena:** faster queries/joins/aggregations thanks to indexes<br><br>**Has own storage component**<br>Used for huge amounts of data<br><br>Use this when you already have a Redshift cluster. else use Athena |
| Redshift Spectrum | Query data that is **already in<br>S3 without loading it**<br>• Must have a Redshift cluster available to start the query |
| Amazon OpenSearch Service | successor to Amazon ElasticSearch. With OpenSearch, you can **search any field, even partially matches<br><br>**For ex: in DynamoDB, we can only search using primary key or indexes<br><br>Enable SQL plugin if needed |
| Amazon EMR <br>Elastic MapReduce | Managed **big data platform** for processing and analyzing large amounts of data using Apache **Hadoop**, Spark, and other frameworks.<br><br>Use cases: data processing, machine learning, web indexing, big data |
| Amazon QuickSight | Serverless machine learning-powered business intelligence service to create i**nteractive dashboards.  <br>**Use case:** Business Analytics** |
| Amazon Kinesis | Real-time streaming data service for collecting, processing, and analyzing streaming data. |
| AWS Glue | Fully-managed **extract, transform, and load (ETL)** service for preparing and transforming data.**<br><br>Serverless<br>**<br>Visual data preparation service that allows you to clean and normalize data for analytics and machine learning. |
| Kinesis Data Analytics (SQL application) | **Real-time analytics** on Kinesis Data Streams & Firehose using SQL |
| Kinesis Data Analytics for Apache Flink | Use **Flink **(Java, Scala or SQL) to process and analyze streaming data |
| Amazon Managed Streaming for Apache<br>Kafka (Amazon MSK) | Alternative to Amazon Kinesis. Fully managed Apache Kafka on AWS |
| AWS Data Pipeline | **Orchestration service **for automating the movement and transformation of data between different AWS services. |
| AWS Lake Formation | Service that simplifies the process of building, securing, and managing data lakes on AWS.<br><br>Stored in S3 |

# AWS Machine Learning Services

| AWS Service | Description |
| --- | --- |
| Rekognition | Service for image and **video analysis,** providing features such as **face detection**, labeling, and celebrity recognition. |
| Transcribe | **Automatic speech recognition** (ASR) service that converts **audio files into written text**, useful for generating subtitles or transcriptions. |
| Polly TTS | **Text-to-speech (TTS) service** that converts written text into lifelike speech in various languages and voices. |
| Translate | Neural machine **translation **service that provides fast and accurate language translations across different languages. |
| Lex | Service for building **conversational interfaces,** such as chatbots or conversational bots, using natural language understanding (NLU) capabilities. |
| Connect | Cloud-based contact center service that enables organizations to set up and manage **customer contact centers in the cloud.** |
| Comprehend | Natural language processing (**NLP**) service that can analyze and** extract insights from text,** such as sentiment analysis or keyphrase extraction. |
| Comprehend Medical | Detects and returns useful information in unstructured clinical text.<br>Uses NLP to detect **Protected Health Information (PHI)** |
| SageMaker | **Fully-managed machine learning (ML) service** that allows developers and data scientists to build, train, and deploy ML models at scale. |
| Forecast | Service for building **accurate time series forecasts** by leveraging machine learning techniques and automatic model optimization. |
| Kendra | **Fully managed document search service**<br>Machine learning-powered search service that enables organizations to build powerful search capabilities for their applications or websites. |
| Personalize | Service for delivering **real-time personalized recommendations** based on user behavior and preferences. |
| Textract | **Optical character recognition (OCR)** service that automatically detects and extracts text and data from documents, forms, and images. |

# AWS Audit and Monitoring

| Service | Description | Trick to Remember |
| --- | --- | --- |
| CloudWatch | Service for monitoring and collecting operational data in real time from AWS resources, applications, and services. It provides metrics, logs, and alarms to monitor performance and troubleshoot issues.<br><br>Sources: SDK, **CloudWatch Logs Agent ( install in EC2 ),** CloudWatch Unified Agent ( new version for additional metrics )<br><br>**CloudWatch Container Insights**<br>• ECS, EKS, Kubernetes on EC2, Fargate, needs agent for Kubernetes<br>• Metrics and logs<br>**CloudWatch Lambda Insights**<br>• Detailed metrics to troubleshoot serverless applications<br>**CloudWatch Contributors Insights**<br>• Find “Top-N” Contributors through CloudWatch Logs<br>**CloudWatch Application Insights**<br>• Automatic dashboard to troubleshoot your application and related AWS services<br><br>Note: can’t directly set CloudWatch Alarms to update the ECS task count for example. EventBridge is needed in between. | Think of it as watching over your cloud environment like a hawk. |
| CloudTrail | Service for** logging and auditing API activity across your AWS account**. It records and stores API calls, including who made the call, when it was made, and what resources were accessed. It enables governance, compliance, and security analysis.<br><br>Enable **CloudTrail Insights** to detect unusual activity in your account<br><br>Events are stored for **90 days** in CloudTrail ( for more use S3/Athena )<br><br>By default log files are encrypted with S3-Server Side Encryption ( SSE-S3 )<br><br>Event types:<br>**Management events: **events that modify AWS resources<br>**Data Events:** Events that modify data | Think of it as a trail of breadcrumbs that helps you track and analyze who did what in your AWS account. |
| AWS Config | Service for **assessing, auditing, and evaluating the configuration** of AWS resources. It provides a detailed view of the configuration changes and **compliance **status of resources over time, helping with compliance auditing, troubleshooting, and security analysis.<br><br>Solves:<br>- Is there unrestricted SSH access to my security groups?<br>• Do my buckets have any public access?<br>• How has my ALB configuration changed over time?<br><br>Config Rules – **Remediations **possible | Think of it as a detailed map of your AWS resources and their configurations that helps you maintain compliance and security. |
| AWS Artifact  | go-to, central resource for **compliance-related information** that matters to you. It provides on-demand access to AWS’ security and **compliance reports** and selects online agreements. Reports available in AWS Artifact include our Service Organization Control (SOC) reports, Payment Card Industry (PCI) reports etc | Someone asks to provide a compliance-related report to management, use AWS artifact  |

While CloudWatch focuses on **real-time monitoring** and performance data, CloudTrail is focused on auditing API activity and providing logs for governance and compliance. AWS Config, on the other hand, is more about tracking and evaluating the configuration changes of AWS resources for compliance and security purposes.

CloudTrail is a web service that records AWS API calls for your AWS account and delivers log files to an Amazon S3 bucket. The recorded information includes the identity of the user, the start time of the AWS API call, the source IP address, the request parameters, and the response elements returned by the service.

AWS Config tracks changes in the configuration of your AWS resources, and it regularly sends updated configuration details to an Amazon S3 bucket that you specify. For each resource type that AWS Config records, it sends a configuration history file every six hours. Use AWS Config to track configuration changes and AWS CloudTrail to record API calls

# **AWS Identity**

| Service | Explanation |
| --- | --- |
| AWS Oranizations | Allows to manage multiple AWS accounts<br>The main account is the management account<br>Other accounts are member accounts<br><br>**Security: Service Control Policies (SCP)**<br>• IAM policies applied to OU or Accounts to restrict Users and Roles |
| AWS IAM Identity Center | successor to AWS Single Sign-On<br><br>One login (single sign-on) for all your<br>• AWS accounts in AWS Organizations<br>• Business cloud applications (e.g., Salesforce, Box, Microsoft 365, …)<br>• SAML2.0-enabled applications<br>• EC2 Windows Instances |
| AWS Directory Services | **AWS Managed Microsoft AD**<br>• Create your own AD in AWS, manage users<br>locally, supports MFA<br>• Establish “trust” connections with your on-premises AD<br>Can use both on-premise and AWS ADs<br>**AD Connector**<br>• Directory Gateway (proxy) to redirect to on-premises AD, supports MFA<br>• Users are managed on the **on-premises AD only**<br>**Simple AD**<br>• AD-compatible managed directory on AWS<br>• Cannot be joined with on-premises AD<br>use when you don't have on-premise AD |
| AWS Control Tower | Easy way to set up and govern a secure and **compliant multi-account AWS environment based on best practices<br><br>Uses AWS Organization to create accounts<br><br>Preventive Guardrail – **using SCPs (e.g., Restrict Regions across all your accounts)**<br>Detective Guardrail – **using AWS Config (e.g., identify untagged resources) |
| AWS Security Token Service ( STS ) | Service to provide **trusted users with temporary security credentials** that can control access to your AWS resources |

# AWS Security

| AWS Security Service | Basic Information | Trick to Remember |
| --- | --- | --- |
| AWS KMS | **Key Management Service**, fully managed<br><br>Identical KMS keys in different AWS Regions that can be used interchangeably ( not global but just replicated ) | Default security in most services |
| SSM Parameter Store | **Secure storage for *****configuration *****and secrets**<br>• Optional Seamless Encryption using KMS<br>• Serverless, scalable, durable, easy SDK | Better for most cases. Keyword is **configuration** |
| AWS Secrets Manager | Safely stores and manages sensitive information, such as **API keys and database credentials.**<br><br>• Capability to force rotation of secrets every X days | Better for **RDS**, new service |
| AWS Certificate Manager | Easily provision, **manage and deploy TLS Certificates** | Create or Import certs. |
| AWS WAF | Protects web applications from common attacks like **SQL injection and XSS.**<br><br>**Layer 7<br>Rate-based rules for DDoS protection** / geo-match to** block countries<br><br>web Access Control List ( ACL ) **can be configured in this service**<br><br>**Does **not **support **NLB** | "WAF" sounds like "whiff," as in a protective shield against malicious web traffic. |
| AWS Shield | Provides **DDoS **protection for AWS resources.<br><br>**Shield Advanced **is **paid **service. If using multiple accounts, use consolidated billing to save costs! | "Shield" provides protection against DDoS attacks, acting as a protective shield for your applications and resources. |
| AWS Firewall Manager | Centrally **manages **AWS WAF **rules **across **multiple accounts** for consistent protection. | Think of Firewall Manager as the "manager" overseeing the centralized management of AWS WAF rules across multiple accounts. |
| Amazon GuardDuty | **Intelligent threat detection** service that continuously **monitors malicious **activity. | "GuardDuty" is like having a vigilant guard keeping watch and detecting any suspicious or malicious activities in your AWS environment. |
| AWS Inspector | **Assesses **the **security vulnerabilities **of **EC2 **instances and provides recommendations for remediation.<br><br>Also for container **images **and **lambda **functions | Imagine AWS Inspector as an "inspector" that thoroughly examines your instances, analyzing their security vulnerabilities and providing insights for remediation. |
| Amazon Macie | Automatically discovers, classifies, and **protects sensitive data** stored in AWS.<br><br>Macie helps identify and alert you to sensitive data, such as **personally identifiable information (PII)** | Think of "Macie" as your personal detective (Mystery Macie) uncovering and classifying sensitive data to ensure its protection. |
| AWS CloudHSM | Provides secure **hardware-based key storage and cryptographic operations.<br><br>physical device **and user maintenance required | "CloudHSM" provides a cloud-based Hardware Security Module, like a digital "Fort Knox" for storing and managing cryptographic keys. |
| AWS Network Firewall | Protect entire VPC<br>level 3 to level 7 | Uses GW load balancer, and protects whole VPC |

# AWS WAF vs. Shield vs. Firewall Manager

| Feature | AWS Web Application Firewall (WAF) | Shield | Firewall Manager |
| --- | --- | --- | --- |
| Description | Helps protect web applications from common attacks like SQL injection, cross-site scripting (XSS), and more. It works at the application layer (Layer 7) of the OSI model. | Provides DDoS (Distributed Denial of Service) protection for AWS resources. | Centrally manages AWS WAF rules across multiple accounts and resources to ensure consistent protection. |
| Use Cases | - Protecting web applications from known vulnerabilities and attacks.<br>- Defending against Layer 7 attacks like SQL injection, XSS, etc. | - Protecting against DDoS attacks.<br>- Safeguarding applications and data from volumetric, state-exhaustion, and application-layer attacks. | - Managing AWS WAF rules centrally across multiple accounts.<br>- Streamlining the administration of AWS WAF rules. |
| Integration | - Works in conjunction with Amazon CloudFront and Application Load Balancer (ALB) to provide protection at the edge.<br>- Supports integration with AWS Lambda for custom rules and actions. | - Integrated with other AWS services, such as Elastic Load Balancer (ELB), CloudFront, and Route 53.<br>- Can be enabled on individual resources or entire accounts. | - Integrates with AWS Organizations and AWS Config for multi-account, multi-region management.<br>- Works with AWS WAF and AWS Shield to provide comprehensive security. |
| Pricing | - Pay-as-you-go model based on the number of web requests and data processed by WAF rules.<br>- Pricing details can be found on the AWS WAF Pricing page. | - No additional cost for using Shield Standard.<br>- Additional charges apply for Shield Advanced for added features and protection. | - No additional cost for using Firewall Manager itself.<br>- Regular AWS WAF and AWS Shield charges apply for the associated resources. |
| Certification Relevance | Important for securing web applications, understanding different attack vectors, and implementing appropriate security measures. | Important for protecting against DDoS attacks, securing availability, and implementing resilience measures for AWS resources. | Understanding Firewall Manager is crucial for managing AWS WAF rules across multiple accounts in an enterprise environment. |

# AWS VPC

| AWS VPC Component | Summary | Trick to Remember |
| --- | --- | --- |
| CIDR | **IP range** assigned to the VPC.<br><br>WW.XX.YY.ZZ/32 => **one IP**<br>0.0.0.0/0 => **all IPs**<br>192.168.0.0/26 =>192.168.0.0 – 192.168.0.63 (64 IPs)<br><br>**(32-26)^2** | CIDR: "Create IP ranges." |
| VPC | **Virtual Private Cloud** that defines a list of IPv4 and IPv6 CIDR blocks. | VPC: "Virtual Private Cloud - the foundation of your network infrastructure in AWS." |
| Subnets | Tied to an Availability Zone (AZ) and defined by a CIDR block.<br><br>AWS **reserves 5 IP addresses** (first 4 & last 1) in each subnet, so when calculating the number of IP addresses needed, consider this | Subnets: "Slice and dice your VPC into smaller networks with unique CIDR blocks." |
| Internet Gateway | Provides IPv4 and IPv6 internet access at the VPC level.<br>**Connects VPC → Internet<br>One VPC can be attached to one IGW** | Internet Gateway: "The gateway to the World Wide Web for your VPC." |
| Route Tables | Edited to **add route**s from **subnets to **the **Internet Gateway **(IGW), VPC Peering Connections, VPC Endpoints, etc. | Route Tables: "Plot the paths to different destinations in your VPC network." |
| Bastion Host | **Public EC2 instance used to SSH into **and has SSH connectivity to EC2 instances in private subnets. | Bastion Host: "Your gateway to accessing private instances securely from the outside world." |
| NAT Instances | Provides internet access to EC2 instances in private subnets. Must be set up in a public subnet with the Source/Destination check disabled.<br><br>**Outdated<br>Supports port forwarding<br>Can be used as a bastion server** | NAT Instances: "The old guard of providing internet access to private instances." |
| NAT Gateway | **Managed by AWS**, provides scalable internet access to private EC2 instances** (IPv4 only)**.<br><br>**Single AZ**, create **multiple **NAT GW for **resiliency<br><br>no need for security groups<br>cannot be used as a bastion server** | NAT Gateway: "AWS takes care of scaling your NAT for IPv4 traffic." |
| Private DNS + Route 53 | Enables DNS Resolution and DNS Hostnames within the VPC. | Private DNS + Route 53: "Navigating the internal network with DNS magic." |
| NACL | **Stateless subnet rules** for inbound and outbound traffic, including ephemeral ports.<br><br>Default accepts everything ( but supports **allow/deny rules **). By default, the newly created NACL will **DENY **everything<br><br>The first rule drives the decision<br>ex: 100 has priority over 110<br><br>Clients connect to a defined port and expect a response on an **ephemeral port ( Linux 32768 – 60999)** | NACL: "Notorious Access Control List - blocking or allowing traffic at the subnet level." |
| Security Groups | **Stateful**, operate at the EC2 **instance level.**<br><br>Allows **allow **rules only ( no deny )<br>all rules are evaluated! | Security Groups: "Secure your instances with a virtual security force." |
| Reachability Analyzer | Performs **network connectivity testing** between AWS resources. | Reachability Analyzer: "Checking the paths and connections across your AWS network." |
| VPC Peering | **Connects two VPCs** with non-overlapping CIDR blocks in a non-transitive manner. | VPC Peering: "Bridging the gap between separate VPCs with overlapping interests." |
| VPC Endpoints | Provides **private access **to AWS services (S3, DynamoDB, CloudFormation, SSM) within a VPC.<br><br>Types:<br>Interface Endpoints ( ENI - private IP - paid ) are *preferred for on-premises*<br>**Gateway Endpoint** ( Provisions GW - free ) *preferred for all other cases<br><br>An e***ndpoint policy** is needed to set up these<br><br>**Note:** VPC endpoint is region specific. Use VPC peering to connect between VPCs in different regions | VPC Endpoints: "VIP access to AWS services from within your VPC." |
| VPC Flow Logs | Captures ACCEPT and REJECT traffic at the VPC, subnet, or ENI level, aiding in identifying attacks (can be analyzed using Athena or CloudWatch Logs). | VPC Flow Logs: "Flowing logs that help you catch and analyze suspicious traffic." |
| Site-to-Site VPN | Establishes a VPN connection **over the public internet between a customer gateway and a virtual private gateway ( AWS Side ).<br><br>** | Site-to-Site VPN: "Building a secure tunnel between your on-premises data center and the AWS cloud." |
| AWS VPN CloudHub | Establishes a hub-and-spoke VPN model to connect multiple sites. | AWS VPN CloudHub: "Connecting multiple sites to a central VPN hub in the cloud.” |

More concepts:

| AWS Service | Summary | Trick to Remember |
| --- | --- | --- |
| Direct Connect | Establishes a **direct private connection** to an AWS Direct Connect Location using a virtual private gateway on the VPC.<br><br>Resiliency:<br>**Better:** Multiple DX Connections<br>**Cost-effective: **DX + IPSec VPN with the same BGP prefix. DX preferred but switched if DX fails. | Direct Connect: "Directly connect to AWS through a private gateway." |
| Direct Connect Gateway | **Connects multiple VPCs** in different AWS regions through Direct Connect. ( But same AWS account ) | Direct Connect Gateway: "Gateway to connect multiple VPCs across regions through Direct Connect." |
| AWS PrivateLink | Enables private connectivity **between service and customer VPCs **without using VPC peering, public internet, NAT gateway, or route tables. Must be used with Network Load Balancer & ENI. | AWS PrivateLink: "Privately link services between VPCs without exposing them to the public internet." |
| ClassicLink | Privately connects EC2-Classic instances to a VPC. | ClassicLink: "Linking Classic instances privately to the modern VPC world." |
| Transit Gateway | Enables transitive peering connections for VPC, VPN, and Direct Connect. **( connect multiple VPCs )<br><br>IP Multicast supported **( not supported by any other AWS Service )<br><br>**ECMR **→ Equal Cost Multi-Path Routing is enabled to **scale throughput** using multiple VPN tunnels | Transit Gateway: "A gateway for seamless peering connections across VPCs, VPNs, and Direct Connect." |
| Traffic Mirroring | **Copies **network **traffic **from ENIs **for **further **analysis**. | Traffic Mirroring: "Mirroring network traffic for detailed analysis and monitoring." |
| IPv6 | Cannot be disabled. IPv4 and IPv6 is **dual-stack**-mode | Both enabled |
| Egress-only Internet Gateway | Provides **IPv6 **egress traffic for internet connectivity.<br><br>**Used for IPv6 only!<br>Route tables must be updated** | Egress-only Internet Gateway: "Gateway to connect your VPC to the IPv6 world for outbound traffic." |

# AWS Disaster Recovery/ Data Migration

| Concept | Description |
| --- | --- |
| RPO | Recovery Point Objective ( Latest point that can be recovered ) |
| RTO | Recovery Time Objective (The fastest time when something can be recovered ) |
| RTO slower to faster<br> | Backup and restore → Pilot Light → Warm Standby → Multi-Site<br>( faster is better ) |
| Backup and Restore | Snapshot and restore for example |
| Pilot Light | A small version of the app is always running in the cloud (the core of the app ) |
| Warm Standby | The full system is up and running but at a minimum size |
| Multi Site / Hot Site | Full Production Scale is running AWS and On-Premise |
| DMS ( Database Migration Service ) | Quickly and securely migrate databases to<br>AWS, resilient, self-healing<br>The source database **remains available**<br>during the migration<br>**Zero Downtime<br>Continuous Replication with CDC ( Change Data Capture )<br><br>Both DBs must be up and running!** |
| AWS Schema Conversion Tool (SCT) | **Convert **your Database’s **Schema **from one engine to another |
| AWS Backup | **Fully managed service **• Centrally manage and automate backups across AWS services |
| AWS Application Discovery Service | Plan migration projects by gathering information about **on-premises data centers** |
| AWS Application Migration Service (MGN) | **Lift-and-shift (rehost) **solution which simplifies migrating applications to AWS |

# Misc 

| Service | Description |
| --- | --- |
| AWS Batch | AWS **Batch **supports **multi-node parallel jobs,** which enables you to run single jobs that **span multiple EC2 **instances. With AWS Batch multi-node parallel jobs, you can run large-scale, tightly coupled, high performance computing applications and distributed GPU model training without the need to launch, configure, and manage Amazon EC2 resources directly. |
|   | Easily schedule jobs and launch EC2 instances accordingly. |
| AWS ParallelCluster | **Open-source cluster management** tool to deploy HPC on AWS. |
|   | Configure with text files. |
|   | Automate the creation of VPC, Subnet, cluster type, and instance types. |
|   | Ability to enable EFA on the cluster (improves network performance). |
| CloudFormation | Like terraform, manage **Infra-as-Code** |
| Amazon Simple Email Service (Amazon SES) | Fully managed service to **send emails securely, globally,** and at scale |
| Amazon Pinpoint | Scalable **2-way **(outbound/inbound) **marketing **communications service |
| Systems Manager – SSM Session Manager | Allows you to start a **secure shell on your EC2** and<br>on-premises servers<br><br>If there is SSM, it is managed instance. You can use **RunCommand **to configure them |
| Cost Explorer | Visualize, understand, and manage your **AWS costs and usage over time** |
| Amazon Elastic Transcoder | Elastic Transcoder is used to convert media files **stored in S3 into media<br>files in the formats required** by consumer playback devices (phones etc..) |
| Amazon AppFlow | SaaS ↔ AWS data flow |
| Well Architected Framework<br>6 pillers<br><br>Tool checks for these | 1) Operational Excellence<br>2) Security<br>3) Reliability<br>4) Performance Efficiency<br>5) Cost Optimization<br>6) Sustainability |
| Trusted Advisor | Analyzes for : Cost optimization • Performance • Security • Fault tolerance • Service limits<br><br>Keyword: **real-time guidance** |
| AWS resource access manager (RAM) | easily and securely **share **your **resources **with your AWS accounts.<br><br>VPC sharing possible |
| AWS SWF ( Simple Workflow Service )  | Used to create decoupled architecture |
| AWS Data Lifecycle Manager | Used to automate the creation, retention, and deletion of snapshots taken to back up your Amazon EBS volumes |
| AWS AppSync | **Serverless GraphQL **and **Pub/Sub API service** that simplifies building modern web and mobile applications<br><br>Note: different than AppFlow |
| AWS Wavelength | AWS Wavelength combines the high bandwidth and ultralow latency of **5G networks with AWS compute and storage services** so that developers can innovate and build a new class of applications.<br><br>**Wavelength Zones** are AWS compute and storage services on the edge of a 5G network.<br><br>Keywords: **5G, single-digit millisecond latency** |
| AWS Xray | Provides an **end-to-end view of requests as they travel through your application**, and shows a map of your application’s underlying components ( like Jaeger ) |

| Type | Services |
| --- | --- |
| Global Services | IAM<br>Route 53<br>CloudFront<br>WAF |
| Serverless Services | Fargate based<br>Lambda<br>DynamoDB<br>API Gateway<br>S3<br>SNS<br>SQS<br>Step Functions<br>AWS Glue |