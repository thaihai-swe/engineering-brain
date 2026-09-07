# Learning Notebooks

A personal collection of software-engineering study notes — covering data structures, algorithms, operating systems, caching, web fundamentals, system design, SQL, design patterns, and data essentials.

> Organized by subject area for easier reading and reference. Note content is preserved verbatim; only folder structure and image-link paths were adjusted.

## Structure

```
Learning-Notebooks/
├── 01-cs-fundamentals/
│   ├── algorithms/
│   │   ├── images/
│   │   ├── algorithms-overview.md
│   │   ├── backtracking.md
│   │   ├── bit-manipulation.md
│   │   ├── decision-technique-and-patterns.md
│   │   ├── decision.md
│   │   ├── dsa-overview.md
│   │   ├── dynamic-programming.md
│   │   └── recursion.md
│   ├── data-structures/
│   │   ├── array/
│   │   │   ├── images/
│   │   │   └── array.md
│   │   ├── disjoint-set-union/
│   │   │   └── disjoint-set-union.md
│   │   ├── graph/
│   │   │   ├── images/
│   │   │   └── graph.md
│   │   ├── hash-table/
│   │   │   ├── images/
│   │   │   └── hash-table.md
│   │   ├── heap/
│   │   │   └── heap.md
│   │   ├── images/
│   │   ├── linked-list/
│   │   │   └── linked-list.md
│   │   ├── tree/
│   │   │   ├── images/
│   │   │   ├── avl-tree.md
│   │   │   ├── binary-search-tree.md
│   │   │   └── tree.md
│   │   ├── trie-prefix-tree/
│   │   │   ├── images/
│   │   │   └── trie-prefix-tree.md
│   │   └── overview.md
│   ├── design-patterns/
│   │   ├── images/
│   │   └── design-patterns.md
│   ├── learning-guides/
│   │   ├── images/
│   │   ├── design-guideline.md
│   │   ├── dsa-learning.md
│   │   ├── fundamental-concept-comparison.md
│   │   ├── fundamental-concept.md
│   │   └── roadmap-best-practice.md
│   └── ood/
│       ├── case-studies/
│       │   ├── images/
│       │   ├── airline-management-system.md
│       │   ├── atm.md
│       │   ├── car-rental.md
│       │   ├── elevator-system.md
│       │   ├── facebook.md
│       │   ├── hotel-management-system.md
│       │   ├── library-management.md
│       │   ├── linkedin.md
│       │   ├── locker-service.md
│       │   ├── meeting-scheduler.md
│       │   ├── online-shopping.md
│       │   ├── online-stock-brokerage-system.md
│       │   ├── parking-lot.md
│       │   ├── restaurant-management.md
│       │   ├── stack-overflow.md
│       │   ├── ticket-booking-system.md
│       │   └── vending-machine.md
│       ├── images/
│       ├── ood-analysis.md
│       ├── ood-overview.md
│       ├── oop.md
│       └── solid-principles.md
├── 02-system-knowledge/
│   ├── caching/
│   │   ├── cache-eviction-strategy.md
│   ├── cloud/
│   │   ├── images/
│   │   └── finalize-aws.md
│   ├── concurrency/
│   │   └── out-of-order-concurrency-handling.md
│   ├── csharp/
│   │   ├── images/
│   │   ├── csharp.md
│   │   ├── entity-framework.md
│   │   └── singleton-asynclocal-scoped.md
│   ├── networking/
│   │   ├── images/
│   │   ├── resources/
│   │   ├── communication-protocols.md
│   │   └── networking.md
│   ├── operating-systems/
│   │   ├── images/
│   │   ├── resources/
│   │   ├── asynchronous-programming.md
│   │   ├── interview-question.md
│   │   ├── operating-systems.md
│   │   ├── os-notes.md
│   │   ├── stack-heap-memory-gc-and-unmanaged-resources.md
│   │   └── thread-and-task.md
│   ├── performance/
│   │   ├── images/
│   │   └── code-performance.md
│   └── web-fundamentals/
│       └── cookies-sessions-and-web-storage.md
├── 03-system-design/
│   ├── api/
│   │   ├── images/
│   │   ├── api-architecture-styles.md
│   │   ├── api-design.md
│   │   ├── file-service.md
│   │   ├── messenger-service.md
│   │   ├── search-service.md
│   │   └── video-streaming.md
│   ├── architecture/
│   │   ├── images/
│   │   ├── architecture-for-containerized-net-applications.md
│   │   ├── dlq.md
│   │   ├── event-driven-architecture.md
│   │   ├── event-sourcing.md
│   │   ├── idempotent-handling.md
│   │   ├── kafka-and-rabbit-mq.md
│   │   ├── microservice-challenges.md
│   │   ├── polling-long-polling.md
│   │   └── transaction-outbox-pattern.md
│   ├── building-blocks/
│   │   ├── images/
│   │   ├── blob-storage.md
│   │   ├── cache-distributed-cache.md
│   │   ├── cdn.md
│   │   ├── database.md
│   │   ├── distributed-file-system-hdfs-gfs.md
│   │   ├── distributed-logging.md
│   │   ├── distributed-message-queue.md
│   │   ├── distributed-search.md
│   │   ├── distributed-task-scheduler.md
│   │   ├── key-value-store.md
│   │   ├── load-balancing.md
│   │   ├── monitor.md
│   │   ├── rate-limiter.md
│   │   ├── sequencer.md
│   │   └── shared-counter.md
│   ├── case-studies/
│   │   ├── images/
│   │   ├── collaborative-document-editing-google-docs.md
│   │   ├── instagram.md
│   │   ├── newsfeed.md
│   │   ├── quora.md
│   │   ├── twitter.md
│   │   ├── uber.md
│   │   ├── url-shortening-tiny-url.md
│   │   ├── whatsapp.md
│   │   └── youtube.md
│   ├── concepts/
│   │   ├── images/
│   │   ├── characteristics.md
│   │   ├── concluding.md
│   │   ├── distributed-system-basic-concepts-and-theorems.md
│   │   ├── estimate-request-processing-time.md
│   │   ├── estimation.md
│   │   ├── how-to-do-system-design.md
│   │   ├── non-functional-system-characteristic.md
│   │   ├── overview.md
│   │   ├── system-design-hub.md
│   │   └── use-case.md
│   ├── frontend/
│   │   ├── images/
│   │   └── frontend.md
│   └── resources/
├── 04-sql/
│   ├── execution-plan/
│   │   ├── images/
│   │   ├── execution-plan-1.md
│   │   └── execution-plan.md
│   ├── images/
│   ├── explain-and-analyze.md
│   ├── filter.md
│   ├── join.md
│   ├── manipulating.md
│   ├── materialized-view.md
│   ├── nchar-nvarchar-char-varchar.md
│   ├── optimize.md
│   ├── sql-pattern.md
│   ├── summary-stats-window-functions.md
│   └── temp-table-and-cte.md
├── 05-data-essentials/
│   ├── database/
│   │   ├── images/
│   │   ├── indexes/
│   │   │   ├── images/
│   │   │   ├── different-types-of-indexes.md
│   │   │   ├── index-maintenance.md
│   │   │   └── index.md
│   │   ├── introduction/
│   │   │   ├── images/
│   │   │   ├── data-abstraction.md
│   │   │   ├── data-storage-hierarchy.md
│   │   │   ├── database-vs-file-system.md
│   │   │   ├── different-database-models.md
│   │   │   └── introduction.md
│   │   ├── resources/
│   │   ├── storage/
│   │   │   ├── images/
│   │   │   ├── file-organization.md
│   │   │   └── how-databases-store-data.md
│   │   ├── acid-base.md
│   │   ├── architecture.md
│   │   ├── concurrency-control.md
│   │   ├── database-for-ms.md
│   │   ├── database-hub.md
│   │   └── transaction.md
│   ├── data-protection-comparison.md
│   └── data-type-decision-tree.md
├── 06-career/
│   ├── interview/
│   │   ├── grokking-the-product-architecture-interview.md
│   │   ├── interview-general-behavioral-questions.md
│   │   └── tips-for-answering-few-tricky-behavioural-interview-questions.md
│   ├── job-search/
│   │   ├── job-board.md
│   │   ├── note-when-change-job.md
│   │   └── sing-job.md
│   ├── resume/
│   │   ├── images/
│   │   ├── resources/
│   │   ├── chat-gpt-to-write-resume.md
│   │   ├── how-to-write-a-good-resume.md
│   │   ├── im-a-designer-at-linkedin-here-are-4-tips-to-attract-more-recruiters-by-katie-jacquez-dec-2022-ux-collective.md
│   │   ├── im-breaking-down-step-by-step-the-resume-that-i-had-after-my-first-job-at-snap-inc.md
│   │   ├── resume-tech-interview-handbook.md
│   │   ├── this-is-what-a-good-resume-should-look-like.md
│   │   ├── untitled.md
│   │   ├── using-the-x-y-z-formula-at-google.md
│   │   ├── vietnamese-tech-resume-guide.md
│   │   └── what-we-look-for-in-a-resume.md
│   ├── experience.md
│   └── what-i-have-been-doing.md
├── 90-inbox/
│   ├── task-tracking/
│   │   ├── cmu-courses.md
│   │   └── tasks.md
│   ├── cmu-courses.md
│   ├── learning-log.md
│   └── task-tracking.md
└── README.md
```

## Topic Index

### 01 · CS Fundamentals
- **Algorithms** — [Algorithms Overview](01-cs-fundamentals/algorithms/algorithms-overview.md), [Definition](01-cs-fundamentals/algorithms/backtracking.md), [Bit Manipulation in C#](01-cs-fundamentals/algorithms/bit-manipulation.md), [Decision Technique And Patterns](01-cs-fundamentals/algorithms/decision-technique-and-patterns.md), [Decision](01-cs-fundamentals/algorithms/decision.md), [DSA Overview](01-cs-fundamentals/algorithms/dsa-overview.md), [Dynamic Programming](01-cs-fundamentals/algorithms/dynamic-programming.md), [Recursion](01-cs-fundamentals/algorithms/recursion.md)
- **Data Structures** — [Overview](01-cs-fundamentals/data-structures/overview.md), [Array](01-cs-fundamentals/data-structures/array/array.md), [Disjoint Set Union](01-cs-fundamentals/data-structures/disjoint-set-union/disjoint-set-union.md), [Graph](01-cs-fundamentals/data-structures/graph/graph.md), [Hash Tables](01-cs-fundamentals/data-structures/hash-table/hash-table.md), [Theoretical Foundation](01-cs-fundamentals/data-structures/heap/heap.md), [Linked List](01-cs-fundamentals/data-structures/linked-list/linked-list.md), [Avl Tree](01-cs-fundamentals/data-structures/tree/avl-tree.md), [Binary Search Tree](01-cs-fundamentals/data-structures/tree/binary-search-tree.md), [Tree](01-cs-fundamentals/data-structures/tree/tree.md), [Trie Prefix Tree](01-cs-fundamentals/data-structures/trie-prefix-tree/trie-prefix-tree.md)
- **Design Patterns** — [Comprehensive Software Design Patterns with When to Use](01-cs-fundamentals/design-patterns/design-patterns.md)
- **Learning Guides** — [Design Guideline](01-cs-fundamentals/learning-guides/design-guideline.md), [DSA Learning](01-cs-fundamentals/learning-guides/dsa-learning.md), [Fundamental Concept Comparison](01-cs-fundamentals/learning-guides/fundamental-concept-comparison.md), [Fundamental Concept](01-cs-fundamentals/learning-guides/fundamental-concept.md), [Roadmap Best Practice](01-cs-fundamentals/learning-guides/roadmap-best-practice.md)
- **OOD** — [OOD Analysis](01-cs-fundamentals/ood/ood-analysis.md), [OOD Overview](01-cs-fundamentals/ood/ood-overview.md), [Oop](01-cs-fundamentals/ood/oop.md), [Solid Principles](01-cs-fundamentals/ood/solid-principles.md), [Airline Management System](01-cs-fundamentals/ood/case-studies/airline-management-system.md), [Atm](01-cs-fundamentals/ood/case-studies/atm.md), [Car Rental](01-cs-fundamentals/ood/case-studies/car-rental.md), [Elevator System](01-cs-fundamentals/ood/case-studies/elevator-system.md), [Facebook](01-cs-fundamentals/ood/case-studies/facebook.md), [Hotel Management System](01-cs-fundamentals/ood/case-studies/hotel-management-system.md), [Library Management](01-cs-fundamentals/ood/case-studies/library-management.md), [Linkedin](01-cs-fundamentals/ood/case-studies/linkedin.md), [Locker Service](01-cs-fundamentals/ood/case-studies/locker-service.md), [Meeting Scheduler](01-cs-fundamentals/ood/case-studies/meeting-scheduler.md), [Online Shopping](01-cs-fundamentals/ood/case-studies/online-shopping.md), [Online Stock Brokerage System](01-cs-fundamentals/ood/case-studies/online-stock-brokerage-system.md), [Parking Lot](01-cs-fundamentals/ood/case-studies/parking-lot.md), [Restaurant Management](01-cs-fundamentals/ood/case-studies/restaurant-management.md), [Stack Overflow](01-cs-fundamentals/ood/case-studies/stack-overflow.md), [Ticket Booking System](01-cs-fundamentals/ood/case-studies/ticket-booking-system.md), [Vending Machine](01-cs-fundamentals/ood/case-studies/vending-machine.md)

### 02 · System Knowledge
- **Caching** — [Additional Considerations for Strategy Selection](02-system-knowledge/caching/cache-eviction-strategy.md)
- **Cloud** — [AWS EC2 instance types](02-system-knowledge/cloud/finalize-aws.md)
- **Concurrency** — [Out Of Order Concurrency Handling](02-system-knowledge/concurrency/out-of-order-concurrency-handling.md)
- **Csharp** — [Csharp](02-system-knowledge/csharp/csharp.md), [Entity Framework](02-system-knowledge/csharp/entity-framework.md), [Singleton Asynclocal Scoped](02-system-knowledge/csharp/singleton-asynclocal-scoped.md)
- **Networking** — [Communication Protocols](02-system-knowledge/networking/communication-protocols.md), [Networking](02-system-knowledge/networking/networking.md)
- **Operating Systems** — [Asynchronous Programming](02-system-knowledge/operating-systems/asynchronous-programming.md), [Interview Question](02-system-knowledge/operating-systems/interview-question.md), [24-Week Operating System Study Plan for Software Engineers student](02-system-knowledge/operating-systems/operating-systems.md), [OS Notes](02-system-knowledge/operating-systems/os-notes.md), [Stack Heap Memory Gc And Unmanaged Resources](02-system-knowledge/operating-systems/stack-heap-memory-gc-and-unmanaged-resources.md), [Thread And Task](02-system-knowledge/operating-systems/thread-and-task.md)
- **Performance** — [Code Performance](02-system-knowledge/performance/code-performance.md)
- **Web Fundamentals** — [Web Storage Mechanisms: Cookies, Sessions, Session Storage, and Local Storage](02-system-knowledge/web-fundamentals/cookies-sessions-and-web-storage.md)

### 03 · System Design
- **API** — [The Complete Guide to API Architecture Styles for Software Engineers](03-system-design/api/api-architecture-styles.md), [API (Application Programming Interface)](03-system-design/api/api-design.md), [Definition](03-system-design/api/file-service.md), [Functional requirements](03-system-design/api/messenger-service.md), [Functional Requirements](03-system-design/api/search-service.md), [Functional requirements](03-system-design/api/video-streaming.md)
- **Architecture** — [Architecture For Containerized Net Applications](03-system-design/architecture/architecture-for-containerized-net-applications.md), [Dlq](03-system-design/architecture/dlq.md), [Event Driven Architecture](03-system-design/architecture/event-driven-architecture.md), [Event Sourcing](03-system-design/architecture/event-sourcing.md), [Idempotent Handling](03-system-design/architecture/idempotent-handling.md), [Kafka And Rabbit Mq](03-system-design/architecture/kafka-and-rabbit-mq.md), [Microservice Challenges](03-system-design/architecture/microservice-challenges.md), [Polling Long Polling](03-system-design/architecture/polling-long-polling.md), [Transaction Outbox Pattern](03-system-design/architecture/transaction-outbox-pattern.md)
- **Building Blocks** — [Blob Storage](03-system-design/building-blocks/blob-storage.md), [Cache Distributed Cache](03-system-design/building-blocks/cache-distributed-cache.md), [Cdn](03-system-design/building-blocks/cdn.md), [Database](03-system-design/building-blocks/database.md), [Distributed File System Hdfs Gfs](03-system-design/building-blocks/distributed-file-system-hdfs-gfs.md), [Distributed Logging](03-system-design/building-blocks/distributed-logging.md), [Distributed Message Queue](03-system-design/building-blocks/distributed-message-queue.md), [Distributed Search](03-system-design/building-blocks/distributed-search.md), [Distributed Task Scheduler](03-system-design/building-blocks/distributed-task-scheduler.md), [Key Value Store](03-system-design/building-blocks/key-value-store.md), [Load Balancing](03-system-design/building-blocks/load-balancing.md), [Monitor](03-system-design/building-blocks/monitor.md), [Rate Limiter](03-system-design/building-blocks/rate-limiter.md), [Sequencer](03-system-design/building-blocks/sequencer.md), [Shared Counter](03-system-design/building-blocks/shared-counter.md)
- **Case Studies** — [Collaborative Document Editing Google Docs](03-system-design/case-studies/collaborative-document-editing-google-docs.md), [Instagram](03-system-design/case-studies/instagram.md), [Newsfeed](03-system-design/case-studies/newsfeed.md), [Quora](03-system-design/case-studies/quora.md), [Twitter](03-system-design/case-studies/twitter.md), [Uber](03-system-design/case-studies/uber.md), [Url Shortening Tiny Url](03-system-design/case-studies/url-shortening-tiny-url.md), [Whatsapp](03-system-design/case-studies/whatsapp.md), [Youtube](03-system-design/case-studies/youtube.md)
- **Concepts** — [Characteristics](03-system-design/concepts/characteristics.md), [Concluding](03-system-design/concepts/concluding.md), [Distributed System Basic Concepts And Theorems](03-system-design/concepts/distributed-system-basic-concepts-and-theorems.md), [Estimate Request Processing Time](03-system-design/concepts/estimate-request-processing-time.md), [Estimation](03-system-design/concepts/estimation.md), [How To Do System Design](03-system-design/concepts/how-to-do-system-design.md), [Non Functional System Characteristic](03-system-design/concepts/non-functional-system-characteristic.md), [Overview](03-system-design/concepts/overview.md), [System Design Hub](03-system-design/concepts/system-design-hub.md), [Use Case](03-system-design/concepts/use-case.md)
- **Frontend** — [Non-functional Requirements in Front-end System Design](03-system-design/frontend/frontend.md)

### 04 · SQL
- **Execution Plan** — [Execution Plan 1](04-sql/execution-plan/execution-plan-1.md), [Execution Plan](04-sql/execution-plan/execution-plan.md)
- **Explain And Analyze** — [Explain And Analyze](04-sql/explain-and-analyze.md)
- **Filter** — [Filter](04-sql/filter.md)
- **Join** — [Join](04-sql/join.md)
- **Manipulating** — [Manipulating](04-sql/manipulating.md)
- **Materialized View** — [Materialized View](04-sql/materialized-view.md)
- **Nchar Nvarchar Char Varchar** — [Nchar Nvarchar Char Varchar](04-sql/nchar-nvarchar-char-varchar.md)
- **Optimize** — [Optimize](04-sql/optimize.md)
- **SQL Pattern** — [SQL Pattern](04-sql/sql-pattern.md)
- **Summary Stats Window Functions** — [Summary Stats Window Functions](04-sql/summary-stats-window-functions.md)
- **Temp Table And Cte** — [Temp Table And Cte](04-sql/temp-table-and-cte.md)

### 05 · Data Essentials
- **Data Protection Comparison** — [Data Protection Comparison](05-data-essentials/data-protection-comparison.md)
- **Data Type Decision Tree** — [Data Type Decision Tree](05-data-essentials/data-type-decision-tree.md)
- **Database** — [Acid Base](05-data-essentials/database/acid-base.md), [Architecture](05-data-essentials/database/architecture.md), [Concurrency Control](05-data-essentials/database/concurrency-control.md), [Database For Ms](05-data-essentials/database/database-for-ms.md), [Database Hub](05-data-essentials/database/database-hub.md), [Transaction](05-data-essentials/database/transaction.md), [Different Types Of Indexes](05-data-essentials/database/indexes/different-types-of-indexes.md), [Index Maintenance](05-data-essentials/database/indexes/index-maintenance.md), [Index](05-data-essentials/database/indexes/index.md), [Data Abstraction](05-data-essentials/database/introduction/data-abstraction.md), [Data Storage Hierarchy](05-data-essentials/database/introduction/data-storage-hierarchy.md), [Database Vs File System](05-data-essentials/database/introduction/database-vs-file-system.md), [Different Database Models](05-data-essentials/database/introduction/different-database-models.md), [Introduction](05-data-essentials/database/introduction/introduction.md), [File Organization](05-data-essentials/database/storage/file-organization.md), [How Databases Store Data](05-data-essentials/database/storage/how-databases-store-data.md)

### 06 · Career
- **Experience** — [Experience](06-career/experience.md)
- **Interview** — [Grokking The Product Architecture Interview](06-career/interview/grokking-the-product-architecture-interview.md), [Interview General Behavioral Questions](06-career/interview/interview-general-behavioral-questions.md), [Tips For Answering Few Tricky Behavioural Interview Questions](06-career/interview/tips-for-answering-few-tricky-behavioural-interview-questions.md)
- **Job Search** — [Job Board](06-career/job-search/job-board.md), [Nhận official offer letter từ công ty mới:](06-career/job-search/note-when-change-job.md), [Sing Job](06-career/job-search/sing-job.md)
- **Resume** — [Chat Gpt To Write Resume](06-career/resume/chat-gpt-to-write-resume.md), [How To Write A Good Resume](06-career/resume/how-to-write-a-good-resume.md), [Background](06-career/resume/im-a-designer-at-linkedin-here-are-4-tips-to-attract-more-recruiters-by-katie-jacquez-dec-2022-ux-collective.md), [Im Breaking Down Step By Step The Resume That I Had After My First Job At Snap Inc](06-career/resume/im-breaking-down-step-by-step-the-resume-that-i-had-after-my-first-job-at-snap-inc.md), [Resume Tech Interview Handbook](06-career/resume/resume-tech-interview-handbook.md), [This Is What A Good Resume Should Look Like](06-career/resume/this-is-what-a-good-resume-should-look-like.md), [Untitled](06-career/resume/untitled.md), [Using The X Y Z Formula At Google](06-career/resume/using-the-x-y-z-formula-at-google.md), [Vietnamese Tech Resume Guide](06-career/resume/vietnamese-tech-resume-guide.md), [1. Our overall approach](06-career/resume/what-we-look-for-in-a-resume.md)
- **What I Have Been Doing** — [What I Have Been Doing](06-career/what-i-have-been-doing.md)

### 90 · Inbox
- **CMU Courses** — [CMU Courses](90-inbox/cmu-courses.md)
- **Learning Log** — [Learning Log](90-inbox/learning-log.md)
- **Task Tracking** — [Task Tracking](90-inbox/task-tracking.md), [CMU Course Tasks](90-inbox/task-tracking/cmu-courses.md), [Task Tracking](90-inbox/task-tracking/tasks.md)

## Roadmap
See [Roadmap.md](Roadmap.md) for the full learning progression (CS Fundamentals → System Knowledge → System Design → Performance → Security → Interview) and the LeetCode pattern index.