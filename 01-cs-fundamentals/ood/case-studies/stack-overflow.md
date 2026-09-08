---
---
# stack-overflow
> [!note]+ Definition
> Stack Overflow is a Q&A platform for programmers and developers of all expertise levels, covering a broad range of computer science and programming topics.
> 
> - **Key Features**:
>     - **Registered users** can post and answer questions.
>     - Users earn **reputation points** based on **upvotes or downvotes** on their questions and answers.
>     - Higher reputation unlocks **additional functions**, such as voting to close or delete questions.
>     - **Badges** are awarded at reputation milestones to showcase user credibility.
> 
> The platform fosters knowledge sharing and rewards active, high-quality contributions within the programming community.

> [!note]+ Expectation
> > [!note]+ Discoverability
> > - How are users able to search for questions?
> > - Is there a way to filter questions using tags or users?
> 
> > [!note]+ Reputation
> > - How are reputation points calculated? Do users get points for asking or answering questions?
> > - How many points are required for users to get a moderator access?
> 
> > [!note]+ Voting
> > - What are the different types of voting allowed on Stack Overflow? Are you allowed to upvote and downvote?
> > - How does voting work when a question has to be closed and deleted? Which user can vote in such circumstances?
> 
> > [!note]+ Bounty
> > Refers to an award of granting reputation points on a question to attract more attention from other users. It will have an expiry date of seven days and needs to stay on for a minimum of one day.
> > 
> > **Bounty** is a special reputation placed on a question that is not being noticed or answered. Any user that answers a bounty question receives reputation points equal to the bounty value. You need to clarify the bounty requirements from the interviewer by asking the following questions:
> > 
> > - How are reputation points awarded on bounty questions?
> > - When do users start a bounty? How long does a bounty last before expiring?

> [!note]+ Requirement
> **R1:** Any guest can view questions and search questions by tag, username or words.
> 
> **R2:** Users should be able to post new questions and add answers to an open question.
> 
> **R3:** Users can flag a question, answer, or comment if anything goes against the community guidelines.
> 
> **R4:** A user can upvote, downvote, and add comments to a question or answer, while they can only upvote a comment.
> 
> **R5:** Users can vote to delete or vote to close off questions for community-specific reasons. However, they can only vote to delete an answer.
> 
> **R6:** Any user can add a bounty to their question to attract more answers.
> 
> **R7:** Moderators can close a question or restore an already deleted question. Moderators can also delete answers.
> 
> **R8:** The system should send the user a notification whenever there has been an interaction with them, such as the user’s question receiving an answer, earning a badge, or someone upvoting or downvoting their post.
> 
> **R9:** Users can earn badges for their helpful answers or comments.
> 
> **R10:** The system should also be able to determine the most popular tags used in questions.
> 
> **R11:** Users can add tags to their questions. A **tag** is a word or phrase that describes the topic of the question.

> [!note]+ Use case
> > [!note]+ Actors
> > - **User: **This actor can create, answer, and flag questions. This actor can add bounty, tags, and comments to questions, and vote to close or delete questions or answers.
> > - **Guest:** The guest can only search and view questions and their answers but needs to register an account to ask and answer questions.
> > - **Admin:** The admin is in charge of performing numerous operations, such as blocking or unblocking users.
> > - **Moderator:** The moderator is in charge of performing numerous operations, such as closing, reopening, deleting, and restoring questions.
> > - **System:** This is responsible for awarding badges to users and sending out notifications whenever a new answer is added to a question asked by a user.
> 
> > [!note]+ Use cases
> > # **User**
> > 
> > - **Login/Logout:** To log in or log out from the Stack Overflow account
> > - **Reset password:** To reset the password of the Stack Overflow account
> > - **Add/modify/flag question: **To create a new question or modify or flag an existing question
> > - **Add/modify/flag answer: **To create a new answer or modify or flag an existing answer
> > - **Add comment: **To add a comment to a question or answer
> > - **Vote to close/delete question:** To vote to either close or delete an existing question
> > - **Upvote/downvote: **To either offer support or register disapproval for a post
> > 
> > # **Guest**
> > 
> > - **Search/view question**: To search for a question from Stack Overflow and view its contents
> > - **Register account: **To register an account
> > 
> > # **Admin**
> > 
> > - **Block/unblock user: **To block or unblock a user
> > 
> > # **Moderator**
> > 
> > - **Close/reopen/delete/restore question: **To close or delete an existing question, reopen a closed question or restore a deleted question
> > - **Delete answer: **To delete an existing answer
> > 
> > # **System**
> > 
> > - **Award badge to a user: **To award an earned badge to a user
> > - **Send notification: **To send a notification if any new answer or comment is added to a question followed by a user, and if there is an upvote or downvote on a question/answer
> 
> ![](images/stack-overflow-01.png)

> [!note]+ Class diagram
> ![](images/stack-overflow-02.png)

> [!note]+ Sequence diagram
> > [!note]+ Close question
> > **Close question:** A user votes to close a question authored by a different user.
> > 
> > ```mermaid
> > sequenceDiagram
> >     participant U as User
> >     participant Q as Question
> >     participant A as Author
> > 
> >     U->>Q: vote(close, remark)
> >     alt user == moderator
> >         Q-->>U: question closed
> >         Q->>A: notify(closedQuestion)
> >     else reputation >= 3000
> >         U->>Q: close vote added
> >         opt [votes == 3]
> >             Q->>A: notify(closedQuestion)
> >         end
> >     else
> >         Q-->>U: vote invalid
> >     end
> > ```
> 
> > [!note]+ A user creates a question and adds a bounty
> > ```mermaid
> > sequenceDiagram
> >     participant U as User
> >     participant Q as Question
> >     participant T as TagList
> >     participant B as Bounty
> > 
> >     U->>Q: create(title, body, tags)
> >     Q->>T: getTags(tags)
> >     T-->>Q: return tags
> >     Q-->>U: question created
> >     Q->>Q: publishQuestion()
> >     U->>Q: addBounty(value)
> >     Q->>B: createBounty(value)
> >     B-->>Q: bounty added
> > ```

> [!note]+ Activity diagram
> > [!note]+ Posting question
> > **Initial state: **The member clicks on the “Ask Question” button.
> > 
> > **Final state: **There are two final states present in this activity diagram, shown below:
> > 
> > - The question was successfully posted.
> > - The question is not posted.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[User clicks on the Ask Question button]
> >     B --> C[User fills Title and Body fields]
> >     C --> D{Add a tag to the question?}
> >     D -->|Yes| E{Does tag already exist?}
> >     D -->|No| F[Account status?]
> >     E -->|Yes| F
> >     E -->|No| G{Account status?}
> >     F -->|Moderator| H[Tag created]
> >     F -->|User| I{Sufficient reputation?}
> >     G -->|Moderator| H
> >     G -->|User| I
> >     I -->|Yes| H
> >     I -->|No| J[Tag not created]
> >     H --> K{Post follows terms of services?}
> >     J --> K
> >     K -->|Yes| L[Question successfully posted]
> >     K -->|No| M[Question not posted]
> >     L --> N[End]
> >     M --> N
> > ```
> 
> > [!note]+ Close a question
> > ```mermaid
> > flowchart TD
> >     A[Start ] --> B[The question is opened]
> >     B --> C[Press the Close question button]
> >     C --> D{Account status}
> >     D -->|Moderator| E[The question closes]
> >     D -->|User| F{Sufficient reputation?}
> >     F -->|Yes| G[Vote for close question]
> >     F -->|No| H[Close vote not casted]
> >     G --> I{3 or more close votes?}
> >     I -->|Yes| E
> >     I -->|No| J[Close vote casted]
> >     E --> K[End]
> >     H --> K
> >     J --> K
> > ```

> [!note]+ Code
> ```javascript
> const AccountStatus = Object.freeze({
>   ACTIVE, 
>   BLOCKED,
>   DISABLED 
> });
> 
> const QuestionStatus = Object.freeze({
>   ACTIVE, 
>   CLOSED,
>   FLAGGED,
>   BOUNTIED
> });
> 
> const ClosingDetail = Object.freeze({
>   COMMUNITY_SPECIFIC_REASON, 
>   DUPLICATE, 
>   NEEDS_CLARITY, 
>   NEEDS_MORE_FOCUS,
>   OPINION_BASED
> });
> 
> class Account {
>   [[accountId]];
>   [[password]];
>   [[username]];
>   [[name]];
>   [[email]];
>   [[phone]];
>   [[status]];
> 
>   constructor(accountId, password, username, name, email, phone, status) {
>     this.#accountId = accountId;
>     this.#password = password;
>     this.#username = username;
>     this.#name = name;
>     this.#email = email;
>     this.#phone = phone;
>     this.#status = status; // Refers to the AccountStatus enum
>   }
> 
>   resetPassword();
> }
> 
> class User {
>   [[reputationPoints]];
>   [[account]];
>   [[badges]];
> 
>   constructor(reputationPoints, account) {
>     this.#reputationPoints = reputationPoints;
>     this.#account = account;
>     this.#badges = new Array();
>   }
> 
>   createQuestion(question);
>   addAnswer(question, answer)
>   createComment(comment);
>   createTag(tag);
>   flagQuestion(question);
>   flagAnswer(answer);
>   upvote(id);
>   downvote(id);
>   voteToCloseQuestion(question);
>   voteToDeleteQuestion(question);
>   acceptAnswer(answer);
> }
> 
> class Admin extends User {
>   blockUser(user);
>   unblockUser(user);
>   awardBadge(user, badge);
> }
> 
> class Moderator extends User {
>   closeQuestion(question);
>   reopenQuestion(question);
>   deleteQuestion(question);
>   restoreQuestion(question);
>   deleteAnswer(answer);
> }
> 
> class Guest {
>   registerAccount();
> }
> 
> class Question {
>   [[id]];
>   [[title]];
>   [[content]];
>   [[viewCount]];
>   [[voteCount]];
>   [[score]];
>   [[upvotes]]
>   [[downvotes]];
>   [[creationDate]];
>   [[modificationDate]];
>   [[status]];
>   [[closingReason]];
>   [[createdBy]];
>   [[bounty]];
>   [[tags]];
>   [[comments]];
>   [[answers]];
>   [[followers]];
> 
>   constructor(id, title, content, viewCount, voteCount, score, upvotes, downvotes, creationDate, modificationDate, status, closingReason, createdBy, bounty) {
>     this.#id = id;
>     this.#title = title;
>     this.#content = content;
>     this.#viewCount = viewCount;
>     this.#voteCount = voteCount;
>     this.#score = score;
>     this.#upvotes = upvotes;
>     this.#downvotes = downvotes;
>     this.#creationDate = creationDate;
>     this.#modificationDate = modificationDate;
>     this.#createdBy = createdBy;
>     this.#bounty = bounty;
>     
>     this.#tags = new Array();
>     this.#comments = new Array();
>     this.#answers = new Array();
>     this.#followers = new Array();
>   }
> 
>   addComment(comment) {}
>   addBounty(bounty) {}
> }
> 
> class Comment {
>   [[id]];
>   [[content]];
>   [[flagCount]];
>   [[upvotes]];
>   [[creationDate]];
>   [[postedBy]];
> 
>   constructor(id, content, flagCount, upvotes, creationDate, user) {
>     this.#id = id;
>     this.#content = content;
>     this.#flagCount = flagCount;
>     this.#upvotes = upvotes;
>     this.#creationDate = creationDate;
>     this.#postedBy = user;
>   }
> }
> 
> class Answer {
>   [[id]];
>   [[content]];
>   [[flagCount]];
>   [[voteCount]];
>   [[upvotes]];
>   [[downvotes]];
>   [[isAvailable]];
>   [[creationDate]];
>   [[postedBy]];
> 
>   constructor(id, content, flagCount, voteCount, upvotes, downvotes, isAccepted, creationDate, user) {
>     this.#id = id;
>     this.#content = content;
>     this.#flagCount = flagCount;
>     this.#voteCount = voteCount
>     this.#upvotes = upvotes;
>     this.#downvotes = downvotes;
>     this.#isAccepted = isAccepted;
>     this.#creationDate = creationDate;
>     this.#postedBy = user;
> 
>     this.#comments = new Array();
>     this.#followers = new Array();
>   }
> 
>   addComment(comment);
> }
> 
> class Bounty {
>   [[reputationPoints]];
>   [[expiryDate]];
> 
>   constructor(reputationPoints, expiryDate) {
>     this.#reputationPoints = reputationPoints;
>     this.#expiryDate = expiryDate;
>   }
> 
>   updateReputationPoints(reputation) {}
> }
> 
> class Badge {
>     [[name]];
>     [[description]];
> 
>     constructor(name, description) {
>         this.#name = name;
>         this.#description = description;
>     }
> }
> 
> class Tag {
>     [[name]];
>     [[description]];
> 
>     constructor(name, description) {
>         this.#name = name;
>         this.#description = description;
>     }
> }
> 
> class TagList {
>     [[tagsCount]];
> 
>     constructor() {
>         this.#tagsCount = new Map();
>     }
>     
>     incrementTagCount();
>     decrementTagCount();
> }
> ```