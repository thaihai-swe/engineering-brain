---
---
# facebook
> [!note]+ Expectation
> > [!note]+ Discoverability
> > - How are users able to search other users’ profiles?
> > - Can users search other users using their phone numbers and email addresses?
> > 
> 
> > [!note]+ Friend and following
> > - How are users able to add other users as friends?
> > - How are users able to follow or unfollow other users without becoming a direct connection?
> 
> > [!note]+ Friends and following
> > - How are users able to add other users as friends?
> > - How are users able to follow or unfollow other users without becoming a direct connection?
> 
> > [!note]+ Group and pages
> > - How are users able to create both groups and pages in addition to their user profiles?
> > - What are the criteria for joining a group? Can a user join a group if they are not friends with the creator of the group?
> 
> > [!note]+ Privacy
> > - How will the system handle privacy lists with certain content to be displayed only to specified connections?
> > - How do users set the privacy of groups? How does this change the way members and non-members interact with the group?
> 
> > [!note]+ Alert
> > - How will users be notified of pre-selected events?
> > - How much control do users have in choosing what notifications they can receive?

> [!note]+ Requirements
> **R1:** Users should be able to set the privacy of their profile page. They should also be able to create their profile page and add information such as work experience, education, and place of living.
> 
> **R2:** Users of our system should be able to search for groups, pages, and other users.
> 
> **R3:** Users should be able to write a new post and set its privacy.
> 
> **R4:** Users should be able to send as well as respond to the friend requests of other users. Users should also be able to unfriend or block other users.
> 
> **R5:** Users should be able to follow other users without adding them to their friend list.
> 
> **R6:** Users should be able to like, share, and comment on a post. They should also be able to like or comment on an existing comment.
> 
> **R7:** The system should send the user a notification whenever there has been an interaction with them, such as receiving a message, a friend request, or a comment on their post.
> 
> **R8:** A user should be able to send messages and receive messages from other users.
> 
> **R9:** Users should be able to follow existing pages and join existing groups. They should also be able to unfollow or leave joined groups or followed pages.
> 
> **R10:** Users should be able to create their own groups and pages. Users can later set privacy or delete the groups or pages they own.
> 
> - `Recommendations`: Users can send recommendations of pages and groups to other users. The class diagram provided below shows the relationship of `Recommendation` with the other classes:

> [!note]+ Use case
> > [!note]+ Actors
> > - **User: **This actor can create a profile of themselves containing their personal information. They can create posts, pages, and groups, and add various sorts of multimedia like images or videos. They can also interact with other users by sending them friend requests and messages, commenting on their posts, etc.
> > - **Page/Group Admin:** The admin is in charge of performing numerous operations, including blocking or unblocking users from groups or pages, deleting an existing group, changing the group’s privacy, etc.
> > - **System:** This is responsible for sending out notifications for new friend requests, messages, comments, etc.
> 
> > [!note]+ Use cases
> > > [!note]+ Users
> > > - **Add/update profile: **To add information like work, education, and places of visit details or to update an existing profile
> > > - **Follow/unfollow user: **To follow or unfollow other users
> > > - **Send message: **To send a message to other users
> > > - **Send friend request: **To send a friend request to other users
> > > - **Create/like/follow/share page:** To either create a new page or perform actions including liking, following, or sharing an existing page.
> > > - **Create/join/leave group: **To either create a new group or perform actions like joining or leaving an existing group
> > > - **Invite users to group:** To invite other users to an existing group.
> > > - **Add/update/delete post:** To add a new post, update the content of the post, or delete an existing post
> > > - **Like/comment/share post**: To like a post, comment on a post, or share a post
> > > - **Add/update/delete/like comment: **To add a new comment, update the content of the comment, like a particular comment, or delete a comment
> > > - **Accept/reject friend request:** To accept or reject a friend request from another user
> > > - **Update privacy:** To update the privacy settings of the profile
> > > - **Search users/groups/pages/posts:** To search for other users, any existing groups or pages, or any posts made by users
> > > - **Accept/Reject friend request: **To accept or reject a friend request from another Facebook user
> > > - **Accept/Reject group join invitation: **To accept or reject a group joining invitation from another Facebook user
> > > - **Like/Comment/Share Post: **To like, comment, or share any post visible to users on Facebook
> > 
> > > [!note]+ Page / Group Admin
> > > - **Block/unblock user: **To block or unblock a user from a group or page
> > > - **Enable/disable page: **To enable or disable a page
> > > - **Delete group: **To delete an existing group
> > > - **Change a group's privacy: **To change the privacy settings of a group (from public to private and vice versa)
> > 
> > > [!note]+ System
> > > - **Send new friend request notification: **To send a notification of any friend request sent by another user
> > > - **Send message notification: **To send a notification of any new messages
> > > - **Send new post notification:** To send a notification of any new posts
> > > - **Send comment notification:** To send a notification of any comments on your or others' posts
> 
> > [!note]+ Relationship
> > > [!note]+ Generalization
> > > The “Page/Group Admin” has a generalization relationship with the “User” as the admin can perform all those tasks that a normal user can perform.
> > 
> > > [!note]+ Include
> > > - The “Send friend request” use case also has an include relationship with the “Send new friend request notification,” because whenever a user receives a friend request, the user is notified.
> > > - The “Send message” use case has an include relationship with the “Send message notification” use case, because whenever a user receives a message, the user is notified.
> > > - The “Add post” use case has an include relationship with the “Send new post notification” use case. Whenever a new post is created by a user being followed by the default user, the default user is notified.
> > > - The “Add comment” use case has an include relationship with the “Send new comment notification” use case. Whenever a new comment is made by another user on a post either created by the default user or followed by the default user, the default user is notified.
> 
> > [!note]+ Diagram
> > ![](images/facebook-01.png)

> [!note]+ Class diagram
> ![](images/facebook-02.png)
> 
> ![](images/facebook-03.png)

> [!note]+ Sequence diagram
> > [!note]+ Send friend request
> > ```mermaid
> > sequenceDiagram
> >     participant User A
> >     participant Catalog
> >     participant FriendRequest
> >     participant User B
> > 
> >     User A->>Catalog: search(userB)
> >     alt userB exists
> >         Catalog-->>User A: return userB
> >         User A->>FriendRequest: addFriend(userB)
> >         FriendRequest->>User B: sendFriendRequest()
> >         alt accepted
> >             User B->>FriendRequest: accept()
> >             FriendRequest->>User A: addToFriendList(userB)
> >             FriendRequest->>User A: sendNotification()
> >         else rejected
> >             User B->>FriendRequest: reject()
> >         end
> >     else userB doesn't exist
> >         Catalog-->>User A: user not found
> >     end
> > ```

> [!note]+ Activity diagram
> > [!note]+ Creating a new post
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[User selects Create post to compose a new post]
> >     B --> C["Create post" pop-up opens]
> >     C --> D[User sets the privacy for the post audience]
> >     D -->|Public| E[User adds text to the post]
> >     D -->|Friends| E
> >     D -->|Only me| E
> >     E --> F{Upload media?}
> >     F -->|No| G[User presses the post button]
> >     F -->|Yes| H[Choose media]
> >     H -->|Photo| I[Upload media]
> >     H -->|Video| I
> >     H -->|Location| I
> >     I --> J{Add additional media?}
> >     J -->|Yes| H
> >     J -->|No| G
> >     G --> K{Any content against terms of service?}
> >     K -->|Yes| L[Post is rejected]
> >     K -->|No| M[Post is published]
> >     L --> N[End]
> >     M --> N
> > ```
> 
> > [!note]+ User join a group
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[User searches for a group]
> >     B --> C[User opens the group]
> >     C --> D[User presses the join group button]
> >     D --> E{Privacy type}
> >     E -->|Private| F[6. User is asked to fill required information]
> >     E -->|Public| G[Request to join the group is generated]
> >     F --> G
> >     G --> H{Request accepted?}
> >     H -->|Yes| I[User successfully joins the group]
> >     H -->|No| J[User is rejected from the group]
> >     I --> K[End]
> >     J --> K
> > ```

> [!note]+ Code
> ```javascript
> class Address {
>   [[zipCode]]
>   [[houseNo]]
>   [[city]]
>   [[state]]
>   [[country]]
> 
>   constructor(zipCode, houseNo, city, state, country) {
>     this.#zipCode = zipCode
>     this.#houseNo = houseNo
>     this.#city = city
>     this.#state = state
>     this.#country = country
>   }
> }
> 
> const AccountStatus = Object.freeze({
>   ACTIVE, 
>   BLOCKED,
>   DISABLED,
>   DELETED 
> });
> 
> const FriendInviteStatus = Object.freeze({
>   PENDING, 
>   ACCEPTED, 
>   REJECTED, 
>   CANCELED
> });
> 
> const PostPrivacySettings = Object.freeze({
>   PUBLIC, 
>   FRIENDS_OF_FRIENDS, 
>   ONLY_FRIENDS, 
>   CUSTOM
> });
> 
> class PageFunctionsByUser {
>   constructor() {
>     if (this.constructor === PageFunctionsByUser) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>   }
> 
>   createPage(name) {}
>   sharePage(page) {}
>   likePage(page) {}
>   followPage(page) {}
>   unLikePage(page) {}
>   unFollowPage(page) {}
> }
> 
> class GroupFunctions{
>   constructor() {
>     if (this.constructor === GroupFunctionsByUser) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>   }
> 
>   addUser(user) {}
>   deleteUser(user) {}
>   notifyUser(user) {}
> 
>   createGroup(name) {}
>   joinGroup(group) {}
>   leaveGroup(group) {}
>   sendGroupInvire(group) {}
> }
> 
> class PostFunctionsByUser{
>   constructor() {
>     if (this.constructor === PostFunctionsByUser) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>   }
>   
>   createPost(content) {}
>   sharePost(post) {}
>   commentOnPost(post) {}
>   likePost(post) {}
> }
> 
> class CommentFunctionsByUser{
>   constructor() {
>     if (this.constructor === CommentFunctionsByUser) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>   }
> 
>   createComment(post, content) {}
>   likeComment(comment) {}
> }
> 
> class Account {
>   [[accountId]];
>   [[password]];
>   [[username]];
>   [[email]];
>   [[status]];
> 
>   constructor(accountId, password, username, email, status) {
>     this.#accountId = accountId;
>     this.#password = password;
>     this.#username = username;
>     this.#email = email;
>     this.#status = status; // Refers to the AccountStatus enum
>   }
> 
>   resetPassword();
> }
> 
> class Admin {
>   blockUser(user) {}
>   unblockUser(user) {}
>   enablePage(page) {}
>   disablePage(page) {}
>   deleteGroup(group) {}
>   changeGroupPrivacy(group) {}
> }
> 
> class Person {
>   [[name]];
>   [[address]];
>   [[email]];
>   [[phone]];
>   [[account]];
> 
>   constructor(name, address, email, phone, account) {
>     this.#name = name;
>     this.#address = address;
>     this.#email = email;
>     this.#phone = phone;
>     this.#account = account;
>   } 
> }
> 
> // JavaScript doesn't support multiple inheritances so we need to use mixins.
> // Hence the functionality of this will be different from the other classes
> class User extends Person {
>   [[userId]];
>   [[name]];
>   [[dateOfJoining]];
>   [[pagesAdmin]];
>   [[groupsAdmin]];
>   [[profile]];
> 
>   constructor(userId, name, dateOfJoining, isAdmin, profile) {
>     this.#userId = userId;
>     this.#name = name;
>     this.#dateOfJoining = dateOfJoining;
>     // The following arrays contain the pages and groups that a user is admin of
>     this.#pagesAdmin = new Array();
>     this.#groupsAdmin = new Array();
>     this.#profile = profile;
>   } 
>   
>   sendMessage(message) {}
>   sendRecommendation(page, group, user) {}
>   sendFriendRequest(user) {}
>   unfriendUser(user) {}
>   blockUser(user) {}
>   followUser(user) {}
> }
> 
> class Profile {
>   [[gender]];
>   [[profilePicture]];
>   [[coverPhoto]];
> 
>   constructor(gender, profilePicture, coverPhoto) {
>     this.#gender = gender;
>     this.#profilePicture = profilePicture;
>     this.#coverPhoto = coverPhoto;
>     
>     this.#friends = new Array();
>     this.#usersFollowed = new Array();
>     this.#pagesFollowed = new Array();
>     this.#groupsJoined = new Array();
>     this.#workExperience = new Array();
>     this.#educationInfo = new Array();
>     this.#places = new Array();
>   }
> 
>   addWorkExperience(work) {}
>   addEducation(education) {}
>   addPlace(place) {}
>   addProfilePicture(image) {}
>   addCoverPhoto(image) {}
>   addGender(gender) {}
> }
>  
> 
> class Work {
>   [[title]];
>   [[company]];
>   [[location]];
>   [[description]];
>   [[startDate]];
>   [[endDate]];
> 
>   constructor(title, company, location, description, startDate, endDate) {
>     this.#title = title;
>     this.#company = company;
>     this.#location = location;
>     this.#description = description;
>     this.#startDate = startDate;
>     this.#endDate = endDate;
>   }
> }
> 
> class Places {
>   [[name]];
> 
>   constructor(name) {
>     this.#name = name;
>   }
> }
> 
> class Education {
>   [[school]];
>   [[degree]];
>   [[description]];
>   [[startDate]];
>   [[endDate]];
> 
>   constructor(school, degree, description, startDate, endDate) {
>     this.#school = school;
>     this.#degree = degree;
>     this.#description = description;
>     this.#startDate = startDate;
>     this.#endDate = endDate;
>   }
> }
> 
> class Page {
>   [[pageId]];
>   [[name]];
>   [[description]];
>   [[likeCount]];
> 
>   constructor(pageId, name, description, likeCount) {
>     this.#pageId = pageId;
>     this.#name = name;
>     this.#description = description;
>     this.#likeCount = likeCount;
>   }
> }
> 
> class Post {
>   [[postId]];
>   [[content]];
>   [[image]];
>   [[likeCount]];
>   [[shareCount]];
>   [[postOwner]];
>   [[settings]];
> 
>   constructor(postId, content, image, likeCount, shareCount, postOwner, settings) {
>     this.#postId = postId;
>     this.#content = content;
>     this.#image = image;
>     this.#likeCount = likeCount;
>     this.#shareCount = shareCount;
>     this.#postOwner = postOwner;
>     this.#settings = settings; // Refers to the PostPrivacySettings enum
>   }
>   changePostVisibility(post) {}
> }
> 
> class Comment {
>   [[commentId]];
>   [[content]];
>   [[likeCount]];
>   [[commentOwner]];
> 
>   constructor(commentId, content, likeCount, commentOwner) {
>     this.#commentId = commentId;
>     this.#content = content;
>     this.#likeCount = likeCount;
>     this.#commentOwner = commentOwner;
>   }
> }
> 
> class ProfilePrivacy {
>     changeFriendsListVisibility(profile) {}
>     lockProfile(profile) {}
>     lockProfilePicture(profile) {}
> }
> 
> 
> class GroupFunctions {
>   addUser(user);
>   deleteUser(user);
>   notifyUser(user);
> }
> 
> class Group extends GroupFunctions {
>   [[groupId]];
>   [[name]];
>   [[description]];
>   [[coverPhoto]];
>   [[totalUsers]];
>   [[isPrivate]];
>   [[users]];
>   
>   constructor(groupId, name, description, coverPhoto, totalUsers, isPrivate) {
>     this.#groupId = groupId;
>     this.#name = name;
>     this.#description = description;
>     this.#coverPhoto = coverPhoto;
>     this.#totalUsers = totalUsers;
>     this.#isPrivate = isPrivate;
>     this.#users = new Array();
>   }
> 
>   addUser(user) {
>     // functionality
>   }
>   deleteUser(user) {
>     // functionality
>   }
>   notifyUser(user) {
>     // functionality
>   }
>   updateDescription(description) {}
>   addCoverPhoto(image) {}
> }
> 
> class Message {
>   [[messageId]];
>   [[sender]];
>   [[content]];
>   [[recipent]];
>   [[multimedia]];
> 
>   constructor(messageId, sender, content, recipent, multimedia) {
>     this.#messageId = messageId;
>     this.#sender = sender;
>     this.#content = content;
>     this.#recipent = recipent;
>     this.#multimedia = multimedia;
>   }
> 
>   // user here refers to a list of users
>   addRecipent(user) {}
> }
> 
> class FriendRequest {
>   [[recipent]];
>   [[sender]];
>   [[status]];
>   [[requestSent]];
>   [[requestStatusModified]];
>   
>   constructor(recipent, sender, status, requestSent, requestStatusModified) {
>     this.#recipent = recipent;
>     this.#sender = sender;
>     this.#status = status;
>     this.#requestSent = requestSent;
>     this.#requestStatusModified = requestStatusModified;
>   }
>   
>   acceptRequest(user) {}
>   rejectRequest(user) {}
> }
> ```