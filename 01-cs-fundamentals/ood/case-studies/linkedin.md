---
---
# linkedin
> [!note]+ Definition
> LinkedIn is an **employment-focused social network** designed to manage professional identities and foster career development.
> 
> - **Key Features**:
>     - Facilitates **job searches**, **career growth**, and **professional networking** by connecting users with trusted contacts.
>     - Allows **employers to post jobs** and **job seekers to share resumes** for better employment matches.
>     - Supports **user profiles** showcasing education, experience, skills, achievements, and recommendations.
>     - Enables users to **create posts**, **comment**, **invite connections**, **message**, and **form groups** for community building.
>     - Generates a **personalized feed** based on connections, job history, education, and engagement.
> 
> Similar to Facebook in layout, LinkedIn’s features are tailored for **professionals**, making it familiar yet specialized for career-oriented networking.

> [!note]+ Expectation
> > [!note]+ Discoverability
> > - How can users search the job opportunities for themselves?
> > - How are companies able to find out the perfect match for their job openings?
> > - How are users able to search other users’ profiles?
> > - Can users search for other users using their company name/employment history and job type?
> 
> > [!note]+ Connections and following
> > - How are users able to connect with other users?
> > - Can a page connect with other pages as well?
> > - How can users follow or unfollow the pages without becoming a direct connection?
> 
> > [!note]+ Groups, pages, and jobs
> > - Can the users create both groups and pages in addition to their user profiles?
> > - Can both the users and companies create groups and pages?
> > - Can the individual user post a job?
> > - Can a user join any group, or are there any criteria for joining the group?
> 
> > [!note]+ Alert
> > - How will users be notified of preselected events?
> > - How much control do users have in choosing what notifications they can receive?

> [!note]+ Requirement
> **R1:** Users should be able to add information to their profile including education, experiences, achievements, and skills.
> 
> **R2:** Users should be able to search for, and also view, pages, groups, and other users.
> 
> **R3:** Users should be able to send and cancel connection requests. They should also be able to respond to the connection requests of other users by either accepting or ignoring them.
> 
> **R4:** Users should be able to follow other users without adding them as their connection.
> 
> **R5:** Users should be able to view their number of connections, profile views, post impressions, and search appearances.
> 
> **R6:** Users should be able to request and give recommendations to other users.
> 
> **R7:** Users should be able to write a new post.
> 
> **R8:** Users should be able to react, share, and comment on a post. They should also be able to react or comment on an existing comment.
> 
> **R9:** A user should be able to send and receive messages from other users.
> 
> **R10:** The system should send a notification to the user to inform them about messages, connection requests, or comments on their post.
> 
> **R11:** Users should be able to create company pages. Users should be able to follow other company pages.
> 
> **R12:** Company pages should have a list of job openings that users can apply for.
> 
> **R13:** A user should be able to create and join groups.

> [!note]+ Use case
> > [!note]+ Actor
> > - **User:** This actor can create a profile including their professional information. They can create posts, apply for jobs, follow pages, and join groups. They can also interact with other users by sending them connection invitations and messages, commenting on their posts, etc.
> > - **Admin:** The admin is in charge of performing numerous operations, including blocking or unblocking users, enabling/disabling pages, deleting an existing group, etc.
> > - **System:** This is responsible for sending out notifications for new connection requests, messages, comments, posts, recommendations, etc.
> 
> > [!note]+ Use cases
> > > [!note]+ User
> > > - **Add/update profile:** To add information like education, experience, skill, and achievement to update an existing profile
> > > - **Follow/unfollow user:** To follow or unfollow other users
> > > - **Send message:** To send a message to other users
> > > - **Send connection invitation:** To send a connection invitation to other users
> > > - **Accept/ignore connection invitation:** To accept or ignore a connection invitation from another user
> > > - **Create/follow/unfollow page:** To either create a new page or perform actions including update, delete, or follow an existing page
> > > - **Create/join/leave a group:** To either create a new group or perform actions like joining or leaving an existing group
> > > - **Add/share post:** To add a new post or share an existing post
> > > - **Update/delete/react post:** To update a post, delete a post, or react to the post
> > > - **Comment on post/comment:** To comment on the post, or to add a comment on an existing comment
> > > - **Update/delete/react comment:** To update the content of the comment, react to a particular comment, or delete a comment
> > > - **Search users/groups/pages/jobs:** To search for other users, or any existing groups, company pages, or jobs
> > > - **Post a job:** To post the job on the page
> > > - **View analytics:** To see the number of connections, post impressions, profile views, and search appearances of the user
> > > - **Request recommendation:** To send a recommendation request to other users
> > > - **Accept recommendation:** To accept a recommendation request from the user
> > > - **Delete recommendation:** To delete a recommendation request from the user
> > 
> > > [!note]+ Admin
> > > - **Block/unblock user:** To block or unblock a user on LinkedIn
> > > - **Enable/disable page:** To enable or disable a page
> > > - **Delete group:** To delete an existing group
> > 
> > > [!note]+ System
> > > - **New post notification:** To send a notification of any new posts
> > > - **New comment notification:** To send a notification whenever another user comments on a user's post or comment
> > > - **Connection invitation notification:** To send a notification of any connection invitation sent by any user
> > > - **Message notification:** To send a notification of any new messages
> > > - **Recommendation notification:** To send a notification of recommendation requested by any user
> > > - **Add recommendation:** To add a recommendation to the user's profile
> 
> > [!note]+ Relationship
> > > [!note]+ Include
> > > - The “Send message” use case has an include relationship with the “Message notification” use case, because whenever a user receives a message, the user is notified.
> > > - The “Send connection invitation” use case has an include relationship with the “Connection invitation notification” use case. Whenever a user receives the connection invitation, the system notifies the user.
> > > - When the user accepts the recommendation request, the system adds that recommendation in the user's profile. Therefore, the “Accept recommendation” use case has an include relationship with the “Add recommendation” use case.
> > > - The “Add/share post" use case has an include relationship with the “New post notification.” Whenever a user creates a post or shares it, the system notifies the connected users.
> > > - The “Comment on post/comment” use case has an include relationship with the “New comment notification” use case. Whenever a new comment is made by another user on a post either created by the default user or followed by the default user, the system notifies the default user.
> > > - The “Request recommendation” use case has an include relationship with the “Recommendation notification” use case. Whenever a user gets a recommendation request, the system notifies the user.
> > 
> > > [!note]+ Extend
> > > - When users get the recommendation request, they can either accept or delete the request. Therefore, the “Request recommendation” use case has an extend relationship with the “Accept recommendation” and "Delete recommendation" use cases.
> > > - Whenever the users get a connection invitation request, they can either accept or ignore the request. Therefore, the “Send connection invitation” use case has an extend relationship with the “Accept/ignore connection invitation” use case.
> 
> > [!note]+ Diagram
> > ![](images/linkedin-01.png)

> [!note]+ Class diagram
> ![](images/linkedin-02.png)

> [!note]+ Sequence diagram
> > [!note]+ Connection invitation
> > ```mermaid
> > sequenceDiagram
> >     participant UserA
> >     participant SearchCatalog
> >     participant ConnectionInvitation
> >     participant UserB
> > 
> >     UserA->>SearchCatalog: search(userB)
> >     alt userB exists
> >         SearchCatalog-->>UserA: return userB
> >         UserA->>ConnectionInvitation: addConnection(userB)
> >         ConnectionInvitation->>UserB: sendConnectionInvite()
> >         alt accepted
> >             UserB->>ConnectionInvitation: accept()
> >             ConnectionInvitation-->>UserA: addToConnections(userB)
> >         else ignored
> >             UserB->>ConnectionInvitation: ignore()
> >         end
> >     else userB doesn't exist
> >         SearchCatalog-->>UserA: user not found
> >     end
> > ```

> [!note]+ Activity diagram
> > [!note]+ Create a new post
> > **Initial state: **The user selects the new post option.
> > 
> > **Final state:** The post is published.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[User selects Create post to compose a new post]
> >     B --> C[Create post pop-up opens]
> >     C --> D[User adds text to the post]
> >     D --> E{Upload media?}
> >     E -->|No| F[User presses the post button]
> >     E -->|Yes| G[Choose media]
> >     G -->|Photo| H[Upload media]
> >     G -->|Video| H
> >     G -->|Location| H
> >     H --> I{Add additional media?}
> >     I -->|Yes| G
> >     I -->|No| F
> >     F --> J[Post is published]
> >     J --> K[End]
> > ```
> 
> > [!note]+ Create a page
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[User clicks the Work button]
> >     B --> C[User clicks on the Create a Company Page button]
> >     C --> D[Choose page type]
> >     D -->|Company| E[Add required fields]
> >     D -->|Educational Institution| E
> >     D -->|Showcase Page| E
> >     E --> F[User presses the Create Page button]
> >     F --> G{ Any required field missing?}
> >     G -->|Yes| A
> >     G -->|No| H[Page created successfully]
> >     H --> I[End]
> > ```
> 
> 
> 
> 

> [!note]+ Code
> > [!note]+ JS
> > ```javascript
> > class Address {
> >   [[zipCode]]
> >   [[streetAddress]]
> >   [[city]]
> >   [[state]]
> >   [[country]]
> > 
> >   constructor(zipCode, streetAddress, city, state, country) {
> >     this.#zipCode = zipCode
> >     this.#streetAddress = streetAddress
> >     this.#city = city
> >     this.#state = state
> >     this.#country = country
> >   }
> > }
> > 
> > const AccountStatus = Object.freeze({
> >   ACTIVE,
> >   DEACTIVATED,
> >   BLOCKED,
> >   DELETED
> > });
> > 
> > const ConnectionInviteStatus = Object.freeze({
> >   PENDING, 
> >   ACCEPTED, 
> >   IGNORED
> > });
> > 
> > const JobStatus = Object.freeze({
> >   OPEN,
> >   ON_HOLD,
> >   CLOSED
> > });
> > 
> > class Account {
> >   [[accountId]];
> >   [[password]];
> >   [[username]];
> >   [[email]];
> >   [[status]];
> > 
> >   constructor(accountId, password, username, email, status) {
> >     this.#accountId = accountId;
> >     this.#password = password;
> >     this.#username = username;
> >     this.#email = email;
> >     this.#status = status; // Refers to the AccountStatus enum
> >   }
> > 
> >   resetPassword();
> > }
> > class Person {
> >   [[name]];
> >   [[address]];
> >   [[phone]];
> >   [[account]];
> > 
> >   constructor(name, address, phone, account) {
> >     this.#name = name;
> >     this.#address = address;
> >     this.#phone = phone;
> >     this.#account = account;
> >   } 
> > }
> > 
> > // The Admin class extends the Person class
> > class Admin extends Person {
> >   blockUser(user) {}
> >   unblockUser(user){}
> >   disablePage(page) {}
> >   enablePage(page) {}
> >   deleteGroup(group) {}
> > }
> > 
> > //The User class extends the Person class
> > class User extends Person {
> >   [[userId]];
> >   [[dateOfJoining]];
> >   [[profile]];
> >   [[connections]];
> >   [[followsUsers]];
> >   [[followsCompanies]];
> >   [[joinedGroups]];
> >   [[createdPages]];
> >   [[createdGroups]];
> > 
> >   constructor(userId, dateOfJoining, profile) {
> >     this.#userId = userId;
> >     this.#dateOfJoining = dateOfJoining;
> >     this.#profile = profile;
> >     this.#connections = new Array();
> >     this.#followsUsers = new Array();
> >     this.#followsCompanies = new Array();
> >     this.#joinedGroups = new Array();
> >     this.#createdPages = new Array();
> >     this.#createdGroups = new Array();
> >   }
> > 
> >   sendMessage(message) {}
> >   sendInvite(invite) {}
> >   cancelInvite(invite) {}
> >   createPage(page) {}
> >   deletePage(page) {}
> >   createGroup(group) {}
> >   deleteGroup(group) {}
> >   createPost(post) {}
> >   deletePost(post) {}
> >   createComment(comment) {}
> >   deleteComment(comment) {}
> >   react(post) {}
> >   requestRecommendation(user) {}
> >   acceptRecommendation(user) {}
> >   applyForJob(job) {}
> > }
> > 
> > class Recommendation {
> >   [[userId]];
> >   [[createdOn]];
> >   [[description]];
> >   [[isAccepted]];
> >   
> >   constructor(userId, createdOn, description, isAccepted) {
> >     this.#userId = userId;
> >     this.#created_on = createdOn;
> >     this.#description = description;
> >     this.#isAccepted = isAccepted;
> >   }
> > }
> > 
> > class Achievement {
> >   [[title]];
> >   [[dateAwarded]];
> >   [[description]];
> >   
> >   constructor(title, dateAwarded, description) {
> >     this.#title = title;
> >     this.#dateAwarded = dateAwarded;
> >     this.#description = description;
> >   }
> > }
> > 
> > class Analytics {
> >   [[searchAppearances]];
> >   [[profileViews]];
> >   [[postImpressions]];
> >   [[totalConnections]];
> >   
> >   constructor(searchAppearances, profileViews, postImpressions, totalConnections) {
> >     this.#searchAppearances = searchAppearances;
> >     this.#profileViews = profileViews;
> >     this.#postImpressions = postImpressions;
> >     this.#totalConnections = totalConnections;
> >   }
> > }
> > 
> > class Experience {
> >   [[title]];
> >   [[company]];
> >   [[location]];
> >   [[startDate]];
> >   [[endDate]];
> >   [[description]];
> >   
> >   constructor(title, company, location, startDate, endDate, description) {
> >     this.#title = title;
> >     this.#company = company;
> >     this.#location = location;
> >     this.#startDate = startDate;
> >     this.#endDate = endDate;
> >     this.#description = description;
> >   }
> > }
> > 
> > class Education {
> >   [[school]];
> >   [[degree]];
> >   [[startDate]];
> >   [[endDate]];
> >   [[description]];
> >   
> >   constructor(school, degree, startDate, endDate, description) {
> >     this.#school = school;
> >     this.#degree = degree;
> >     this.#startDate = startDate;
> >     this.#endDate = endDate;
> >     this.#description = description;
> >   }
> > }
> > 
> > class Analytics {
> >   [[name]]
> >   
> >   constructor(name) {
> >     this.#name = name
> >   }
> > }
> > 
> > class Profile {
> >   [[headline]];
> >   [[about]];
> >   [[gender]];
> >   [[profilePicture]];
> >   [[coverPhoto]];
> >   [[analytics]];
> >   [[connections]];
> >   [[experiences]];
> >   [[education]];
> >   [[skills]];
> >   [[achievements]];
> >   [[recommendations]];
> >   
> >   constructor(headline, about, gender, profilePicture, coverPhoto) {
> >     this.#headline = headline;
> >     this.#about = about;
> >     this.#gender = gender;
> >     this.#profilePicture = profilePicture;
> >     this.#coverPhoto = coverPhoto;
> > 
> >     this.#experiences = new Array();
> >     this.#education = new Array();
> >     this.#skills = new Array();
> >     this.#achievements = new Array();
> >     this.#recomendations = new Array();
> >     this.#analytics = Analytics(0, 0, 0, 0);
> >   }
> > 
> >   addExperience(experience) {}
> >   addEducation(education) {}
> >   addSkill(skill) {}
> >   addAchievement(achievement) {}
> > }
> > 
> > class Job {
> >   [[jobId]];
> >   [[jobTitle]];
> >   [[dateOfPosting]];
> >   [[description]];
> >   [[company]];
> >   [[employmentType]];
> >   [[location]];
> >   [[status]];
> > 
> >   constructor(jobId, jobTitle, dateOfPosting, description, company, employmentType, location, status) {
> >     this.#jobId = jobId;
> >     this.#jobTitle = jobTitle;
> >     this.#dateOfPosting = dateOfPosting;
> >     this.#description = description;
> >     this.#comapny = company;
> >     this.#employmentType = employmentType;
> >     this.#location = location;
> >     this.#status = status;
> >   }
> > }
> > 
> > class CompanyPage {
> >   [[pageId]];
> >   [[name]];
> >   [[description]];
> >   [[type]];
> >   [[companySize]];
> >   [[createdBy]];
> >   [[jobs]];
> > 
> >   constructor(pageId, name, description, type, companySize, createdBy) {
> >     this.#pageId = pageId;
> >     this.#name = name;
> >     this.#description = description;
> >     this.#type = type;
> >     this.#companySize = companySize;
> >     this.#createdBy = createdBy;
> >     this.jobs= new Array();
> >   }
> >   createJobPosting() {}
> >   deleteJobPOsting(job) {}
> > }
> > 
> > class Group {
> >   [[groupId]];
> >   [[name]];
> >   [[description]];
> >   [[totalMembers]];
> >   [[members]];
> > 
> >   constructor(groupId, name, description, totalMembers, members) {
> >     this.#groupId = groupId;
> >     this.#name = name;
> >     this.#description = description;
> >     this.#totalMembers = totalMembers;
> >     this.#members = members;
> >   }
> >   updateDescription() {}
> > }
> > 
> > class Post {
> >   [[postId]];
> >   [[postOwner]];
> >   [[text]];
> >   [[media]];
> >   [[totalReacts]];
> >   [[totalShares]];
> >   [[comments]];
> > 
> >   constructor(postId, postOwner, text, media) {
> >     this.#postId = postId;
> >     this.#postOwner = postOwner;
> >     this.#text = text;
> >     this.#media = media;
> >     this.#totalReacts = 0;
> >     this.#totalShares = 0;
> >     this.#comments = new Array();
> >   }
> > 
> >   updateText() {}
> > }
> > 
> > class Comment {
> >   [[commentId]];
> >   [[commentOwner]];
> >   [[text]];
> >   [[totalReacts]];
> >   [[comments]];
> > 
> >   constructor(commentId, commentOwner, text) {
> >     this.#commentId = commentId;
> >     this.#commentOwner = commentOwner;
> >     this.#text = text;
> >     this.#totalReacts = 0;
> >     this.#comments = new Array();
> >   }
> > 
> >   updateText() {}
> > }
> > 
> > class Message {
> >   [[messageId]];
> >   [[sender]];
> >   [[recipients]];
> >   [[text]];
> >   [[media]];
> > 
> >   constructor(messageId, sender, recipients, text, media) {
> >     this.#messageId = messageId;
> >     this.#sender = sender;
> >     this.#recipients = recipients;
> >     this.#text = text;
> >     this.#media = media;
> >   }
> > 
> >   addRecipients(recipients) {}
> > }
> > 
> > class ConnectionInvitation {
> >   [[sender]];
> >   [[recipients]];
> >   [[dateCreated]];
> >   [[status]];
> > 
> >   constructor(sender, recipients, dateCreated, status) {
> >     this.#sender = sender;
> >     this.#recipients = recipients;
> >     this.#dateCreated = dateCreated;
> >     this.#status = status;
> >   }
> > 
> >   acceptConnection() {}
> >   rejectConnection() {}
> > }
> > 
> > ```
