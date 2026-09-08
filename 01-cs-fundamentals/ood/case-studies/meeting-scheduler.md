---
---
# meeting-scheduler
> [!note]+ Definition
> A meeting scheduler software allows organizations to schedule and book meetings for a group of participants. The scheduler determines a meeting time and location depending on the availability of the participants. It ensures that most of the intended participants can effectively meet on the specified date and interval. The system allows users to book and cancel meetings. The invited participants promptly receive these notifications. The organizer can also add new participants to a meeting after the meeting is scheduled.

> [!note]+ Expectation
> - How does the system determine available rooms?
> - How important is the capacity of a room when assigning a room for a meeting?
> - How does the system check the availability of the attendees?
> - How does the system access the meeting information of all attendees?

> [!note]+ Design approach
> - Identify and design the smallest components first, like an interval and meeting room.
> - Use these small components to design additional components, for example, a meeting and a calendar.
> - Repeat the steps above until we design the scheduler, which is the main component of the system.

> [!note]+ Requirement collection
> **R1: **There should be an nn number of meeting rooms.
> 
> **R2: **Each meeting room should have a specific capacity to accommodate the desired number of people.
> 
> **R3: **If not reserved already, each meeting room should have the ability to be  booked, along with setting an interval, a start time, and an end time for the meeting.
> 
> **R4: **A notification should be sent to all the people invited to the meeting.
> 
> **R5:** Users will receive an invite regardless of whether they are available at the interval or not. Users can respond to the invitation by either accepting or rejecting the invite.
> 
> **R6: **Each user should have access to a calendar that is used to track the date and time, as well as to schedule or cancel meetings.

> [!note]+ Use case
> ### Scheduler[#](https://www.educative.io/courses/grokking-the-low-level-design-interview-using-ood-principles/use-case-diagram-for-the-meeting-scheduler#Scheduler)
> 
> - **Schedule/Cancel meeting: **To schedule a new meeting or cancel an existing one
> - **Book/Release room:** To book a room for a meeting or release it
> 
> ### User
> 
> - **Attend meeting:** To attend a meeting
> - **Accept/Reject meeting: **To accept or reject a meeting invitation
> 
> ### System
> 
> - **Send invite notification: **To send a notification of any new meeting invitations
> - **Send cancelation notification: **To send a notification of any meeting cancellations
> 
> ![](images/meeting-scheduler-02.png)

> [!note]+ Class diagram
> ![](images/meeting-scheduler-03.png)

> [!note]+ Sequence diagram
> ![](images/meeting-scheduler-04.png)
> 
> ![](images/meeting-scheduler-05.png)

> [!note]+ Activity diagram
> > [!note]+ Schedule Meeting
> > ![](images/meeting-scheduler-06.png)
> 
> > [!note]+ Response invitation
> > ![](images/meeting-scheduler-01.png)

> [!note]+ Code
> > [!note]+ Js
> > ```javascript
> > class User {
> >   [[name]];
> >   [[email]];
> > 
> >   constructor(name, email) {
> >     this.#name = name;
> >     this.#email = email;
> >   }
> > 
> >   respondInvitation(invite) {}
> > }
> > 
> > class Interval {
> >   [[startTime]];
> >   [[endTime]];
> > 
> >   constructor(startTime, endTime) {
> >     this.#startTime = startTime;
> >     this.#endTime = endTime;
> >   }
> > }
> > 
> > class MeetingRoom {
> >   [[id]];
> >   [[capacity]];
> >   [[isAvailable]];
> >   [[bookedIntervals]];
> > 
> >   constructor(id, capacity, isAvailable) {
> >     this.#id = id;
> >     this.#capacity = capacity;
> >     this.#isAvailable = isAvailable;
> >     this.#bookedIntervals = new Array();
> >   }
> > }
> > 
> > class Calendar {
> >   [[meetings]];
> > 
> >   constructor() {
> >     this.#meetings = new Array;
> >   }
> > }
> > 
> > class Meeting {
> >     [[id]];
> >     [[participantsCount]];
> >     [[participants]];
> >     [[interval]];
> >     [[room]];
> >     [[subject]];
> > 
> >     constructor(id, participantsCount, interval, room, subject) {
> >         this.#id = id;
> >         this.#participantsCount = participantsCount;
> >         this.#participants = new Array();
> >         this.#interval = interval;
> >         this.#room = room;
> >         this.#subject = subject;
> >     }
> >   
> >   addParticipants(participants) {}
> > }
> > 
> > class MeetingScheduler {
> >   [[organizer]];
> >   [[calendar]];
> >   [[rooms]];
> > 
> >   // Scheduler is a singleton class that ensures it will have only one active instance at a time
> >   constructor(organizer, calendar) {
> >     if (MeetingScheduler._instance) {
> >       throw new Error("Singleton classes can't be instantiated more than once.")
> >     }
> > 
> >     MeetingScheduler._instance = this;
> >     this.#organizer = organizer;
> >     this.#calendar = calendar;
> >     this.#rooms = new Array();
> >   }
> > 
> >   // Created a static method to access the singleton instance of Scheduler class
> >   static getInstance() {
> >     if(!MeetingScheduler._instance) {
> >       return new MeetingScheduler();
> >     }
> > 
> >     return MeetingScheduler._instance;
> >   }
> > 
> >   scheduleMeeting(users, interval) {}
> >   cancelMeeting(users, interval) {}
> >   bookRoom(room, numberOfPersons, interval) {}
> >   releaseRoom(room, interval) {}
> >   checkRoomsAvailability(numberOfPersons, interval) {}
> > }
> > 
> > class Notification {
> >   [[notificationId]];
> >   [[content]];
> >   [[creationDate]];
> >   constructor(notificationId, content, creationDate) {
> >     this.#notificationId = notificationId;
> >     this.#content = content;
> >     this.#creationDate = creationDate;
> >   }
> > 
> >   sendNotification(user) {}
> >   cancelNotification(user) {}
> > }
> > ```
> 
> > [!note]+ C#
> > ```c#
> > class User {
> >   private string name;
> >   private string email;
> >   public void RespondInvitation(Notification invite);
> > }
> > 
> > class Interval {
> >   private DateTime startTime;
> >   private DateTime endTime;
> > }
> > 
> > class MeetingRoom {
> >   private int id;
> >   private int capacity;
> >   private bool isAvailable;
> >   private List<Interval> bookedIntervals;
> > }
> > 
> > class Calendar {
> >   private List<Meeting> meetings;
> > }
> > 
> > class Meeting {
> >   private int id;
> >   private int participantsCount;
> >   private List<User> participants;
> >   private Interval interval;
> >   private MeetingRoom room;
> >   private string subject
> >   
> >   public void AddParticipants(List<User> participants);
> > }
> > 
> > class MeetingScheduler {
> >   private User organizer;
> >   private Calendar calendar;
> >   private List<MeetingRoom> rooms;
> > 
> >   // Scheduler is a singleton class that ensures it will have only one active instance at a time
> >   private static MeetingScheduler scheduler = null;
> >     
> >   // Created a static method to access the singleton instance of Scheduler class
> >   public static MeetingScheduler GetInstance() {
> >     if (scheduler == null) {
> >       scheduler = new MeetingScheduler();
> >     }
> >     return scheduler;
> >   }
> > 
> >   public bool ScheduleMeeting(List<User> users, Interval interval);
> >   public bool CancelMeeting(List<User> users, Interval interval);
> >   public bool BookRoom(MeetingRoom room, int numberOfPersons, Interval interval);
> >   public bool ReleaseRoom(MeetingRoom room, Interval interval);
> >   public MeetingRoom CheckRoomsAvailability(int numberOfPersons, Interval interval);
> > }
> > 
> > class Notification {
> >   private int notificationId;
> >   private string content;
> >   private DateTime creationDate;
> > 
> >   public bool SendNotification(User user);
> >   public bool CancelNotification(User user);
> > }
> > ```