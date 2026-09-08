---
---
# car-rental
> [!note]+ Definition
> The car rental system is an application designed to manage short-term vehicle rentals, ranging from hours to weeks, with offices in multiple city locations, primarily near airports or urban areas.
> 
> - **Key Features**:
>     - Maintains a **client database** with names, addresses, and contact numbers.
>     - Allows members to **reserve, hire, or return cars** across different locations.
>     - Reservations require **pickup/drop-off locations, vehicle type, and date/time** specifications.

> [!note]+ Expectation
> - What types of vehicles will that system support?
> - How can we identify the specific vehicle?
> - Is it possible to search a vehicle using its name or type?
> - Can we search for a vehicle by its model number?
> - Does a car rental system assign a driver to its customer?
> - Does a car rental system provide roadside assistance to its customer?
> - Can the member be able to cancel a reservation?
> - Which member is allowed to request a vehicle reservation cancelation and when?
> - How can customers pay at different branch locations and by different methods (cash, credit, or cheque)?
> - If there are multiple branches of the car rental system, how will the
> system keep track of the customer having already paid at a particular
> branch?
> 
> > [!note]+ Design pattern
> > Abstract Factory Pattern: This pattern can be used to create families of related or dependent objects. In the context of a car rental system, it can be used to handle the creation of different types and subtypes of vehicles (e.g., cars, vans, motorcycles, trucks).
> > Factory Method Pattern: This pattern allows the creation of objects without specifying their concrete classes. For example, it can be used to allow different types of users (customers, receptionists) to create their specific types of objects (reservations, equipment, services).
> > Observer Pattern: This pattern is used to keep track of events. In a car rental system, it can be used to track events related to vehicle reservations, such as changes in reservation status, cancellations, and notifications about fines.
> > Decorator Pattern: This pattern is useful for adding optional features to an object dynamically. It can be used to add optional equipment (e.g., ski rack, child seat, navigation) and services (e.g., driver, Wi-Fi, roadside assistance) to reservations.
> > Command Pattern: This pattern is used to encapsulate requests as objects, allowing for queuing, logging, and potentially undoing operations. It can be used for actions like reservation, cancellation, and vehicle return in a car rental system.
> > State Pattern: This pattern is used to manage the state transitions of an object. In a car rental system, it can be used to manage the state transitions of a reservation (e.g., reserved, rented, returned) and enforce rules like fines for late returns.
> > Composite Pattern: This pattern is used to represent part-whole hierarchies. In a car rental system, it can be used to represent the hierarchical structure of vehicle types and subtypes.
> > Chain of Responsibility Pattern: This pattern is used to process requests in a chain, where each handler can either handle the request or pass it to the next handler. It can be used to process events related to reservations and services in a car rental system.
> > Strategy Pattern: This pattern is used to select an algorithm at runtime. In a car rental system, it can be used to handle different pricing strategies for rentals based on factors like vehicle type, subtype, and additional services.
> > Command Pattern: This pattern is also useful in encapsulating commands related to managing branches, parking stalls, and other administrative tasks in the system.

> [!note]+ Requirement
> **R1:** There can be two types of users in the car rental system, i.e., customers and receptionists.
> 
> **R2:** The system should handle multiple types of vehicles. Initially, the system should cater to the following vehicles: cars, trucks, vans, and motorcycles.
> 
> **R3:** There can be multiple subtypes for vehicles. The car type can be economy, luxury, standard, and compact. The van type can be passenger or cargo. Moreover, the motorcycle type can be cruiser, touring, or sports.The truck type can be light, medium, or high-duty.
> 
> **R4:** The system should be able to keep a record of who reserved a particular vehicle and on which date the vehicle was issued.
> 
> **R5:** The system should be able to find out how many vehicles have been rented out by the specific customer.
> 
> **R6:** The customers should be able to cancel their reservations.
> 
> **R7:** To keep track of all events related to the vehicle, the system should maintain a vehicle log.
> 
> **R8:** The system should allow the users to add equipment to the reservations like a ski rack, child seat, and navigation.
> 
> **R9:** The system should allow the users to add services to the reservations like a driver, Wi-Fi, and roadside assistance.
> 
> **R10:** The system should send a notification to the customer and generate a fine if the vehicle is not returned within the due date.
> 
> **R11:** The system should allow the user to search the vehicles by type or model.
> 
> **R12:** A system should be able to manage the multiple branches of the car rental system.
> 
> **R13:** Every branch of the car rental system should have parking stalls to park the vehicles.
> 
> Barcode Scanner: Each vehicle should have a unique barcode associated with it, and the system should be able to scan the barcode of every vehicle.

> [!note]+ Use case
> > [!note]+ Actor
> > **Member: **This is the primary actor of the system who can reserve a vehicle, make payment, and change or cancel the reservations of the vehicle.
> > 
> > - **Receptionist: **This actor acts as the system’s admin and can perform any task a “Member” can perform. This can also add, remove, or modify the vehicle or its reservations and update logs.
> > - **Worker: **This actor can update logs, return vehicles, and pay bills.
> > - **System: **This can send notifications related to reservation to members.
> 
> > [!note]+ Use cases
> > ### Member
> > 
> > - **Create a new account: **To create a new account on the system
> > - **Update/cancel account: ** To update account information or to cancel an account
> > - **Login/Logout: **To log in and out of the car rental system
> > - **Search vehicle inventory: **To search for vehicles from the inventory
> > - **Make a reservation:** To make a reservation for a vehicle
> > - **Cancel reservation: **To cancel the reservation of the vehicle
> > - **Update reservation: **To update the reservation information of the vehicle
> > - **Return vehicle: **To return the vehicle to the car rental facility
> > - **Pickup vehicle:** To pick up the vehicle from the car rental facility
> > - **Pay bill: **To pay vehicle rent
> > 
> > ### Receptionist
> > 
> > - **Create a new account: **To create a new account on the system
> > - **Update/cancel account: ** To update account information or to cancel an account
> > - **Login/Logout: **To log in and out of the car rental system
> > - **Search vehicle inventory: **To search for vehicles from the inventory
> > - **Make a reservation:** To make a reservation for a vehicle
> > - **Cancel reservation: **To cancel the reservation of the vehicle
> > - **Update reservation: **To update the reservation information of the vehicle
> > - **Add vehicle: **To add a new vehicle to the car rental system
> > - **Remove vehicle: **To remove a vehicle from the car rental system
> > - **Modify vehicle: **To modify a vehicle status or information from the car rental system
> > - **Update log: **To update the vehicle log
> > 
> > ### System
> > 
> > - **Send overdue notification:** To send a notification if the date and time for vehicle return are passed
> > - **Send reservation notification:** To send a notification of the reservation made
> > - **Send reservation canceled notification:** To send a notification of any canceled reservation
> 
> ![](images/car-rental-01.png)

> [!note]+ Class diagram
> ![](images/car-rental-02.png)
> 
> ![](images/car-rental-03.png)

> [!note]+ Sequence diagram
> > [!note]+ Reservation
> > ```mermaid
> > sequenceDiagram
> >     participant M as Member
> >     participant C as Catalog
> >     participant S as System
> >     participant R as Reservation
> >     participant P as Payment
> > 
> >     alt vehicle available
> >         M->>C: searchVehicle()
> >         C-->>M: return vehicleList
> >         M->>S: selectVehicle()
> >         S->>R: createReservation()
> >         R-->>S: reservation fee
> >         S->>P: requestPayment(fee)
> >         P->>P: process_payment
> >         alt payment successful
> >             P-->>S: payment_complete
> >             S->>R: updateReservationStatus()
> >             R-->>S: reservationStatus_updated
> >             S-->>M: vehicle_reserved
> >         else payment unsuccessful
> >             P-->>S: payment_failed
> >             S->>R: deleteReservation()
> >             S-->>M: reservation_unsuccessful
> >         end
> >     else vehicle unavailable
> >         S-->>M: vehicle_unavailable
> >     end
> > ```
> 
> > [!note]+ Cancel
> > ```mermaid
> > sequenceDiagram
> >     participant M as Member
> >     participant S as System
> >     participant R as Reservation
> >     participant V as Vehicle
> >     participant P as Payment
> > 
> >     M->>S: cancelReservation()
> >     S->>R: updateReservationStatus(canceled)
> >     R-->>S: reservationStatus_updated
> >     S->>V: updateVehicleStatus(available)
> >     V-->>S: vehicleStatus_updated
> >     S->>P: paymentRefund(amount)
> >     P-->>S: payment_refunded
> >     S-->>M: reservation_canceled
> >     S-->>M: cancel_notification
> > ```

> [!note]+ Activity diagram
> > [!note]+ Vehicle pickup
> > **Initial state: **A member with a vehicle booking comes to the rent-a-car reception to pick up the vehicle.
> > 
> > **Final state: **The guest either successfully gets the vehicle or the system shows a reservation error.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Receptionist scan vehicle ID]
> >     B --> C[Receptionist scan member ID]
> >     C --> D[Reservation is valid?]
> >     D -->|Yes| E[Update the vehicle status to 'Loaned']
> >     D -->|No| F[Show error]
> >     E --> G[Mark the reservation to 'Completed']
> >     F --> H[End]
> >     G --> H
> > ```
> 
> > [!note]+ Vehicle return
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Receptionist scan vehicle id]
> >     B --> C[Receptionist scan member id]
> >     C --> D[Due date passed?]
> >     D -->|Yes| E[Calculate fine]
> >     E --> F[Add fine to the bill]
> >     D -->|No| G[Is vehicle damaged?]
> >     F --> G
> >     G -->|Yes| H[Calculate fine]
> >     H --> I[Add fine to the bill]
> >     G -->|No| J[Fuel-tank is full?]
> >     I --> J
> >     J -->|Yes| K[Member performs transaction]
> >     J -->|No| L[Calculate fine]
> >     L --> M[Add fine to the bill]
> >     M --> K
> >     K --> N[Update vehicle status]
> >     N --> O[End]
> > ```

> [!note]+ Code
> > [!note]+ JS
> > ```javascript
> > // definition of enumerations used in the car rental system
> > const VehicleStatus = Object.freeze({
> >   AVAILABLE,
> >   RESERVED, 
> >   LOST, 
> >   BEING_SERVICED
> > });
> > 
> > const AccountStatus = Object.freeze({
> >   ACTIVE, 
> >   CLOSED, 
> >   CANCELED, 
> >   BLACKLISTED, 
> >   BLOCKED
> > });
> > 
> > const ReservationStatus = Object.freeze({
> >   ACTIVE, 
> >   PENDING, 
> >   CONFIRMED, 
> >   COMPLETED, 
> >   CANCELED
> > });
> > 
> > const PaymentStatus = Object.freeze({
> >   UNPAID, 
> >   PENDING, 
> >   COMPLETED,  
> >   CANCELED,  
> >   REFUNDED
> > });
> > 
> > const VanType = Object.freeze({
> >   PASSENGER, 
> >   CARGO
> > });
> > 
> > const CarType = Object.freeze({
> >   ECONOMY, 
> >   COMPACT, 
> >   INTERMEDIATE, 
> >   STANDARD, 
> >   FULL_SIZE, 
> >   PREMIUM, 
> >   LUXURY
> > });
> > 
> > const MotorcycleType = Object.freeze({
> >   STANDARD,
> >   CRUISER,
> >   TOURING,
> >   SPORTS,
> >   OFF_ROAD,
> >   DUAL_PURPOSE
> > });
> > 
> > const TruckType = Object.freeze({
> >   LIGHT_DUTY,
> >   MEDIUM_DUTY,
> >   HEAVY_DUTY
> > });
> > 
> > const VehicleLogType = Object.freeze({
> >   ACCIDENT, 
> >   FUELING, 
> >   CLEANING_SERVICE, 
> >   OIL_CHANGE, 
> >   REPAIR, 
> >   OTHER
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
> > class Person {
> >     [[name]];
> >     [[address]];
> >     [[email]];
> >     [[phoneNumber]];
> >     constructor(name, address, email, phoneNumber) {
> >         this.#name = name;
> >         this.#address = address;
> >         this.#email = email;
> >         this.phoneNumber = phoneNumber;
> >     }
> > }
> > 
> > class Driver extends Person {
> >     [[driverId]];
> >     constructor(name, address, phone, email, driverID) {
> >         this.#driverId = driverId;
> >         super(name, address, phone, email);
> >     }
> > }
> > class Account extends Person {
> >     [[accountId]];
> >     [[password]];
> >     [[status]];
> >     constructor(name, address, phone, email, accountId, password, status) {
> >         if (this.constructor == Account) {
> >           throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else{
> >             this.#accountId = accountId;
> >             this.#password = password;
> >             this.#status = status;
> >             super(name, address, phone, email);
> >         }
> >     }
> >     resetPassword();
> > }
> > 
> > class Receptionist extends Account {
> >     [[dateJoined]];
> >     constructor(name, address, phone, email, accountId, password, status, dateJoined) {
> >         this.#dateJoined = dateJoined;
> >         super(name, address, phone, email, accountId, password, status);
> >     }
> >     searchCustomer(name);
> >     addReservation();
> >     cancelReservation();
> >     resetPassword() {
> >         // definition
> >     }
> > }
> > 
> > class Customer extends Account {
> >     [[licenseNumber]];
> >     [[licenseExpiry]];
> >     constructor(name, address, phone, email, accountId, password, status, licenseNumber,licenseExpiry) {
> >         this.#licenseNumber = licenseNumber;
> >         this.#licenseExpiry = licenseExpiry;
> >         super(name, address, phone, email, accountId, password, status);
> >     }
> >     addReservation();
> >     cancelReservation();
> >     getReservations();
> >     resetPassword() {
> >         // definition
> >     }
> > }
> > // Vehicle is an abstract class
> > class Vehicle {
> >   [[vehicleId]];
> >   [[licenseNumber]];
> >   [[passengerCapacity]];
> >   [[hasSunroof]];
> >   [[status]];
> >   [[model]];
> >   [[manufacturingYear]];
> >   [[mileage]];
> >   [[log]];
> > 
> >   constructor(vehicleId, licenseNumber, passengerCapacity, hasSunroof, status, model, manufacturingYear, mileage) {
> >     if (this.constructor == Vehicle) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#vehicleId = vehicleId;
> >       this.#licenseNumber = licenseNumber;
> >       this.#passengerCapacity = passengerCapacity;
> >       this.#hasSunroof = hasSunroof;
> >       this.#status = status;
> >       this.#model = model;
> >       this.#manufacturingYear = manufacturingYear;
> >       this.#mileage = mileage;
> >       this.#log = new Array();
> >     }
> >   }
> >   reserveVehicle();
> >   returnVehicle();
> > }
> > 
> > class Car extends Vehicle {
> >   [[carType]];
> >   constructor(carType) {
> >       this.#carType = type;
> >   }
> > }
> > 
> > class Van extends Vehicle {
> >   [[vanType]];
> >   constructor(vanType) {
> >       this.#vanType = vanType;
> >   }
> > }
> > 
> > class Truck extends Vehicle {
> >   [[truckType]];
> >   constructor(truckType) {
> >       this.#truckType = truckType;
> >   }
> > }
> > 
> > class MotorCycle extends Vehicle {
> >   [[motorcycleType]];
> >   constructor(motorcycleType) {
> >       this.#motorcycleType = motorcycleType;
> >   }
> > }
> > 
> > // Equipment is an abstract class
> > class Equipment {
> >   [[equipmentId]];
> >   [[price]];
> > 
> >   constructor(equipmentId, price) {
> >     if (this.constructor == Equipment) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#equipmentId = equipmentId;
> >       this.#price = price;
> >     }
> >   }
> > }
> > 
> > class Navigation extends Equipment {
> >   constructor(equipmentId, price) {
> >     super(equipmentId, price);
> >   }
> > }
> > 
> > class ChildSeat extends Equipment {
> >   constructor(equipmentId, price) {
> >     super(equipmentId, price);
> >   }
> > }
> > 
> > class SkiRack extends Equipment {
> >   constructor(equipmentId, price) {
> >     super(equipmentId, price);
> >   }
> > }
> > 
> > // Service is an abstract class
> > class Service {
> >   [[serviceId]];
> >   [[price]];
> > 
> >   constructor(serviceId, price) {
> >     if (this.constructor == Service) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#serviceId = serviceId;
> >       this.#price = price;
> >     }
> >   }
> > }
> > 
> > class DriverService extends Service {
> >   [[driverId]];
> >   constructor(serviceId, price, driverId) {
> >     this.#driverId = driverId;
> >     super(serviceId, price);
> >   }
> > }
> > 
> > class RoadsideAssistance extends Service {
> >   constructor(serviceId, price) {
> >     super(serviceId, price);
> >   }
> > }
> > 
> > class WiFi extends Service {
> >   constructor(serviceId, price) {
> >     super(serviceId, price);
> >   }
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
> > class VehicleLog {
> >     [[logId]]; 
> >     [[type]];
> >     [[description]];
> >     [[creationDate]];
> >     constructor(logId, type, description, creationDate){
> >         this.#logId = logId;
> >         this.#type = type;
> >         this.#description = description;
> >         this.#creationDate = creationDate;
> >     }
> > }
> > 
> > class VehicleReservation {
> >     [[reservationId]];
> >     [[customerId]];
> >     [[vehicleId]];
> >     [[creationDate]];
> >     [[status]];
> >     [[dueDate]];
> >     [[returnDate]];
> >     [[pickupLocation]];
> >     [[returnLocation]];
> >     [[equipments]];
> >     [[services]];
> >     constructor(reservationId, customerId, vehicleId, creationDate, dueDate, returnDate, pickupLocation, returnLocation){
> >         this.#reservationId = reservationId;
> >         this.#customerId = customerId;
> >         this.#vehicleId = vehicleId;
> >         this.#creationDate = creationDate;
> >         this.#status = ReservationStatus.ACTIVE;
> >         this.#dueDate = dueDate;
> >         this.#returnDate = returnDate;
> >         this.#pickupLocationName = pickupLocation;
> >         this.#returnLocationName = returnLocation;
> >         
> >         this.#equipments = [];
> >         this.#services = [];
> >     }
> >     getReservationDetails();
> >     addEquipment();
> >     addService();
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
> >     sendNotification(account) {};
> > }
> > 
> > class SmsNotification extends Notification {
> >     constructor(){
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(account) {
> >         // functionality 
> >     }
> > }
> > 
> > class EmailNotification extends Notification {
> >     constructor() {
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(account) {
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
> >     sendNotification(account) {};
> > }
> > 
> > class SmsNotification extends Notification {
> >     constructor(){
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(account) {
> >         // functionality 
> >     }
> > }
> > 
> > class EmailNotification extends Notification {
> >     constructor() {
> >         super(notificationId, createdOn, content);
> >     }
> > 
> >     // account here refers to an instance of the Account class 
> >     sendNotification(account) {
> >         // functionality 
> >     }
> > }
> > class Search {
> >     searchByType(type);          
> >     searchByModel(model);        
> > }
> > 
> > class VehicleCatalog extends Search {
> >     [[vehicleTypes]];
> >     [[vehicleModel]];
> > 
> >     constructor(){
> >         this.#vehicleTypes = new Map();
> >         this.#vehicleModel = new Map();
> >     }
> > 
> >     // to return all vehicles of the given type.
> >     searchByType(type) {
> >         // functionality
> >     }
> > 
> >     // to return all vehicles of the given model.
> >     searchByModel(model) {
> >         // functionality
> >     }
> > 
> > }
> > 
> > class CarRentalBranch {
> >     [[name]];
> >     [[address]];
> >     constructor(name){
> >         this.#name = name;
> >         this.#address = address;
> >         this.#stalls = new Array();
> >     }
> >     getLocation();
> > }
> > 
> > class CarRentalSystem {
> >     [[name]];
> >     [[branches]];
> >     constructor(name){
> >         this.#name = name;
> >         this.#branches = new Array();
> > 
> >         // The CarRentalSystem is a singleton class that ensures it will have only one active instance at a time
> >         var system = null;
> >     }
> >     addNewBranch(branch);
> > 
> >     // Created a static method to access the singleton instance of CarRentalSystem
> >     getInstance() {
> >         if (system == null) {
> >             system = new CarRentalSystem;
> >         }
> >         return system;
> >     }
> > }
> > 
> > 
> > ```
> 
> > [!note]+ C#
> > ```c#
> > // definition of enumerations used in the car rental system
> > enum VehicleStatus {
> >   AVAILABLE,
> >   RESERVED, 
> >   LOST, 
> >   BEING_SERVICED
> > }
> > 
> > enum AccountStatus {
> >   ACTIVE, 
> >   CLOSED, 
> >   CANCELED, 
> >   BLACKLISTED, 
> >   BLOCKED
> > }
> > 
> > enum ReservationStatus {
> >   ACTIVE, 
> >   PENDING, 
> >   CONFIRMED, 
> >   COMPLETED, 
> >   CANCELED
> > }
> > 
> > enum PaymentStatus {
> >   UNPAID, 
> >   PENDING, 
> >   COMPLETED,  
> >   CANCELED,  
> >   REFUNDED
> > }
> > 
> > enum VanType {
> >   PASSENGER, 
> >   CARGO
> > }
> > 
> > enum CarType {
> >   ECONOMY, 
> >   COMPACT, 
> >   INTERMEDIATE, 
> >   STANDARD, 
> >   FULL_SIZE, 
> >   PREMIUM, 
> >   LUXURY
> > }
> > 
> > enum MotorcycleType {
> >   STANDARD,
> >   CRUISER,
> >   TOURING,
> >   SPORTS,
> >   OFF_ROAD,
> >   DUAL_PURPOSE
> > }
> > 
> > enum TruckType {
> >   LIGHT_DUTY,
> >   MEDIUM_DUTY,
> >   HEAVY_DUTY
> > }
> > 
> > enum VehicleLogType {
> >   ACCIDENT, 
> >   FUELING, 
> >   CLEANING_SERVICE, 
> >   OIL_CHANGE, 
> >   REPAIR, 
> >   OTHER
> > }
> > 
> > 
> > class Address {
> >   private string streetAddress;
> >   private string city;
> >   private string state;
> >   private int zipCode;
> >   private string country;
> > }
> > 
> > class Person {
> >   private string name;
> >   private Address address;
> >   private string email;
> >   private string phoneNumber;
> > }
> > 
> > class Driver : Person {
> >     private int driverId;
> > }
> > 
> > public abstract class Account : Person {
> >     private string accountId;
> >     private string password;
> >     private AccountStatus status;
> > 
> >     public abstract bool ResetPassword();
> > }
> > 
> > class Receptionist : Account {
> >     private DateTime dateJoined;
> > 
> >     public List<Customer> SearchCustomer(String name);
> >     public bool AddReservation();
> >     public bool CancelReservation();
> >     public override bool ResetPassword() {
> >         // definition
> >     }
> > }
> > 
> > class Customer : Account {
> >     private string licenseNumber;
> >     private DateTime licenseExpiry;
> > 
> >     public bool AddReservation();
> >     public bool CancelReservation();
> >     public List<VehicleReservation> GetReservations();
> >     public override bool ResetPassword() {
> >         // definition
> >     }
> > }
> > 
> > // Vehicle is an abstract class
> > public abstract class Vehicle {
> >     private string vehicleId;
> >     private string licenseNumber;
> >     private int passengerCapacity;
> >     private bool hasSunroof;
> >     private VehicleStatus status;
> >     private string model;
> >     private int manufacturingYear;
> >     private int mileage;
> >     private List<VehicleLog> log;
> >     
> >     public bool ReserveVehicle();
> >     public bool ReturnVehicle();
> > }
> > 
> > class Car : Vehicle {
> >     private CarType carType;
> > }
> > 
> > class Van : Vehicle {
> >     private VanType vanType;
> > }
> > 
> > class Truck : Vehicle {
> >     private TruckType truckType;
> > }
> > 
> > class MotorCycle : Vehicle {
> >     private MotorcycleType motorcycleType;
> > }
> > 
> > // Equipment is an abstract class
> > public abstract class Equipment {
> >     private int equipmentId;
> >     private int price;
> > }
> > 
> > class Navigation : Equipment {
> > }
> > 
> > class ChildSeat : Equipment {
> > }
> > 
> > class SkiRack : Equipment {
> > }
> > 
> > // Equipment is an abstract class
> > public abstract class Equipment {
> >     private int equipmentId;
> >     private int price;
> > }
> > 
> > class Navigation : Equipment {
> > }
> > 
> > class ChildSeat : Equipment {
> > }
> > 
> > class SkiRack : Equipment {
> > }
> > 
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
> > class VehicleLog {
> >   private int logId;
> >   private VehicleLogType logType;
> >   private string description;
> >   private DateTime creationDate;
> > }
> > 
> > class VehicleReservation {
> >   private int reservationId;
> >   private string customerId;
> >   private string vehicleId;
> >   private DateTime creationDate;
> >   private ReservationStatus status;
> >   private DateTime dueDate;
> >   private DateTime returnDate;
> >   private string pickupLocation;
> >   private string returnLocation;
> > 
> >   private List<Equipment> equipments;
> >   private List<Service> services;
> > 
> >   public VehicleReservation GetReservationDetails();
> >   public bool AddEquipment();
> >   public bool AddService();
> > }
> > 
> > // Notification is an abstract class
> > public abstract class Notification {
> >     private int notificationId;
> >     private DateTime createdOn;
> >     private string content;
> > 
> >     public abstract void SendNotification(Account account);
> > }
> > 
> > class SmsNotification : Notification {
> > 
> >     public override void SendNotification(Account account) {
> >         // functionality 
> >     }
> > }
> > 
> > class EmailNotification : Notification {
> > 
> >     public override void SendNotification(Account account) {
> >         // functionality 
> >     }
> > }
> > 
> > class ParkingStall {
> >   private int stallId;
> >   private string locationIdentifier;
> > }
> > 
> > class Fine {
> >   private double amount;
> >   private string reason;
> >   public double CalculateFine();
> > }
> > interface Search {
> >   public List<Vehicle> SearchByType(string type);
> >   public List<Vehicle> SearchByModel(string model);
> > }
> > 
> > class VehicleCatalog : Search {
> >   private Dictionary<string, List<Vehicle>> vehicleTypes;
> >   private Dictionary<string, List<Vehicle>> vehicleModels;
> > 
> >   // to return all vehicles of the given type.
> >   public List<Vehicle> SearchByType(string type) {
> >     // functionality
> >   }
> > 
> >   // to return all vehicles of the given model.
> >   public List<Vehicle> SearchByModel(string model) {
> >     /// functionality
> >   }
> > 
> > }
> > 
> > class CarRentalBranch {
> >   private string name;
> >   private Address address;
> >   private List<ParkingStall> stalls;
> > 
> >   public Address GetLocation();
> > }
> > 
> > class CarRentalSystem {
> >   private string name;
> >   private List<CarRentalBranch> branchs;
> > 
> >   public void AddNewBranch(CarRentalBranch branch);
> > 
> >   // The CarRentalSystem is a singleton class that ensures it will have only one active instance at a time
> >     private static CarRentalSystem system = null;
> >     
> >     // Created a static method to access the singleton instance of CarRentalSystem class
> >     public static CarRentalSystem GetInstance() {
> >         if (system == null) {
> >             system = new CarRentalSystem();
> >         }
> >         return system;
> >     }
> > }
> > ```