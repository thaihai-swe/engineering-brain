---
---
# restaurant-management
> [!note]+ Definition
> A restaurant management system (RMS) is software that assists restaurant owners and managers in organizing operations like food and beverage sales, employee scheduling, and customer reservations across various dining settings.
> 
> - **Key Features**:
>     - **Streamlines operations** to improve efficiency and customer service.
>     - Provides **control and flexibility** over tasks from a single platform.
>     - Enables managers to **monitor table availability**, manage reservations, and generate bills.
> 
> The RMS aims to **automate tasks**, allowing focus on delivering a high-quality dining experience.

> [!note]+ Expectation
> > [!note]+ Services
> > 1. Does the restaurant provide a delivery service?
> > 2. Can a customer place an online order?
> > 3. Does the restaurant accept online/card payments?
> 
> > [!note]+ Management
> > 1. Can branches vary in terms of the services of a restaurant?
> > 2. Do we need to consider the inventory management of the restaurant for this problem?

> [!note]+ Requirements
> **R1:** The restaurant can have multiple branches.
> 
> **R2:** Each branch will offer a menu with various sections and items.
> 
> **R3:** The waiter should be able to create an order for a table and add items for each person seated.
> 
> **R4:** Each person’s order can consist of multiple items, each corresponding to a menu item.
> 
> **R5:** The system should be able to provide information about tables currently available for walk-in customers.
> 
> **R6:** The system should allow for the reservation of tables.
> 
> **R7:** The receptionist should be able to search for available tables by date and time and make a reservation.
> 
> **R8:** The system should allow customers to make and cancel their reservations.
> 
> **R9:** The system should send notifications as the reservation time approaches.
> 
> **R10:** Customers should be able to pay their bills with credit cards, checks, or cash.
> 
> **R11:** Each branch may have different configurations of tables.

> [!note]+ Actors
> - **Guest:** This is the restaurant's primary actor who can view the menu, place orders, and make payments.
> - **Receptionist:** This actor is responsible for reserving tables and updating the table reservation status.
> - **Waiter:** This actor takes the order from the guest and processes the payment.
> - **Manager:** This actor acts as the admin of the system and can perform all tasks that a receptionist and a waiter can perform. Other than that, this actor updates the menu and sets the price of food items.

> [!note]+ Use cases
> > [!note]+ Use case
> > # **Guest**
> > 
> > - **View menu:** To view the food items available in the restaurant
> > - **Place order:** To place the food order in the restaurant
> > - **Add/update order item:** To add or remove a food item from the order
> > - **Cancel order:** To cancel an existing order
> > - **View order:** To view the item included in the order
> > - **Pay bill via cash:** To pay the food bill with cash
> > - **Pay bill via card:** To pay the food bill with the card
> > - **Pay bill via check:** To pay the food bill with the check
> > - **Reserve table:** To reserve a table for a guest
> > - **Update/cancel reservation:** To change the table or cancel the reservation
> > 
> > # **Manager**
> > 
> > - **Add/modify menu section:** To add a new section of the food type in the menu
> > - **Add/modify menu item:** To add a new food item in the food section
> > - **Set menu item price:** To set the price of a food item
> > - **Generate report:** To generate an analytical report of orders, inventory, and more
> > - **Add/ Update Tables chart:** To keep an updated record of the table availability status
> > - **Reserve table:** To reserve a table for a guest
> > - **Update/cancel reservation:** To change the table or cancel the reservation
> > - **View menu:** To view the food item available in the restaurant
> > - **Place order:** To place a food order in the restaurant
> > - **Add/update order item:** To add or remove a food item from the order
> > - **Cancel order:** To cancel an existing order
> > - **View order:** To view the item included in the order
> > - **Process payment:** To generate a food bill from the system and receive payment from the guest
> > 
> > # **Receptionist**
> > 
> > - **Add/ Update Tables chart:** To keep an updated record of the table availability status
> > - **Reserve table:** To reserve a table for a guest
> > - **Update/cancel reservation:** To change the table or cancel the reservation
> > 
> > # **Waiter**
> > 
> > - **View menu:** To view the food item available in the restaurant
> > - **Place order:** To place the food order in the restaurant
> > - **Add/update order item:** To add or remove a food item from the order
> > - **Cancel order:** To cancel an existing order
> > - **View order:** To view the item that is included in the order
> > - **Process payment:** To generate a food bill from the system and receive payment from the guest.
> 
> ![](images/restaurant-management-01.png)
> 
> 
> 

> [!note]+ Class diagram
> ![](images/restaurant-management-02.png)

> [!note]+ Sequence diagram
> > [!note]+ Modifying order
> > ```mermaid
> > sequenceDiagram
> >     participant W as Waiter
> >     participant O as Order
> >     participant K as Kitchen
> > 
> >     W->>O: fetchOrderList()
> >     O-->>W: return orderList
> >     W->>O: select an order
> >     O->>W: display order options
> >     W->>O: replaceMealItem()
> >     O->>O: order updated
> >     O->>K: send update to kitchen
> >     K->>K: preparing updated order
> >     K-->>O: order prepared
> >     O->>O: orderStatus updated
> >     O-->>W: order ready to serve
> > ```
> 
> > [!note]+ Guest pay order
> > ```mermaid
> > sequenceDiagram
> >     participant G as Guest
> >     participant W as Waiter
> >     participant B as Bill
> >     participant P as Payment
> >     participant T as Table
> > 
> >     G->>W: ask for bill
> >     W->>B: request for bill
> >     B->>B: calculateBill()
> >     B-->>W: generateBill()
> >     W->>G: ask for payment
> >     G->>P: initiatePayment()
> >     P->>P: processPayment()
> >     P->>P: updatePaymentStatus()
> >     alt
> >         P-->>W: payment successful
> >         W->>T: updateTableStatus()
> >         T-->>W: tableStatus updated
> >         W-->>G: payment successful
> >     end
> > ```

> [!note]+ Activity diagram
> > [!note]+ Place order
> > **Initial state: **A guest arrives at the restaurant and asks for a table.
> > 
> > **Final state: **The guest successfully placed a food order.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Guest arrives at restaurant reception]
> >     B --> C[Receptionist checks for table availability]
> >     C --> D{If table available}
> >     D -->|No| E[Guest waits for empty table]
> >     D -->|Yes| F[Guest sits at the table]
> >     F --> G[Waiter gives the menu to guest]
> >     G --> H[Guest views menu]
> >     H --> I[Guest places an order]
> >     I --> J[Waiter adds order items to order]
> >     J --> K[Waiter sends order to kitchen]
> >     K --> L[End]
> > ```
> 
> > [!note]+ Cancel order
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Guest decides the order items]
> >     B --> C[Waiter places the order]
> >     C --> D[Guest has to leave due to an emergency]
> >     D --> E[Guest asks the waiter to cancel the order]
> >     E --> F[Waiter checks the order status]
> >     F --> G{Is order ready?}
> >     G -->|No| H[Waiter cancels the order]
> >     G -->|Yes| I[Waiter packs the order]
> >     I --> J[Guest performs payment]
> >     J --> K[Guest leaves the restaurant]
> >     H --> K
> >     K --> L[End]
> > ```

> [!note]+ Code
> ```javascript
> // Enumerations
> const PaymentStatus = Object.freeze({
>   Unpaid,
>   Pending,
>   Completed,
>   Failed,
>   Declined,
>   Canceled,
>   Abondoned,
>   Settling,
>   Refunded
> });
> 
> const TableStatus = Object.freeze({
>   Free,
>   Reserved,
>   Occupied,
>   Other
> });
> 
> const SeatType = Object.freeze({
>   Regular,
>   Kid,
>   Accessible,
>   Other
> });
> 
> const AccountStatus = Object.freeze({
>   Active,
>   Closed,
>   Canceled,
>   Blacklisted
> });
> 
> const OrderStatus = Object.freeze({
>   Received,
>   Preparing,
>   Complete,
>   Canceled,
>   None
> });
> 
> const ReservationStatus = Object.freeze({
>   Requested,
>   Pending,
>   Confirmed,
>   CheckedIn,
>   Canceled,
>   Abondoned
> });
> 
> // Custom Addres data type class
> class Address {
>   [[zipCode]];
>   [[address]];
>   [[city]];
>   [[state]];
>   [[country]];
> 
>   constructor(zipCode, address, city, state, country) {
>     this.#zipCode = zipCode;
>     this.#address = address;
>     this.#city = city;
>     this.#state = state;
>     this.#country = country;
>   }
> }
> 
> class Account {
>   [[accountId]];
>   [[password]];
>   [[address]];
>   [[email]];
>   [[status]];
> 
>   constructor(accountId, password, address, status) {
>     this.#accountId = accountId;
>     this.#password = password;
>     this.#address = address;
>     this.#status = status; // Refers to the AccountStatus enum
>   }
> 
>   resetPassword();
> }
> 
> class Person {
>     [[name]];
>     [[email]];
>     [[phone]];
> 
>     // Data members
>     constructor(name, email, phone) {
>         if (this.constructor === Person) {
>             throw new Error("Abstract classes can't be instantiated.");
>         }
>         else {
>             this.#name = name;
>             this.#email = email;
>             this.#phone = phone;
>         }
>     }
> }
> 
> class Employee extends Person{
>     [[employeeID]];
>     [[dateJoined]];
>     [[account]];
> 
>     // Data members
>     constructor(name, email, phone, employeeID, dateJoined, account) {
>         if (this.constructor === Employee) {
>             throw new Error("Abstract classes can't be instantiated.");
>         }
>         else {
>             this.#employeeID = employeeID;
>             this.#dateJoined = dateJoined;
>             this.#account = account; 
>             super(name, email, phone)
>         }
>     }
> }
> 
> class Customer extends Person{
>     [[lastVisitedDate]];
> 
>     // Data members
>     constructor(name, email, phone, lastVisitedDate) {
>         this.#lastVisitedDate = lastVisitedDate;
>         super(name, email, phone)
>     }
> }
> 
> class Receptionist extends Employee{
>     createReservation();
> }
> 
> class Manager extends Employee{
>     addEmployee();
> }
> 
> class Chef extends Employee{
>     prepareOrder();
> }
> 
> class Waiter extends Employee{
>     takeOrder();
> }
> 
> class Table {
>   [[tableID]];
>   [[status]];
>   [[maxCapacity]];
>   [[locationIdentifier]];
>   [[seats]];
> 
>   constructor(tableID, status, maxCapacity, locationIdentifier, seats) {
>     this.#tableID = tableID;
>     this.#status = status;
>     this.#maxCapacity = maxCapacity;
>     this.#locationIdentifier = locationIdentifier;
>     this.#seats = seats;
>   }
>   isTableFree();
>   addReservation();
>   search(capacity, startTime);
> }
> 
> class TableSeat {
>   [[tableSeatNumber]];
>   [[type]];
> 
>   constructor(tableSeatNumber, type) {
>     this.#tableSeatNumber = tableSeatNumber;
>     this.#type = type;
>   }
>   updateSeatType(type);
> }
> 
> class MealItem {
>   [[mealItemID]];
>   [[quantity]];
>   [[menuItem]];
> 
>   constructor(mealItemID, quantity, menuItem) {
>     this.#mealItemID = mealItemID;
>     this.#quantity = quantity;
>     this.#menuItem = menuItem;
>   }
>   
>   updateQuantity(quantity);
> }
> 
> class Meal {
>   [[mealID]];
>   [[seat]];
>   [[menuItems]];
> 
>   constructor(mealID, seat, menuItems) {
>     this.#mealID = mealID;
>     this.#seat = seat;
>     this.#menuItems = menuItems;
>   }
>   
>   updateQuantity(quantity);
> }
> 
> class Menu {
>   [[menuID]];
>   [[title]];
>   [[description]];
>   [[price]];
>   [[menuSections]];
> 
>   constructor(menuID, title, description, price, menuSections) {
>     this.#menuID = menuID;
>     this.#title = title;
>     this.#description = description;
>     this.#price = price;
>     this.#menuSections = menuSections;
>   }
>   addMenuSection(menuSection);
>   print();
> }
> 
> class MenuSection {
>   [[menuSectionID]];
>   [[title]];
>   [[description]];
>   [[price]];
>   [[menuSections]];
> 
>   constructor(menuSectionID, title, description, menuItems) {
>     this.#menuSectionID = menuSectionID;
>     this.#title = title;
>     this.#description = description;
>     this.#menuItems = menuItems;
>   }
>   addMenuItem(menuItem);
> }
> 
> class MenuItem {
>   [[menuItemID]];
>   [[title]];
>   [[description]];
>   [[price]];
> 
>   constructor(menuItemID, title, description, price) {
>     this.#menuItemID = menuItemID;
>     this.#title = title;
>     this.#description = description;
>     this.#price = price;
>   }
>   updatePrice(price);
> }
> 
> class Order {
>   [[orderID]];
>   [[status]];
>   [[creationTime]];
>   [[meals]];
>   [[table]];
>   [[waiter]];
>   [[chef]];
> 
>   constructor(OrderID, status, creationTime, meals, table, waiter, chef) {
>     this.#OrderID = OrderID;
>     this.#status = status;
>     this.#creationTime = creationTime;
>     this.#meals = meals;
>     this.#table = table;
>     this.#waiter = waiter;
>     this.#chef = chef;
>   }
>   addMeal(meal);
>   removeMeal(meal);
> }
> 
> class Kitchen {
>   [[name]];
>   [[chefs]];
> 
>   constructor(name, chefs) {
>     this.#name = name;
>     this.#chefs = chefs;
>   }
>   assignChef();
> }
> 
> class Reservation {
>   [[reservationID]];
>   [[timeOfReservation]];
>   [[peopleCount]];
>   [[status]];
>   [[notes]];
>   [[checkInTime]];
>   [[customer]];
>   [[tables]];
>   [[notifications]];
> 
>   constructor(reservationID, timeOfReservation, peopleCount, status, notes, checkInTime, customer, tables, notifications) {
>     this.#reservationID = reservationID;
>     this.#timeOfReservation = timeOfReservation;
>     this.#peopleCount = peopleCount;
>     this.#status = status;
>     this.#notes = notes;
>     this.#checkInTime = checkInTime;
>     this.#customer = customer;
>     this.#tables = tables;
>     this.#notifications = notifications;
>   }
>   updatePeopleCount(count);
> }
> 
> // Payment is an abstract class
> class Payment {
>     [[payementId]];
>     [[creationDate]];
>     [[amount]];      
>     [[status]];
> 
>     constructor(payementId, creationDate, amount, status) {
>         if (this.constructor == Payment) {
>           throw new Error("Abstract classes can't be instantiated.");
>         }
>         else {
>             this.#payementId = payementId;
>             this.#creationDate = creationDate;
>             this.#amount = amount;
>             this.#status = status;
>         }
>     }
> 
>     initiateTransaction();
> }
> 
> class Check extends Payment {
>     [[bankName]];
>     [[checkNumber]];
> 
>     constructor(bankName, checkNumber, creationDate, amount, status) {
>         this.#bankName = bankName;
>         this.#checkNumber = checkNumber;
>         super(creationDate,amount,status);
>     }
> 
>     initiateTransaction() {
>         // functionality 
>     }
> }
> 
> class CreditCard extends Payment {
>     [[nameOnCard]];
>     [[zipCode]];
> 
>     constructor(nameOnCard, zipCode, creationDate, amount, status) {
>         this.#nameOnCard = nameOnCard;
>         this.#zipCode = zipCode;
>         super(creationDate,amount,status);
>     }
> 
>     initiateTransaction() {
>         // functionality 
>     }
> }
> 
> class Cash extends Payment {
>     [[cashTendered]];
> 
>     constructor(cashTendered, creationDate, amount, status) {
>         this.#cashTendered = cashTendered;
>         super(creationDate,amount,status);
>     }
> 
>     initiateTransaction() {
>         // functionality 
>     }
> }
> 
> class Bill {
>     [[billId]];
>     [[amount]];
>     [[tip]];
>     [[tax]];
>     [[isPaid]];
> 
>     constructor(billId, amount, tip, tax, isPaid) {
>         this.#billId = billId;
>         this.#amount = amount;
>         this.#tip = tip;
>         this.#tax = tax;
>         this.#isPaid = isPaid;
>     }
>     generateBill();
> }
> 
> class SeatingChart {
>   [[seatingChartId]];
>   [[seatingChartImage]];
> 
>   constructor(seatingChartId, seatingChartImage) {
>     this.#seatingChartId = seatingChartId;
>     this.#seatingChartImage = seatingChartImage;
>   }
>   print();
> }
> 
> class Branch {
>   [[name]];
>   [[location]];
>   [[kitchen]];
>   [[menu]];
> 
>   constructor(name, location, kitchen, menu) {
>     this.#name = name;
>     this.#location = location;
>     this.#kitchen = kitchen;
>     this.#menu = menu;
>   }
>   addSeatingChart();
> }
> 
> class Restaurant {
>   [[name]];
>   [[branches]];
>   [[kitchen]];
> 
>   constructor(name, branches, kitchen) {
>     this.#name = name;
>     this.#branches = branches;
>   }
>   addBranch(branch);
> }
> ```