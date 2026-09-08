---
---
# ticket-booking-system
> [!note]+ Definition
> **Summary**: The movie ticket booking system enables customers to reserve seats for movie shows across various cinemas in different cities. It provides details on cinemas, halls, and movie schedules, allowing users to search and select movies, view seating layouts, choose available seats, make payments, and receive email confirmations.
> 
> **Key Points**:
> 
> - **Functionality**: Book movie show tickets.
> - **Database**: Stores cinema, hall, and movie data.
> - **Features**: Search movies, view seating (booked/available), reserve seats.
> - **Process**: Select movie, choose seats, pay, receive email confirmation.

> [!note]+ Expectation
> > [!note]+ Seat selection
> > - How will the system make sure that multiple users do not book the same seat?
> > - Will there be a timeout session that reserves seats temporarily? Will the system use a first come, first serve algorithm?
> > - Will there be transaction locks involved in the system?
> 
> > [!note]+ Payment handling
> > - What payment methods can the customer use (for example, credit card or cash)?
> > - How is the payment performed? Does the customer pay themselves online or through a ticket agent on the location?
> 
> > [!note]+ Price variance
> > - How will the price of the booking be calculated? Will it vary based on the popularity of the show?
> > - Does the seat type affect the pricing?
> > - Will there be discount coupon codes?
> 
> > [!note]+ Duplication
> > There will be many duplicate instances in our system. The interviewer expects you to ask questions like these:
> > 
> > - How are we handling these instances, such as the same cinema having multiple cinema halls showing different movies simultaneously?
> > - Is the same movie being shown at different times in the same cinema/hall?
> 
> > [!note]+ Approach
> > - Identify and design the smallest components first, such as a cinema hall.
> > - Use these small components to design bigger components, such as building a cinema that can be composed of multiple halls.
> > - Repeat the above steps until we design the whole system.
> 
> > [!note]+ Pattern
> > Observer Pattern: This pattern would be useful for notifying users about available showtimes and generating notifications for new movies, bookings, and cancellations. It allows objects to observe and react to events in other objects.
> > Factory Method Pattern: This pattern can be used to create cinema objects, halls, shows, and movies dynamically. It provides a way to delegate the instantiation logic to child classes.
> > Composite Pattern: This pattern can be used to represent cinemas, halls, shows, and movies as composites. It allows the system to treat individual and composite objects uniformly.
> > Strategy Pattern: This pattern can be used to handle different payment strategies for online and walk-in customers. It allows the system to switch between different algorithms at runtime.
> > Adapter Pattern: This pattern can be used to adapt the different payment methods for online and walk-in bookings. It allows classes with incompatible interfaces to work together.
> > Decorator Pattern: This pattern can be used for dynamically enhancing the features of seat selection and pricing based on seat types (silver, gold, platinum). It allows adding new behavior to an object dynamically.
> > Singleton Pattern: This pattern can be used to ensure a single instance for managing seat availability and bookings. It restricts the instantiation of a class to a single instance.
> > Command Pattern: This pattern can be used to encapsulate seat reservation requests. It allows you to encapsulate actions in objects.
> > Chain of Responsibility Pattern: This pattern can be used to handle the search criteria in a chain. It allows an object to send a command along a chain of potential receivers until one of them handles the request.
> > State Pattern: This pattern can be used to manage the different states of a seat. It allows an object to change its behavior when its internal state changes.
> 

> [!note]+ Requirements
> **R1:** There exist multiple cinemas in the city, and the cinema has multiple halls.
> 
> **R2:** Each movie in the cinema can have multiple shows, however, one hall will only show one show at a time.
> 
> **R3:** The cinema displays all available showtimes of a movie.
> 
> **R4:** Users can search movies based on the following four criteria: title, language, genre, and release date.
> 
> **R5:** Users can make a booking at any cinema hall at the available showtime.
> 
> **R6:** The booking can either be made by the customer online or via a walk-in by the ticket agent.
> 
> **R7:** Online customers can only pay using a credit card, while walk-in customers can pay using cash or credit card through the ticket agent.
> 
> **R8:** Users can select multiple available seats for a show from a given seating arrangement.
> 
> **R9:** Each seat type has a fixed cost. There are three types of seats: silver, gold, and platinum.
> 
> **R10:** There can only be one ticket allocated per seat.
> 
> **R11:** No two customers should be able to reserve the same seat.
> 
> **R12:** The admin can perform the following five actions on the show times and the movie:
> 
> - Add a show
> - Delete a show
> - Update a show
> - Add a movie
> - Delete a movie
> 
> **R13:** The system should be able to differentiate between available and booked seats.
> 
> **R14:** The system should generate a notification for the following three cases:
> 
> - A new movie has been released.
> - A booking has been made.
> - A booking has been canceled.
> 
> **Discount:** Customers can use a coupon to add a discount to their payment. 
> 
> **Customer and the guest users**: There should be two types of users in our system. The guest user can search for movies and choose to register. The customer should be an authenticated user and is able to search movies and book shows. The class diagram below shows how we can implement separate functionality for different users:
> 
> ![](data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMjAxIiBoZWlnaHQ9IjE3MCIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIiB2ZXJzaW9uPSIxLjEiLz4=)

> [!note]+ Use cases
> > [!note]+ Actor
> > - **Customer: **This actor can book one or more movie tickets for any movie as well as modify and cancel the booking. They also need to pay for the movie tickets that they booked.
> > - **Ticket agent:** The ticket agent will assist the customer and perform almost all the tasks that a customer can do, such as creating a booking of the movie
> > ticket on behalf of the customer, except for modifying and canceling a booking.
> > - **Admin:** This can add, remove, or update a show and movie.
> > - **System:** This is responsible for sending out notifications for new movies, bookings, cancellations, etc.
> 
> > [!note]+ Include relationship
> > - The “Create booking” use case has an include relationship with the “Reserve seat” use case, since the booking creation process includes reserving a seat on a seating map.
> > - The “Pay using cash” and “Pay using credit card” use cases have an include relationship with the “Send booking notification” use case, since once the payment has been made and verified, only then will the system generate a notification.
> > - The “Cancel booking” use case has an include relationship with the “Refund payment” use case, since this is part of the process.
> > The “Add movie” use case has an include relationship with the “Send new movie notification” use case, since a notification will only be sent when an admin adds a new movie.
> > - The “Cancel booking,” “Delete movie,” and “Delete show” use cases have an include relationship with the “Send cancellation notification” use case, since a notification will only be sent when an admin cancels the show or the movie or a customer cancels their booking.
> 
> ![](images/ticket-booking-system-01.png)
> 
> > [!note]+ Class diagram
> > > [!note]+ Composition
> > > ![](images/ticket-booking-system-02.png)
> > 
> > > [!note]+ Aggregation
> > > ![](images/ticket-booking-system-03.png)
> > 
> > ![](images/ticket-booking-system-04.png)
> 
> > [!note]+ Handle concurrency booking
> 

> [!note]+ Class diagram
> ![](images/ticket-booking-system-05.png)
> 
> ![](images/ticket-booking-system-06.png)
> 
> ![](images/ticket-booking-system-07.png)

> [!note]+ Sequence diagram
> > [!note]+ Booking
> > ```mermaid
> > sequenceDiagram
> >     participant Customer
> >     participant Catalog
> >     participant Movie
> >     participant ShowTime
> >     participant System
> > 
> >     Customer->>Catalog: searchMovie()
> >     Catalog-->>Customer: return Movie
> > 
> >     Customer->>Movie: getShowTime()
> >     Movie-->>Customer: return ShowTime
> > 
> >     Customer->>ShowTime: showAvailableSeats()
> > 
> >     alt seatStatus = available
> >         ShowTime-->>Customer: return Seats
> >         Customer->>ShowTime: bookSeat(Seat)
> >         ShowTime->>System: requestPayment()
> >         System-->>ShowTime: seatStatus = booked
> >     else seatStatus = unavailable
> >         ShowTime-->>Customer: no seats available
> >     end
> > 
> > ```
> 
> > [!note]+ Payment
> > ```mermaid
> > sequenceDiagram
> >     participant Customer
> >     participant Payment
> >     participant System
> >     participant Booking
> >     participant Seat
> > 
> >     Customer->>Payment: initiatePayment(bookingFee)
> >     Payment->>System: process payment
> >     System-->>Payment: payment performed
> > 
> >     alt paymentStatus = completed
> >         Payment-->>Customer: payment completed
> >         Payment->>Booking: createBooking()
> >         Booking-->>Payment: booking created
> >         Booking->>System: bookingStatus = confirmed
> >         Payment->>Customer: sendNotification(Booking)
> >     else paymentStatus = declined
> >         Payment-->>Customer: payment declined
> >         Payment->>Seat: revert seatStatus
> >         Seat-->>Payment: seatStatus = available
> >         Payment-->>Customer: booking declined
> >     end
> > 
> > ```
> 
> > [!note]+ Cancel
> > ```mermaid
> > sequenceDiagram
> >     participant Customer
> >     participant System
> >     participant Booking
> >     participant Seat
> > 
> >     Customer->>System: cancelBooking()
> >     System->>Booking: updateBookingStatus(canceled)
> >     Booking-->>System: bookingStatus updated
> >     System->>Seat: updateSeatStatus(available)
> >     Seat-->>System: seatStatus updated
> >     System-->>Customer: refund payment
> >     System->>Customer: sendNotification(cancellationDetails)
> > 
> > ```

> [!note]+ Activity diagram
> > [!note]+ Booking
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Customer searches for a movie]
> >     B -->|By title| C[Is movie available?]
> >     B -->|By language| C
> >     B -->|By genre| C
> >     B -->|By release date| C
> >     C -->|Yes| D[Customer selects an available show]
> >     C -->|No| E[Inform customer of the unavailability]
> >     D --> F[Customer selects an available seat type]
> >     F -->|Silver| G[Customer selects a payment method]
> >     F -->|Gold| G
> >     F -->|Platinum| G
> >     G -->|Customer inserts credit card| H[Transaction is successful?]
> >     G -->|Customer pays cash| H
> >     H -->|Yes| I[System sends a success message]
> >     H -->|No| A
> >     I --> J[Customer receives the movie ticket]
> >     J --> K[End]
> > ```
> 
> > [!note]+ Cancel
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Admin searches a movie title]
> >     B --> C[Admin clicks on the appropriate movie]
> >     C --> D[Admin selects the show they want to delete]
> >     D --> E[Admin deletes show]
> >     E --> F[Cancellation notification email is sent to all users who made a booking of that show]
> >     F -->|User confirms refund on the cancellation notification email| G[User payment status is set as refunded]
> >     F -->|No| H[User payment is set as pending]
> >     G --> I[End]
> >     H --> I
> > ```

> [!note]+ Code
> > [!note]+ JS
> > ```javascript
> > // Enumerations
> > const PaymentStatus = Object.freeze({
> >   PENDING, 
> >   CONFIRMED, 
> >   DECLINED, 
> >   REFUNDED
> > });
> > 
> > const BookingStatus = Object.freeze({
> >   PENDING, 
> >   CONFIRMED, 
> >   CANCELLED,
> >   DENIED, 
> >   REFUNDED
> > });
> > 
> > const SeatStatus = Object.freeze({
> >   AVAILABLE,
> >   BOOKED,
> >   RESERVED
> > });
> > 
> > 
> > // Person is an abstract class
> > class Person {
> >   [[name]];
> >   [[address]];
> >   [[email]];
> >   [[phone]];
> > 
> >   constructor(name, address, phone, email) {
> >     if (this.constructor === Person) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#name = name;
> >       this.#address = address;
> >       this.#phone = phone;
> >       this.#email = email;
> >     }
> >   }
> > }
> > 
> > class Customer extends Person {
> >   constructor(name, address, phone, email) {
> >     this.#bookings = new Array(); // List of bookings
> >     super(name, address, phone, email)
> >   }
> >   
> >   // booking here refers to an instance of the Booking class
> >   createBooking(booking) {}
> >   updateBooking(booking) {}
> >   deleteBooking(booking) {}
> > }
> > 
> > class Admin extends Person {
> >   // show here refers to an instance of the ShowTime class
> >   addShow(show) {}
> >   updateShow(show) {}
> >   deleteShow(show) {}
> >   addMovie(movie) {}
> >   deleteMovie(movie) {}
> > }
> > 
> > class TicketAgent extends Person {
> >   // booking here refers to an instance of the Booking class
> >   createBooking(booking) {}
> > }
> > 
> > 
> > // Seat is an abstract class
> > class Seat {
> >   [[seatNo]];
> >   [[status]];
> > 
> >   // Data members
> >   constructor(seatNo, status) {
> >     if (this.constructor === Seat) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#seatNo = seatNo;
> >       this.#status = status; // Refers to the SeatStatus enum
> >     }
> >   }
> > 
> >   // Member functions
> >   isAvailable() { }
> >   setSeat() { }
> >   setRate() { }
> > }
> > 
> > class Platinum extends Seat {
> >   [[rate]];
> > 
> >   constructor(seatNo, status, rate) {
> >     this.#rate = rate;
> >     super(seatNo, status);
> >   }
> >   
> >   setSeat() {
> >     // functionality 
> >   }
> >   setRate() {
> >     // functionality 
> >   }
> > }
> > 
> > class Gold extends Seat {
> >   [[rate]];
> > 
> >   constructor(seatNo, status, rate) {
> >     this.#rate = rate;
> >     super(seatNo, status);
> >   }
> >   
> >   setSeat() {
> >     // functionality 
> >   }
> >   setRate() {
> >     // functionality 
> >   }
> > }
> > 
> > class Silver extends Seat {
> >   [[rate]];
> > 
> >   constructor(seatNo, status, rate) {
> >     this.#rate = rate;
> >     super(seatNo, status);
> >   }
> >   
> >   setSeat() {
> >     // functionality 
> >   }
> >   setRate() {
> >     // functionality 
> >   }
> > }
> > 
> > 
> > class Movie {
> >   [[title]];
> >   [[genre]];
> >   [[release_date]];
> >   [[language]];
> >   [[duration]];
> > 
> >   // Data members
> >   constructor(title, genre, language, release_date, duration) {
> >     this.#title = title;
> >     this.#genre = genre;
> >     // release_date attribute represent date and time
> >     this.#release_date = release_date;
> >     this.#language = language;
> >     this.#duration = duration;
> >     this.#shows = []; // List of shows
> >   }
> > }
> > 
> > class ShowTime {
> >   [[showId]];
> >   [[startTime]];
> >   [[date]];
> >   [[duration]];
> > 
> >   // Data members
> >   constructor(showId, startTime, date, duration) {
> >     this.#showId = showId;
> >     // startTime and date attributes represent date and time
> >     this.#startTime = startTime;
> >     this.#date = date;
> >     this.#duration = duration;
> >     this.#seats = new Array(); // List of seats
> >   }
> > 
> >   // Displays the list of available seats
> >   showAvailableSeats() {}
> > }
> > 
> > class MovieTicket{
> >   [[ticketId]]; 
> >   [[seat]]; 
> >   [[movie]];
> >   [[show]];
> > 
> >   // Data members
> >   constructor(ticketId, seat, movie, show) {
> >     this.#ticketId = ticketId;
> >     this.#seat = seat; // References an instance of the Seat class
> >     this.#movie = movie; // References an instance of the Movie class
> >     this.#show = show; // References an instance of the ShowTime class
> >   }
> > }
> > 
> > class City {
> >   [[name]]; 
> >   [[state]];
> >   [[zipCode]];
> >   [[cinemas]];
> > 
> >   // Data members
> >   constructor(name, state, zipCode) {
> >     this.#name = name;
> >     this.#state = state;
> >     this.#zipCode = zipCode; 
> >     this.#cinemas = new Array(); // List of cinemas
> >   }
> > }
> > 
> > class Cinema {
> >   [[cinemaId]];
> >   [[city]];
> > 
> >   // Data members
> >   constructor(cinemaId, city) {
> >     this.#cinemaId = cinemaId;
> >     this.#city = city;  // Refers to an instance of the City class
> >     this.#halls = new Array(); // List of halls
> >   }
> > }
> > 
> > class Hall {
> >   [[hallID]];
> > 
> >   // Data members
> >   constructor(hallId) {
> >     this.#hallId = hallId;
> >     this.#shows = new Array(); // List of shows
> >   }
> > 
> >   // Returns list of shows
> >   findCurrentShows() {}
> > }
> > 
> > // Payment is an abstract class
> > class Payment {
> >     [[amount]];
> >     [[timestamp]];
> >     [[status]];
> > 
> >     // Data members
> >     constructor(amount, timestamp, status) {
> >         if (this.constructor === Payment) {
> >             throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else {
> >             this.#amount = amount;
> >             this.#timestamp = timestamp;
> >             this.#status = status; // Refers to the PaymentStatus enum
> >         }
> >     }
> > 
> >     makePayment() { }
> > }
> > class Cash extends Payment{
> >     makePayment(){
> >         // functionality
> >     }
> > }
> > class CreditCard extends Payment{
> >     [[nameOnCard]];
> >     [[cardNumber]];
> >     [[billingAddress]];
> >     [[code]];
> > 
> >     // Data members
> >     constructor(amount, timestamp, status, nameOnCard, cardNumber, billingAddress, code) {
> >         this.#nameOnCard = nameOnCard;
> >         this.#cardNumber = cardNumber;
> >         this.#billingAddress = billingAddress;
> >         this.#code = code;
> >         super(amount, timestamp, status)
> >     }
> > 
> >     makePayment(){
> >         // functionality
> >     }
> > }
> > 
> > // Notification is an abstract class
> > class Notification {
> >   [[notificationId]];
> >   [[createdOn]];
> >   [[content]];
> > 
> >   constructor(notificationId, createdOn, content) {
> >     if (this.constructor === Notification) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#notificationId = notificationId;
> >       this.#createdOn = createdOn;
> >       this.#content = content;
> >     }
> >   }
> > 
> >   // person here refers to an instance of the Person class 
> >   sendNotification(person) {};
> > }
> > 
> > class EmailNotification extends Notification {
> >   // person here refers to an instance of the Person class 
> >   sendNotification(person) {
> >     // functionality 
> >   }
> > }
> > 
> > class PhoneNotification extends Notification {
> >   // person here refers to an instance of the Person class 
> >   sendNotification(person) {
> >     // functionality 
> >   }
> > }
> > 
> > class Booking {
> >   [[bookingId]];
> >   [[amount]];
> >   [[totalSeats]];
> >   [[createdOn]];
> >   [[isBooked]];
> >   [[payment]];
> >   [[show]];
> > 
> >   // Data members
> >   constructor(bookingId, amount, totalSeats, createdOn, status, payment) {
> >     this.#bookingId = bookingId;
> >     this.#amount = amount;
> >     this.#totalSeats = totalSeats;
> >     this.#createdOn = createdOn;
> >     this.#status = status; // BookingStatus enum
> > 
> >     // Instances of classes
> >     this.#payment = payment;
> >     this.#tickets = new Array(); // List of movie tickets
> >     this.#seats = new Array(); // List of seats
> >   }
> > }
> > ```
> 
> > [!note]+ C#
> > ```c#
> > // Enumerations
> > enum PaymentStatus {
> >   PENDING, 
> >   CONFIRMED, 
> >   DECLINED, 
> >   REFUNDED
> > }
> > 
> > enum BookingStatus {
> >   PENDING, 
> >   CONFIRMED, 
> >   CANCELLED,
> >   DENIED, 
> >   REFUNDED
> > }
> > 
> > enum SeatStatus {
> >   AVAILABLE,
> >   BOOKED,
> >   RESERVED
> > }
> > 
> > // Person is an abstract class
> > public abstract class Person {
> >   private string name;
> >   private string address;
> >   private string phone;
> >   private string email;
> > }
> > 
> > class Customer : Person {
> >   private List<Bookings> bookings; // List of bookings
> > 
> >   // booking here refers to an instance of the Booking class
> >   public bool CreateBooking(Booking booking);
> >   public bool UpdateBooking(Booking booking);
> >   public bool DeleteBooking(Booking booking);
> > }
> > 
> > class Admin : Person {
> >   // show here refers to an instance of the ShowTime class
> >   public bool AddShow(Show show);
> >   public bool UpdateShow(Show show);
> >   public bool DeleteShow(Show show);
> >   public bool AddMovie(Movie movie);
> >   public bool DeleteMovie(Movie movie);
> > }
> > 
> > class TicketAgent : Person {
> >   // booking here refers to an instance of the Booking class
> >   public bool CreateBooking(Booking booking);
> > }
> > 
> > // Seat is an abstract class
> > public abstract class Seat {
> >   // Data members
> >   private string seatNo;
> >   private SeatStatus status; // Refers to the SeatStatus enum
> >   
> >   // Member functions
> >   public bool IsAvailable();
> >   public abstract void SetSeat();
> >   public abstract void SetRate();
> > }
> > 
> > class Platinum : Seat {
> >   private double rate;
> >   public override void SetSeat() {
> >     // definition
> >   }
> >   public override void SetRate() {
> >     // definition
> >   }
> > }
> > 
> > class Gold : Seat {
> >   private double rate;
> >   public override void SetSeat() {
> >     // definition
> >   }
> >   public override void SetRate() {
> >     // definition
> >   }
> > }
> > 
> > class Silver : Seat {
> >   private double rate;
> >   public override void SetSeat() {
> >     // definition
> >   }
> >   public override void SetRate() {
> >     // definition
> >   }
> > }
> > class Movie {
> >   // Data members
> >   private string title;
> >   private string genre;
> >   // The DateTime datatype represents and deals with both date and time
> >   private DateTime releaseDate;
> >   private string language;
> >   private int duration;
> >   private List<ShowTime> shows;
> > }
> > 
> > class ShowTime {
> >   // Data members
> >   private int showId;
> > 
> >   // The DateTime datatype represents and deals with both date and time
> >   private DateTime startTime;
> >   private DateTime date;
> >   private int duration;
> >   private List<Seat> seats;
> > 
> >   // Displays the list of available seats
> >   public void ShowAvailableSeats();
> > }
> > 
> > class MovieTicket {
> >   // Data members
> >   private int ticketId;
> >   private Seat seat;
> >   private Movie movie;
> >   private ShowTime show;
> > }
> > 
> > class City {
> >   // Data members
> >   private string name;
> >   private string state;
> >   private int zipCode;
> >   private List<Cinema> cinemas;
> > }
> > 
> > class Cinema {
> >   // Data members
> >   private int cinemaId;
> >   private List<Hall> halls;
> >   private City city;
> > }
> > 
> > class Hall {
> >   // Data members
> >   private int hallId;
> >   private List<ShowTime> shows;
> > 
> >   // Returns list of shows
> >   public List<ShowTime> FindCurrentShows();
> > }
> > // Payment is an abstract class
> > public abstract class Payment {
> >   // Data members
> >   private double amount;
> >   
> >   // The DateTime datatype represents and deals with both date and time.
> >   private DateTime timestamp;
> >   private PaymentStatus status;
> >   
> >   public abstract bool MakePayment();
> > }
> > 
> > class Cash : Payment {
> >     public override bool MakePayment() {
> >         // functionality
> >     }
> > }
> > 
> > class CreditCard : Payment {
> >     // Data members
> >     private string nameOnCard;
> >     private string cardNumber;
> >     private string billingAddress;
> >     private int code;
> >     
> >     public override bool MakePayment() {
> >         // functionality
> >     }
> > }
> > 
> > // Notification is an abstract class
> > public abstract class Notification {
> >   private int notificationId;
> >   // The DateTime datatype represents and deals with both date and time.
> >   private DateTime createdOn;
> >   private string content;
> > 
> >   // person here refers to an instance of the Person class 
> >   public abstract void SendNotification(Person person);
> > }
> > 
> > class EmailNotification : Notification {
> >   // person here refers to an instance of the Person class 
> >   public override void SendNotification(Person person) {
> >     // functionality 
> >   }
> > }
> > 
> > class PhoneNotification : Notification {
> >   // person here refers to an instance of the Person class 
> >   public override void SendNotification(Person person) {
> >     // functionality 
> >   }
> > }
> > 
> > class Booking {
> >   // Data members
> >   private int bookingId;
> >   private int amount;
> >   private int totalSeats;
> > 
> >   // The DateTime datatype represents and deals with both date and time.
> >   private DateTime createdOn;
> > 
> >   // BookingStatus enum
> >   private BookingStatus status;
> > 
> >   // Instances of classes
> >   private Payment payment; 
> >   private List<MovieTicket> tickets;
> >   private List<Seat> seats;
> > }
> > ```