---
---
# hotel-management-system
> [!note]+ Definition
> The hotel management system is software designed to streamline hotel operations by digitizing processes like room bookings, staff management, and other essential tasks.
> 
> - **Key Features**:
>     - **Automates notifications and payments**, enhancing flexibility.
>     - Tracks **room availability** and details for a fixed number of rooms.
>     - Enables **managers** to monitor rooms, customers, workers, post available rooms, and generate bills via a single portal.
>     - Allows **customers** to search, view, and book rooms online based on preference and cost, with transparent room information.
>     - Charges guests based on **booking duration**.
> 
> The system simplifies management for hotel managers and improves convenience for customers by facilitating online bookings and operations.

> [!note]+ Expectation
> > [!note]+ Room booking
> > The system has to ensure that no two people can book the same room. 
> > 
> > - How will the system ensure that multiple users do not book the same room?
> > - What type of users are allowed to book a room in the hotel?
> > - Can users book a room in advance?
> 
> > [!note]+ Payment handling
> > - What payment methods can the customer use (for example, credit card or cash)?
> > - How is the payment performed? Does the customer pay online or through a receptionist at the hotel?
> > - Will the customer be able to pay in advance for a room booking, or is a just-in-time(JIT) payment system available?
> 
> > [!note]+ Price variance
> > - How will the booking price be calculated? Or which factors affect the price of a room in the hotel?
> > - How does the location and size of the room affect its price?
> > - How does the booking duration affect the payment?
> 
> > [!note]+ Booking cancellation
> > - Can the user cancel a room booking?
> > - Which type of users are allowed to request a room booking cancelation?

> [!note]+ Requirements
> **R1:** There can be four types of accounts in the system such as housekeeper, receptionist, guest, or server.
> 
> **R2:** The rooms can be of different styles like standard, deluxe, family suite, or business suite.
> 
> **R3:** The system should allow the guests to search for any room and book any of the available rooms.
> 
> **R4:** During room booking, the user will enter the check-in date and the duration of the stay. The user would also have to give some advance payment.
> 
> **R5:** The customer can cancel the booking and a full refund will be provided if the booking is canceled before 24 hours of the check-in time.
> 
> **R6:** The system should send a notification to the customers about the booking status or other information.
> 
> **R7:** All the housekeeping tasks should be logged in and managed by the system.
> 
> **R8:** The system should allow the customer to add services of their own choice like room service, food or kitchen service, or amenity.
> 
> **R9:** Every room should have its own specific key, and there can be a master key that opens a specific set of rooms.
> 
> **R10:** A hotel can have multiple branches of it.
> 
> **Discount:** A discount will be applied to the payment depending on special events such as the new year, branch opening, and so on. The class diagram provided below shows the relationship of `Discount` with the `BillTransaction` class:

> [!note]+ Use case diagram
> > [!note]+ Actor
> > - **Guest: **This is the hotel's primary actor who can book a room, make payment, and change or cancel the reservations.
> > - **Receptionist: **This actor acts as the admin of the system and can perform any task a “Guest” can perform. This can also add, remove, or update the room, check in/check out guests, and issue room keys for guests.
> > - **Manager: **This actor can add or modify an employee and issue a card to an employee of the hotel.
> > - **Housekeeper:** This can add or update the room’s housekeeping status.
> > - **System: **This can send booking notifications to guests.
> > - **Server: **This can add or update room status according to the room change request.
> 
> > [!note]+ Use case
> > > [!note]+ Guest
> > > - **Book room: **To book a room in the hotel
> > > - **Update booking: **To update a room booking in the hotel
> > > - **Login/Logout: **To log in and out of the hotel management system
> > > - **Cancel booking:** To cancel a room booking in the hotel
> > > - **View booking: **To view and verify a room booking
> > > - **Print booking: **To print booking details from the hotel management system
> > > - **Search room/booking:** To search for a room or a booking in the hotel management system
> > > - **Payment: **To pay the room rent to the hotel
> > > - **View account: **To view account details and booking status
> > > - **Register new account: **To register a new account for new guests
> > > - **Return room key:** To return the room key before checkout
> > 
> > > [!note]+ Receptionist
> > > - **Add room: **To add rooms to the hotel management system so guests can book them
> > > - **Update room: **To update room status from available to booked or vice versa
> > > - **Remove room: **To remove a room from the hotel management system so guests can't book it
> > > - **Book room: **To book a room in the hotel
> > > - **Update booking: **To update a room booking in the hotel
> > > - **Login/Logout: **To log in and out of the hotel management system
> > > - **Cancel booking:** To cancel a room booking in the hotel
> > > - **View booking: **To view and verify a room booking
> > > - **Print booking: **To print booking details from the hotel management system
> > > - **Search room/booking:** To search for a room or a booking in the hotel management system
> > > - **View account: **To view account details and booking status
> > > - **Register new account: **To register a new account for new guests
> > > - **Check in guest: **To check in guests to the hotel
> > > - **Check out guest: **To check out guests from the hotel
> > > - **Issue room key: **To issue room keys to guests who checked in
> > 
> > > [!note]+ Manager
> > > - **Issue employee card:** To issue employee cards so one can be identified
> > > - **Add/modify employee:** To add a new employee to the hotel management system or to modify the employee's status
> > > - **Add room: **To add rooms to the hotel management system so guests can book them
> > > - **Update room: **To update room status from available to booked or vice versa
> > > - **Remove room: **To remove a room from the hotel management system so guests can't book it
> > > - **Book room: **To book a room in the hotel
> > > - **Update booking: **To update a room booking in the hotel
> > > - **Login/Logout: **To log in and out of the hotel management system
> > > - **Cancel booking:** To cancel a room booking in the hotel
> > > - **View booking: **To view and verify a room booking.
> > > - **Print booking: **To print the booking details from the hotel management system
> > > - **Search room/booking:** To search for a room or a booking in the hotel management system
> > > - **View account: **To view account details and booking status
> > > - **Register new account: **To register a new account for new guests
> > > - **Check in guest: **To check in guests to the hotel
> > > - **Check out guest: **To check out guests from the hotel
> > > - **Issue room key: **To issue room keys to guests who checked in
> > 
> > > [!note]+ System
> > > - **Add/update room charge: **To update the status of the room charge
> > > - **Send booking notification: **To send booking notification to guests
> > 
> > > [!note]+ Housekeeper
> > > **Add/update room housekeeping:** To update the housekeeping status of rooms
> 
> > [!note]+ Relationship
> > > [!note]+ Generalization
> > > - The manager is the boss of the receptionist and has access to everything a receptionist has. Therefore, “Manager” has a generalization relationship with “Receptionist.”
> > > - “Cash” and “Credit card” use cases are used for payments. Hence, both have a generalization relationship with the “Pay ticket” use case.
> > 
> > > [!note]+ Include
> > > - Whenever a guest books a room, the payment will be processed. Hence, the “Book room” use case has an include relationship with “Payment.”
> > > - When a receptionist checks in a guest, a key is issued to the guest. Hence, “Check-in guest” has an include relationship with “Issue room key.”
> > > - When a guest checks out, the key is returned to the receptionist. Hence, “Check-out guest” has an include relationship with “Return room key.”
> > > - If a booking is canceled, the payment will be refunded. Hence the “Cancel booking” use case has an include relationship with “Refund payment.”
> 
> ![](images/hotel-management-system-01.png)

> [!note]+ Class diagram
> ![](images/hotel-management-system-02.png)
> 
> ![](images/hotel-management-system-03.png)

> [!note]+ Sequence diagram
> > [!note]+ Book a room
> > ```mermaid
> > sequenceDiagram
> >     participant G as Guest
> >     participant C as Catalog
> >     participant S as System
> >     participant R as Room
> >     participant B as Booking
> >     participant P as Payment
> > 
> >     alt roomStatus == available
> >         G->>C: searchRoom(price, style)
> >         C-->>G: return roomList
> >         G->>S: selectRoom()
> >         S-->>G: ready to book
> >         S->>B: createBooking(room)
> >         B-->>S: setBookingPrice()
> >         B-->>S: return bookingPrice
> >         S-->>G: ready for payment
> >         S->>P: initiatePayment(bookingPrice)
> >         P->>P: process payment
> >         alt payment successful
> >             P-->>S: payment fulfilled
> >             S->>B: payment successful
> >             B-->>S: paymentStatus_updated
> >             S->>R: setRoomStatus(reserved)
> >             R-->>S: roomStatus_updated
> >             S-->>G: room reserved
> >         else payment unsuccessful
> >             P-->>S: payment failed
> >             S-->>G: payment unsuccessful
> >         end
> >     else roomStatus == unavailable
> >         S-->>G: room unavailable
> >     end
> > ```
> 
> > [!note]+ Check out
> > ```mermaid
> > sequenceDiagram
> >     participant G as Guest
> >     participant R as Receptionist
> >     participant Rm as Room
> >     participant P as Payment
> > 
> >     G->>R: checkout(roomKey)
> >     R->>Rm: getServiceCharges()
> >     Rm-->>R: return charges
> >     R->>G: requestPayment(charges)
> >     R->>P: initiatePayment(charges)
> >     P->>P: process payment
> >     P-->>R: payment complete
> >     R->>Rm: updateRoomStatus(checkedOut)
> >     Rm-->>R: roomStatus updated
> >     R-->>G: checkout successful
> > ```

> [!note]+ Activity diagram
> > [!note]+ Check in
> > **Initial state: **A guest with a room booking comes to the hotel reception for check-in.
> > 
> > **Final state: **The guest successfully checked in at the hotel.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Customer arrives at the hotel counter]
> >     B --> C[Receptionist searches the customer's booking]
> >     C --> D{Validate booking}
> >     D -->|No| A
> >     D -->|Yes| E{See if the room is ready?}
> >     E -->|No| F[Request customer to wait]
> >     E -->|Yes| G[Issue room key]
> >     F --> G
> >     G --> H[Update room's booking status to 'Checked-in']
> >     H --> I[End]
> > ```
> 
> > [!note]+ Cancel room booking
> > ![](images/hotel-management-system-04.png)

> [!note]+ Code
> > [!note]+ JS
> > ```javascript
> > // definition of enumerations used in elevator system
> > const RoomStyle = Object.freeze({
> >     STANDARD, 
> >     DELUXE, 
> >     FAMILY_SUITE, 
> >     BUSINESS_SUITE
> > });
> > 
> > const RoomStatus = Object.freeze({
> >     AVAILABLE, 
> >     RESERVED, 
> >     OCCUPIED, 
> >     NOT_AVAILABLE, 
> >     BEING_SERVICED, 
> >     OTHER
> > });
> > 
> > const BookingStatus = Object.freeze({
> >     REQUESTED, 
> >     PENDING, 
> >     CONFIRMED, 
> >     CANCELLED, 
> >     ABANDONED
> > });
> > 
> > const AccountStatus = Object.freeze({
> >     ACTIVE, 
> >     CLOSED, 
> >     CANCELED, 
> >     BLACKLISTED, 
> >     BLOCKED
> > });
> > 
> > const AccountType = Object.freeze({
> >     MEMBER, 
> >     GUEST, 
> >     MANAGER, 
> >     RECEPTIONIST
> > });
> > 
> > const PaymentStatus = Object.freeze({
> >     UNPAID, 
> >     PENDING, 
> >     COMPLETED, 
> >     FILLED, 
> >     DECLINED, 
> >     CANCELLED, 
> >     ABANDONED, 
> >     SETTLING, 
> >     SETTLED, 
> >     REFUNDED
> > });
> > 
> > class Address {
> >     [[streetAddress]];
> >     [[city]];
> >     [[state]];
> >     [[zipCode]];
> >     [[country]];
> >     constructor(streetAddress, city, state, zipCode, country) {
> >         this.#streetAddress = streetAddress;
> >         this.#city = city;
> >         this.#state = state;
> >         this.#zipCode = zipCode;
> >         this.#country = country;
> >     }
> > }
> > 
> > class Account {
> >     [[id]];
> >     [[password]];
> >     [[status]];
> >     constructor(id, password, status){
> >         this.#id = id;
> >         this.#password = password;
> >         this.#status = status;
> >     }
> >   
> >     resetPassword();
> > }
> > 
> > class Person {
> >     [[name]];
> >     [[address]];
> >     [[email]];
> >     [[phone]];
> >     [[account]];
> >     constructor(name, address, email, phone, account) {
> >         if (this.constructor == Person) {
> >           throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else{
> >             this.#name = name;
> >             this.#address = address;
> >             this.#email = email;
> >             this.#phone = phone;
> >             this.#account = account;
> >         }
> >     }
> > }
> > 
> > class Guest extends Person {
> >     [[totalRoomsCheckedIn]];
> >     constructor(totalRoomsCheckedIn, name, address, email, phone, account){
> >         this.#totalRoomsCheckedIn = totalRoomsCheckedIn;
> >         super(name, address, email, phone, account);
> >     }
> >     getBookings();
> > }
> > 
> > class Receptionist extends Person {
> >     searchMember(name);
> >     createBooking();
> > }
> > 
> > class HouseKeeper extends Person {
> >     assignToRoom();
> > }
> > 
> > class Service {
> >     [[issueAt]];
> >     addInvoiceItem(invoice);
> >     constructor(issueAt) {
> >         if (this.constructor == Service) {
> >           throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else{
> >             this.#issueAt = issueAt;
> >         }
> >     }
> > }
> > 
> > class Amenity extends Service {
> >     [[name]];
> >     [[description]];
> >     constructor(name, description, issueAt) {
> >         this.#name = name;
> >         this.#description = description;
> >         super(issueAt);
> >     }
> > }
> > 
> > class RoomService extends Service {
> >     [[isChargeable]];
> >     [[requestTime]];
> >     constructor(isChargeable, requestTime, issueAt) {
> >         this.#isChargeable = isChargeable;
> >         this.#requestTime = requestTime;
> >         super(issueAt);
> >     }
> > }
> > 
> > class KitchenService extends Service {
> >     [[description]];
> >     constructor(description, issueAt) {
> >         this.#description = description;
> >         super(issueAt);
> >     }
> > }
> > 
> > class Invoice {
> >     [[amount]]; 
> >     constructor(amount) {
> >         this.#amount = amount;
> >     }
> >     createBill();
> > }
> > 
> > class RoomBooking {
> >     [[reservationNumber]];
> >     [[startDate]];
> >     [[durationInDays]];
> >     [[status]];
> >     [[checkin]];
> >     [[checkout]];
> >     [[guestId]];
> >     [[room]];
> >     [[invoice]];
> >     [[notifications]];
> >     constructor(reservationNumber, startDate, durationInDays, status, checkin,
> >     checkout, guestID, room, invoice) {
> >         this.#reservationNumber = reservationNumber;
> >         this.#startDate = startDate;
> >         this.#durationInDays = durationInDays;
> >         this.#status = status;
> >         this.#checkin = checkin;
> >         this.#checkout = checkout;
> >         this.#guestID = guestID;
> >         this.#room = room;
> >         this.#invoice = invoice;
> > 
> >         this.#notifications = new Array();
> >     }
> >     static fectchDetails(reservationNumber);
> > }
> > 
> > // BillTransaction is an abstract class
> > class BillTransaction {
> >     [[creationDate]];
> >     [[amount]];      
> >     [[status]];
> > 
> >     constructor(creationDate, amount, status) {
> >         if (this.constructor == Notification) {
> >           throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else {
> >             this.#creationDate = creationDate;
> >             this.#amount = amount;
> >             this.#status = status;
> >         }
> >     }
> > 
> >     initiateTransaction();
> > }
> > 
> > class CheckTransaction extends BillTransaction {
> >     [[bankName]];
> >     [[checkNumber]];
> > 
> >     constructor(bankName, checkNumber, creationDate, amount, status) {
> >         this.#bankName = bankName;
> >         this.#checkNumber = checkNumber;
> >         super(creationDate,amount,status);
> >     }
> > 
> >     initiateTransaction() {
> >         // functionality 
> >     }
> > }
> > 
> > class CreditCardTransaction extends BillTransaction {
> >     [[nameOnCard]];
> >     [[zipCode]];
> > 
> >     constructor(nameOnCard, zipCode, creationDate, amount, status) {
> >         this.#nameOnCard = nameOnCard;
> >         this.#zipCode = zipCode;
> >         super(creationDate,amount,status);
> >     }
> > 
> >     initiateTransaction() {
> >         // functionality 
> >     }
> > }
> > 
> > class CashTransaction extends BillTransaction {
> >     [[cashTendered]];
> > 
> >     constructor(cashTendered, creationDate, amount, status) {
> >         this.#cashTendered = cashTendered;
> >         super(creationDate,amount,status);
> >     }
> > 
> >     initiateTransaction() {
> >         // functionality 
> >     }
> > }
> > 
> > // Notification is an abstract class
> > class Notification {
> >     [[notificationId]];
> >     [[createdOn]];
> >     [[content]];
> >     constructor(notificationId, createdOn, content) {
> >         if (this.constructor == Notification) {
> >           throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else {
> >             this.#notificationId = notificationId;
> >             this.#createdOn = createdOn;
> >             this.#content = content;
> >         }
> >     }
> >     // account here refers to an instance of the Account class 
> >     sendNotification(person){};
> > }
> > 
> > class SMSNotification extends Notification {
> >     constructor(){
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(person){
> >         // functionality 
> >     }
> > }
> > 
> > class EmailNotification extends Notification {
> >     constructor(){
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(person){
> >         // functionality 
> >     }
> > }
> > 
> > class Room {
> >     [[roomNumber]];
> >     [[style]];
> >     [[status]];
> >     [[bookingPrice]];
> >     [[isSmoking]];
> >     [[keys]];
> >     [[housekeepingLog]];
> >     constructor(roomNumber, style, status, bookingPrice, isSmoking) {
> >         this.#roomNumber = roomNumber;
> >         this.#style = style;
> >         this.#status = status;
> >         this.#bookingPrice = bookingPrice;
> >         this.#isSmoking = isSmoking;
> > 
> >         this.#keys = new Array();
> >         this.#housekeepingLog = new Array();
> >     }
> > 
> >     isRoomAvailable();
> >     checkin();
> >     checkout();
> > }
> > 
> > class RoomKey {
> >     [[keyId]];
> >     [[barcode]];
> >     [[issuedAt]];
> >     [[isActive]];
> >     [[isMaster]];
> >     constructor(keyId, barcode, issuedAt, isActive, isMaster){
> >         this.#keyId = keyId;
> >         this.#barcode = barcode;
> >         this.#issuedAt = issuedAt;
> >         this.#isActive = isActive;
> >         this.#isMaster = isMaster;
> >     }
> >     assignRoom(room);
> > }
> > 
> > class RoomHousekeeping
> > {
> >     [[description]];
> >     [[startDatetime]];
> >     [[duration]];
> >     [[housekeeper]];
> >     constructor(description, startDatetime, duration, housekeeper){
> >         this.#description = description;
> >         this.#startDatetime = startDatetime;
> >         this.#duration = duration;
> >         this.#housekeeper = housekeeper;
> >     }
> >     addHousekeeping(room);
> > }
> > ```