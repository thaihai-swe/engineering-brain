---
---
# distributed-search

A **search system** is a system that takes some text input, a search query, from the user and returns the relevant content in a few seconds or less. There are three main components of a search system, namely:

- A **crawler**, which fetches content and creates documents. For a search engine, a document consists of the text extracted from a web page. In a movie store’s web page, a document could be a JSON object containing titles, descriptions, and other metadata of the videos upon which we want to perform search queries. The documents could be JSON or any other suitable format. Documents are stored on a distributed storage like S3 or HDFS.
- An **indexer**, which builds a searchable index.
- A **searcher**, which responds to search queries by running the search query on the *index* created by the *indexer*.

![](images/distributed-search-01.png)

> [!note]+ Requirements
> Functional: 
>     **Search**: Users should get relevant content based on their search queries.
> 
> Non-functional:
>     - **Availability**: The system should be highly available to the users.
>     - **Scalability**: The system should have the ability to scale with the increasing amount of data. In other words, it should be able to index a large amount of data.
>     - **Fast search on big data**: The user should get the results quickly, no matter how much content they are searching.
>     - **Reduced cost**: The overall cost of building a search system should be less.
> 

> [!note]+ Resource estimation
> - Number of servers: Need to know how many daily active users per day and how many requests per second that single server can handle
>     No of server = No of active users / query handled per server
> - Storage perday = Video per day * storage per video
> 
> > [!note]+ Storage
> 
> 
> - Bandwidth
>     - Incoming
>         The number of search requests per day is 150 million.
>         The search query size is 100 Bytes.
>         Total bandwidth = request per second * query size
>     - Outgoing
>         The number of search requests per day is 150 million.
>         The response size is 4,000 Bytes.
>         Total bandwidth = request per second * response size
> 

> [!note]+ Indexing
> **Indexing** is the organization and manipulation of data that’s done to facilitate fast and accurate information retrieval.