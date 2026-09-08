---
---
# airline-management-system
> [!note]+ Definition
> An airline management system is software that streamlines airline operations by digitizing key processes.
> 
> - **Key Features**:
>     - Manages **flight scheduling**, **staff**, **ticket reservations**, and other essential tasks.
>     - Tracks **aircraft**, **pilots**, and their **availability** at airports.
>     - Provides customers with **complete flight information** for viewing and booking flights online.
>     - Enables admins to **manage all airline activities** through a single platform.
> 
> The system enhances efficiency for both customers and admins by facilitating and controlling airline operations.

> [!note]+ Expectation
> > [!note]+ Reservation
> > - How will the system ensure that multiple users do not have the same seat on the aircraft?
> > - Can one itinerary reserve multiple flights?
> > - Can the customer reserve the whole aircraft?
> 
> > [!note]+ Payment handling
> > - What payment methods can the customer use, for example, credit card or cash?
> > - How does the customer make the payment? Does the customer pay online or in persone?
> > - Will the customer be able to pay in advance for a flight booking, or is a just-in-time (JIT) payment method available?
> 
> > [!note]+ Price variance
> > - Is the price set manually, or does the system calculate the price for each flight?
> > - Does every seat has the same price, or is it calculated based on the seat type?
> > - Does the weekdays and weekends affect the price of the flight?
> > - Is the price of the flight affected by an increase in demand?
> > - How does the duration of the flight affect the payment?
> 
> > [!note]+ Cancellation
> > - Can the customer cancel a flight?
> > - What is the time limit to cancel the flight?
> > - Which type of users are allowed to request a flight cancellation?

> [!note]+ Requirements
> **R1:** A customer should be able to search for flights by the date, departure, and destination airport.
> 
> **R2:** A customer should be able to reserve tickets for available flights. Customers should also be able to book multiple flights at once.
> 
> **R3:** The customer should be allowed to book multiple seats for a single flight.
> 
> **R4:** The system should allow the customer to check flight details, such as available seats, flight schedules, and departure/arrival times.
> 
> **R5:** The admin should be able to add new flights. The admin should be able to update or cancel scheduled flights.
> 
> **R6:** An airline should be able to own multiple aircrafts. The admin should be able to add these aircrafts to the system.
> 
> **R7:** An airline should be able to operate its flights from different airports.
> 
> **R8:** The admin should be able to assign pilots and crew members to flights effectively.
> 
> **R9:** The customer should be able to make payments against their flight reservations.
> 
> **R10:** The customer should be able to cancel their previous reservations.
> 
> **R11:** The front desk officer should be able to reserve tickets, create itineraries, and make flight payments for the customer.
> 
> **R12:** The flight crew should be able to view the schedule for their assigned flights.
> 
> **R13:** The system should send the customer a notification whenever a reservation has been made or canceled or when there is an update for their flight.

> [!note]+ Use case
> > [!note]+ Actors
> > - **Customer:** The customer is the airline's primary actor who can search for flights, create an itinerary, make a payment, and update or cancel the flight reservation.
> > - **Front desk officer:** This actor can perform all the actions that the customer can. The front desk officer can create an itinerary, make payment, update or cancel the flight reservation on behalf of customers, assign them seats, and search for flights.
> > - **Admin:** The admin is in charge of performing numerous operations, like adding aircraft to the system, adding or modifying flights, flight instances, and their schedules, canceling any flight, and assigning crew to the flight.
> > - **System:** This actor is responsible for sending notifications for flight status updates, itinerary changes, and reservation cancellations.
> > - **Crew:** This actor can view the schedules of the assigned flights.
> 
> > [!note]+ Use cases
> > > [!note]+ Customer—front desk officer
> > > - **Update/cancel reservation: **To update or cancel a flight reservation of the customer
> > > - **Login/logout: **To log in or log out of the airline system
> > > - **Reset password:** To reset the password of the account
> > > - **Create itinerary: **To create an itinerary for the customer
> > > - **Assign seat: **To assign a seat to the passenger for the flight
> > > - **Search flights:** To search for flights in the airline management system
> > > - **Make payment: **To pay for the itinerary or flight reservation
> > > - **View itinerary: **To view the details of an itinerary
> > > - **Cancel itinerary: **To cancel the itinerary for the customer
> > 
> > > [!note]+ Admin
> > > - **Add aircraft:** To add a new aircraft to the airline management system
> > > - **Add/modify flight:** To add a new flight or modify it
> > > - **Assign crew: **To assign crew to the flight instance
> > > - **Block/unblock user:** To block or unblock a user in an airline management system
> > > - **Cancel flight: **To cancel the instance of a flight
> > > - **Search flights:** To search for flights in the airline management system
> > 
> > > [!note]+ System
> > > - **New itinerary notification: **To send a notification of a new itinerary to the customer
> > > - **Flight status notification: **To send the flight status update notification to the customer
> > > - **Reservation cancel notification:** To send a reservation cancellation notification to the customer
> > 
> > > [!note]+ Crew
> > > **View flight schedule:** To view the schedule of the assigned flights
> 
> > [!note]+ Relationship
> > > [!note]+ Include
> > > - To create an itinerary, one or more flight reservations should be created to add the passengers to the itinerary. Therefore, the “Create itinerary” use case has an include relationship with both “Create flight reservation” and “Add passenger” use cases.
> > > - While creating a flight reservation, the seat should be assigned to the customer. Therefore, the “Create flight reservation” use case has an include relationship with the “Assign seat” use case.
> > > - Whenever the flight is canceled, its related flight reservations should also be canceled. Hence the “Cancel flight” use case has an include relationship with the “Cancel reservation” use case.
> > > - When an itinerary is created, a notification is sent to the customer. Therefore, the “Create itinerary” use case has an include relationship with the “New itinerary notification” use case.
> > > - If an itinerary is canceled, the payment will be refunded, and a reservation cancellation notification will be sent to the customer. Hence, the “Cancel itinerary” use case has an include relationship with both “Refund payment” and “Reservation cancellation notification” use cases.
> > > - When the flight is canceled, the payment will be refunded, and a reservation cancellation notification will be sent to the customer. Hence, the “Cancel reservation” use case has an include relationship with both “Refund payment” and “Reservation cancellation notification” use cases.
> > 
> > > [!note]+ Extend
> > > When modifying the flight instance, the admin can assign the crew to the flight instance. Therefore, the “Modify flight instance” use case has an extend relationship with the “Assign crew” use case.
> 
> > [!note]+ Diagram
> > ![](images/airline-management-system-01.png)

> [!note]+ Class diagram
> > [!note]+ Seat and flight seat
> > The `Seat` class represents a physical seat in the aircraft. It contains basic information like seat number, seat type, and class. The `FlightSeat` class is derived from the `Seat` class and represents the seat assigned to a specific flight instance. It contains the fare for that particular seat and its reference number.
> 
> > [!note]+ Flight and flight instance
> > The `Flight` class contains information about a particular flight, including the flight number, departure and arrival airports, and the duration of the flight. The `FlightInstance` class represents a single occurrence of a flight, since a flight can fly multiple days in a week.
> 
> ![](images/airline-management-system-02.png)

> [!note]+ Sequence diagram
> > [!note]+ Reserve a flight
> > ```mermaid
> > sequenceDiagram
> >     participant Customer
> >     participant SearchCatalog
> >     participant System
> >     participant FlightReservation
> >     participant Payment
> >     participant FlightSeat
> > 
> >     Customer->>SearchCatalog: searchFlight()
> >     SearchCatalog-->>Customer: return flightList()
> >     Customer->>System: selectFlight()
> >     alt seats available
> >         System->>System: request seat selection
> >         Customer->>System: selectSeat(Seat)
> >         Customer->>System: request passenger details
> >         Customer->>System: addPassengerDetails()
> >         System->>FlightReservation: createReservation()
> >         System->>Payment: initiatePayment(fare)
> >         Payment->>Payment: process payment
> >         alt payment successful
> >             Payment-->>System: payment fulfilled
> >             FlightReservation->>FlightSeat: setSeatStatus(booked)
> >             FlightSeat-->>FlightReservation: seatStatus updated
> >             FlightReservation->>System: setReservationStatus(confirmed)
> >             System-->>Customer: reservationStatus updated
> >             System-->>Customer: sendReservationDetails()
> >         else payment unsuccessful
> >             System-->>Customer: payment failed
> >         end
> >     else seats unavailable
> >         System-->>Customer: seats unavailable
> >     end
> > ```
> 
> > [!note]+ Can a reservation
> > ```mermaid
> > sequenceDiagram
> >     participant Customer
> >     participant System
> >     participant FlightReservation
> >     participant FlightSeat
> >     participant Payment
> > 
> >     Customer->>System: cancelReservation()
> >     System->>FlightReservation: updateReservationStatus(canceled)
> >     FlightReservation-->>System: reservationStatus updated
> >     FlightReservation->>FlightSeat: updateSeatStatus(available)
> >     FlightSeat-->>FlightReservation: seatStatus updated
> >     FlightReservation->>Payment: paymentRefund(amount)
> >     Payment-->>FlightReservation: payment refunded
> >     FlightReservation-->>Customer: reservation canceled
> >     System-->>Customer: cancel notification
> > ```

> [!note]+ Activity diagram
> > [!note]+ Create an itinerary
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B{Customer chooses an option to create itinerary?}
> >     B -->|Yes| C{Create online?}
> >     B -->|No| D[Go to the front desk officer]
> >     C -->|Yes| E[Select the itinerary option]
> >     C -->|No| D
> >     E --> F[Select departure location]
> >     F --> G[Select destination location]
> >     G --> H{Add another flight?}
> >     H -->|Yes| F
> >     H -->|No| I[Book ticket]
> >     I --> J[End]
> >     D --> J
> > ```
> 
> > [!note]+ Receive payment notification
> > ```mermaid
> > flowchart TD
> >     A[Start  ] --> B[Customer initiates payment  ]
> >     B --> C[System asks for payment]
> >     C -->|3. Customer provides their credit card| D[Customer enters the pin]
> >     C -->|Customer pays cash| E[Transaction is successful?]
> >     D --> E
> >     E -->|Yes| F[Flight reservation is completed]
> >     E -->|No| A
> >     F --> G[8. Customer receives a notification]
> >     G -->|Through email| H[End]
> >     G -->|10. Through sms| H
> > ```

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
> >   DISABLED,
> >   CLOSED,
> >   BLOCKED
> > });
> > 
> > const SeatStatus = Object.freeze({
> >   AVAILABLE,
> >   BOOKED,
> >   CHANCE
> > });
> > 
> > const SeatType = Object.freeze({
> >   REGULAR,
> >   ACCESSIBLE,
> >   EMERGENCY_EXIT,
> >   EXTRA_LEG_ROOM
> > });
> > 
> > const SeatClass = Object.freeze({
> >   ECONOMY,
> >   ECONOMY_PLUS,
> >   BUSINESS,
> >   FIRST_CLASS
> > });
> > 
> > const FlightStatus = Object.freeze({
> >   ACTIVE,
> >   SCHEDULED,
> >   DELAYED,
> >   LANDED,
> >   DEPARTED,
> >   CANCELED,
> >   DIVERTED,
> >   UNKNOWN
> > });
> > 
> > const ReservationStatus = Object.freeze({
> >   REQUESTED,
> >   PENDING,
> >   CONFIRMED,
> >   CHECKED_IN,
> >   CANCELED
> > });
> > 
> > const PaymentStatus = Object.freeze({
> >   PENDING,
> >   COMPLETED,
> >   FAILED,
> >   DECLINED,
> >   CANCELED,
> >   REFUNDED
> > });
> > 
> > class Account {
> >   [[status]];
> >   [[accountId]];
> >   [[username]];
> >   [[password]];
> > 
> >   constructor(status, accountId, username, password) {
> >     this.#status = status; // Refers to the AccountStatus enum
> >     this.#accountId = accountId;
> >     this.#username = username;
> >     this.#password = password;
> >   }
> > 
> >   resetPassword();
> > }
> > 
> > class Passenger {
> >   [[passengerId]];
> >   [[name]];
> >   [[dateOfBirth]];
> >   [[gender]];
> >   [[passportNumber]];
> > 
> >   constructor(passengerId, name, dateOfBirth, gender, passportNumber) {
> >     this.#passengerId = passengerId;  
> >     this.#name = name;
> >     this.#dateOfBirth = dateOfBirth;
> >     this.#gender = gender;
> >     this.#passportNumber = passportNumber;
> >   }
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
> > class Admin extends Person {
> >   constructor(name, address, email, phone, account){
> >     super(name, address, email, phone, account);
> >   }
> >   addAircraft(aircraft);
> >   addFlight(flight);
> >   cancelFlight(flight);
> >   assignCrew(flight);
> >   blockUser(user);
> >   unblockUser(user);
> > }
> > 
> > class Crew extends Person {
> >   constructor(name, address, email, phone, account){
> >     super(name, address, email, phone, account);
> >   }
> >   viewSchedule();
> > }
> > 
> > class FrontDeskOfficer extends Person {
> >   constructor(name, address, email, phone, account){
> >     super(name, address, email, phone, account);
> >   }
> >   viewItinerary();
> >   createItinerary();
> >   createReservation();
> >   assignSeat();
> >   makePayment();
> > }
> > 
> > class Customer extends Person {
> >   [[customerId]];
> >   
> >   constructor(customerId, name, address, email, phone, account){
> >     this.#customerId = customerId;
> >     super(name, address, email, phone, account);
> >   }
> >   viewItinerary();
> >   createItinerary();
> >   createReservation();
> >   assignSeat();
> >   makePayment();
> > }
> > class Seat {
> >   [[seatNumber]];
> >   [[type]];
> >   [[_class]];
> >   constructor(seatNumber, type, _class) {
> >     this.#seatNumber = seatNumber; 
> >     this.#type = type;
> >     this.#_class = _class;
> >   }
> > }
> > 
> > class FlightSeat extends Seat {
> >   [[fare]];
> >   [[status]];
> >   [[reservationNumber]];
> >   constructor(fare, status, reservationNumber, seatNumber, type, _class){
> >     this.#fare = fare;
> >     this.#status = status;
> >     this.#reservationNumber = reservationNumber;
> >     super(seatNumber, type, _class);
> >   }
> > }
> > class Flight {
> >   [[flightNo]];
> >   [[durationMin]];
> >   [[departure]];
> >   [[arrival]];
> >   [[instances]];
> > 
> >   constructor(flightNo, durationMin, departure, arrival) {
> >     this.#flightNo = flightNo; 
> >     this.#durationMin = durationMin;
> >     this.#departure = departure;
> >     this.#arrival = arrival;
> >     this.#instances = new Array();
> >   }
> > }
> > 
> > class FlightInstance {
> >   [[flight]];
> >   [[departureTime]];
> >   [[gate]];
> >   [[status]];
> >   [[aircraft]];
> >   [[seats]];
> >   
> >   constructor(flight, departureTime, gate, status, aircraft, seats) {
> >     this.#flight = flight;  
> >     this.#departureTime = departureTime;
> >     this.#gate = gate;
> >     this.#status = status;
> >     this.#aircraft = aircraft;
> >     this.#seats = seats;
> >   }
> > }
> > 
> > class Itinerary {
> >   [[startingAirport]];
> >   [[finalAirport]];
> >   [[creationDate]];
> >   [[reservations]];
> >   [[passengers]];
> >   constructor(startingAirport, finalAirport, creationDate, reservations, passengers) {
> >     this.#startingAirport = startingAirport; 
> >     this.#finalAirport = finalAirport;
> >     this.#creationDate = creationDate;
> >     this.#reservations = reservations;
> >     this.#passengers = passengers;
> >   }
> >   makeReservation();
> >   makePayment();
> > }
> > 
> > class FlightReservation {
> >   [[reservationNumber]];
> >   [[flight]];
> >   [[seatMap]];
> >   [[status]];
> >   [[creationDate]];
> >   constructor(reservationNumber, flight, seatMap, status, creationDate) {
> >     this.#reservationNumber = reservationNumber;  
> >     this.#flight = flight;
> >     this.#seatMap = seatMap;
> >     this.#status = status;
> >     this.#creationDate = creationDate;
> >   }
> >   fetchReservationDetails(reservationNumber);
> >   getPassengers();
> > }
> > 
> > // Payment is an abstract class
> > class Payment {
> >   [[paymentId]]
> >   [[amount]];
> >   [[status]];
> >   [[timestamp]];
> >   constructor(paymentId, amount, timestamp, status) {
> >     if (this.constructor == Payment) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#paymentId = paymentId;
> >       this.#amount = amount;
> >       this.#timestamp = timestamp;
> >       this.#status = status; // Refers to the PaymentStatus enum
> >     }
> >   }
> >   makePayment() { }
> > }
> > class Cash extends Payment{
> >   constructor(paymentId, amount, timestamp, status) {
> >     super(paymentId, amount, timestamp, status);
> >   }
> >   makePayment(){
> >     // functionality
> >   }
> > }
> > class CreditCard extends Payment{
> >   [[nameOnCard]];
> >   [[cardNumber]];
> >   constructor(paymentId, amount, timestamp, status, nameOnCard, cardNumber) {
> >     this.#nameOnCard = nameOnCard;
> >     this.#cardNumber = cardNumber;
> >     super(paymentId, amount, timestamp, status);
> >   }
> >   makePayment(){
> >     // functionality
> >   }
> > }
> > 
> > class Airport {
> >   [[name]]; 
> >   [[code]];
> >   [[address]];
> >   [[flights]];
> >   constructor(name, code, address) {
> >     this.#name = name;
> >     this.#code = code;
> >     this.#address = zipaddressCode; 
> >     this.#flights = new Array(); // List of flights
> >   }
> > }
> > 
> > class Aircraft {
> >   [[name]]; 
> >   [[code]];
> >   [[model]];
> >   [[seatCapacity]];
> >   [[seats]];
> >   constructor(name, code, model, seatCapacity, seats) {
> >     this.#name = name;
> >     this.#code = code;
> >     this.#model = model; 
> >     this.#seatCapacity = seatCapacity; 
> >     this.#seats = seats; // List of seats
> >   }
> > }
> > 
> > class Airline {
> >   [[name]]; 
> >   [[code]];
> >   [[flights]];
> >   [[aircrafts]];
> >   [[crew]];
> >   constructor(name, code) {
> >     this.#name = name;
> >     this.#code = code;
> >     this.#flights = new Array(); // List of flights
> >     this.#crew = new Array();
> >     this.#aircrafts = new Array(); // List of aircrafts
> >     // The Airline is a singleton class that ensures it will have only one active instance at a time
> >     var airline = null;
> >   }
> >   // Created a static method to access the singleton instance of Airline
> >     getInstance() {
> >         if (airline == null) {
> >             airline = new Airline;
> >         }
> >         return airline;
> >     }
> > }
> > 
> > 
> > 
> > 
> > ```