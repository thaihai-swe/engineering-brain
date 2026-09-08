---
---
# collaborative-document-editing-google-docs
> [!note]+ Functional requirements
> - **Document collaboration**: Multiple users should be able to edit a document simultaneously. Also, a large number of users should be able to view a document.
> - **Conflict resolution**: The system should push the edits done by one user to all the other collaborators. The system should also resolve conflicts between users if they’re editing the same portion of the document.
> - **Suggestions**: The user should get suggestions about completing frequently used words, phrases, and keywords in a document, as well as suggestions about fixing grammatical mistakes.
> - **View count**: Editors of the document should be able to see the view count of the document.
> - **History**: The user should be able to see the history of collaboration on the document.

> [!note]+ Non-functional requirements
> - **Latency**: Different users can be connected to collaborate on the same document. Maintaining low latency is challenging for users connected from different regions.
> - **Consistency**: The system should be able to resolve conflicts between users editing the document concurrently, thereby enabling a consistent view of the document. At the same time, users in different regions should see the updated state of the document. Maintaining consistency is important for users connected to both the same and different zones.
> - **Availability**: The service should be available at all times and show robustness against failures.
> - **Scalability**: A large number of users should be able to use the service at the same time. They can either view the same document or create new documents.

> [!note]+ Resource estimation
> 80m daily active users
> 
> The maximum number of users able to edit a document concurrently is 20
> 
> Size of textual document is 100KB
> 
> 30% of all documents contain image, 2% of documents contain videos
> 
> Images in a document is 800KB, each video is 3MB
> 
> User creates 1 document in 1 day
> 
> User views 5 documents perday
> 
> User is able to generate 100 requests
> 
> Total documents per day: 80M DAU * 1 = 80m
> 
> > [!note]+ Storage
> > Storage textual content per day = 80m documents per day * 100KB  = 8TB
> > 
> > Storage image content per day = 80m documents per day *30% * 800KB  = 19.2TB
> > 
> > Storage video content per day = 80m documents per day *2% * 3MB  = 4.8 TB
> > 
> > Total storage per day: 32TB/ day
> > 
> > > **Note:** Although our functional requirements state that we should keep a history of documents, we didn’t include storage requirements for historical data for the sake of brevity.
> 
> > [!note]+ Bandwidth
> > **Incoming**: Assuming that 32 TB of data are uploaded per day to the network of a collaborative editing service, the network requirement for incoming traffic will be the following
> >     32TB / 86400 * 8bit = 3Gbps
> > 
> > **Outgoing**:  
> >     Total documents viewed per day: 80m DAU * 5 view per day = 400m
> >     Documents viewed per second: 400m / 86400 = 4600 documents viewed per second
> >     Bandwidth for textual content: 4600 * 100KB * 8bit = 3.7Gbps
> >     Bandwidth for image content: 4600 * 30% * 800KB * 8bit = 8.8 Gbps
> >     Bandwidth for video content: 4600 * 2% * 3MB * 8bit = 2.2 Gbps
> >     Total outgoing bandwidth: 3.7 + 8.8 + 2.2 = 14.7Gbps
> > 
> 
> > [!note]+ No of server
> > RPS: 100 request * 80m DAU = 8000m / 86400 = 92600 rps
> > 
> > No of server: 80m / 8000 (queries handled per second) = 10.000
> > 

> [!note]+ Components
> ![](images/collaborative-document-editing-google-docs-01.png)
> 
> - **API gateway**: Different client requests will get intercepted through the API gateway. Depending on the request, it’s possible to forward a single request to multiple components, reject a request, or reply instantly using an already cached response, all through the API gateway. Edit requests, comments on a document, notifications, authentication, and data storing requests will all go through the API gateway.
> - **Application servers**: The application servers will run business logic and tasks that generally require computational power. For instance, some documents may be converted from one file type to another (for example, from a PDF to a Word document) or support features like import and export. It’s also central to the attribute collection for the recommendation engine.
> - **Data stores**: Various data stores will be used to fulfill our requirements. We’ll employ a relational database for saving users’ information and document-related information for imposing privilege restrictions. We can use NoSQL for storing user comments for quicker access. To save the edit history of documents, we can use a time series database. We’ll use blob storage to store videos and images within a document. Finally, we can use distributed cache like Redis and a CDN to provide end users good performance. We use Redis specifically to store different data structures, including user sessions, features for the typeahead service, and frequently accessed documents. The CDN stores frequently accessed documents and heavy objects, like images and videos.
> - **Processing queue**: Since document editing requires frequently sending small-sized data (usually characters) to the server, it’s a good idea to queue this data for periodic batch processing. We’ll add characters, images, videos, and comments to the processing queue. Using an HTTP call for sending every minor character is inefficient. Therefore, we’ll use WebSockets to reduce overhead and observe live changes to the document by different users.
> - **Other components**: Other components include the session servers that maintain the user’s session information. We’ll manage document access privileges through the session servers. Essentially, there will also be configuration, monitoring, pub-sub, and logging services that will handle tasks like monitoring and electing leaders in case of server failures, queueing tasks like user notifications, and logging debugging information.

> [!note]+ Workflow
> - **Collaborative editing and conflict resolution**: Each request gets forwarded to the operations queue. This is where conflicts get resolved between different collaborators of the same document. If there are no conflicts, the data is batched and stored in the time series database via session servers. Data like videos and images get compressed for storage optimization, while characters are processed right away.
> - **History**: It’s possible to recover different versions of the document with the help of a time series database. Different versions can be compared using DIFF operations that compare the versions and identify the differences to recover older versions of the same document.
> - **Asynchronous operations**: Notifications, emails, view counts, and comments are asynchronous operations that can be queued through a pub-sub component like Kafka. The API gateway generates these requests and forwards them to the pub-sub module. Users sharing documents can generate notifications through this process.
> - **Suggestions**: Suggestions are in the form of the typeahead service that offers autocomplete suggestions for typically used words and phrases. The typeahead service can also extract attributes and keywords from within the document and provide suggestions to the user. Since the number of words can be high, we’ll use a NoSQL database for this purpose. In addition, most frequently used words and phrases will be stored in a caching system like Redis.
> - **Import and export documents**: The application servers perform a number of important tasks, including importing and exporting documents. Application servers also convert documents from one format to another. For example, a `.doc` or `.docx` document can be converted in to `.pdf` or vice versa. Application servers are also responsible for feature extraction for the typeahead service.