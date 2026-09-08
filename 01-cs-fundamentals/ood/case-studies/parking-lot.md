---
---
# parking-lot
1. ParkingFloor and ParkingLot: The ParkingLot class would have a composition relationship with the ParkingFloor class. This means that the ParkingLot class is composed of multiple ParkingFloor objects. Each ParkingLot object would contain a list of ParkingFloor objects. The ParkingFloor objects would not exist without the ParkingLot object, indicating a strong ownership.
2. ParkingFloor and Admin: The ParkingFloor class would have an association relationship with the Admin class. This means that the ParkingFloor class uses the Admin class, but the Admin class does not necessarily use the ParkingFloor class. The Admin class might need to interact with the ParkingFloor class to manage the parking spots on each floor.
3. Admin and ParkingLot: The Admin class would have an association relationship with the ParkingLot class. This means that the Admin class uses the ParkingLot class, but the ParkingLot class does not necessarily use the Admin class. The Admin class might need to interact with the ParkingLot class to manage the overall operations of the parking lot.

> [!note]+ Definition
> In a parking lot, there are a fixed number of parking spots available for different types of vehicles. Each of these spots is charged according to the time the vehicle has been parked in the parking lot. The parking time is tracked with a parking ticket issued to the vehicle at the entrance of the parking lot. Once the vehicle is ready to exit, it can either pay at the automated exit panel or to the parking agent at the exit using a card or cash payment method.
> 
> ![](images/parking-lot-01.png)

> [!note]+ Expectation
> > [!note]+ Payment flexibility
> >   How are customers able to pay at different exit points (i.e., either at the automated exit panel or to the parking agent) and by different methods (cash, credit, coupon)?      
> > 
> > If there are multiple floors in the parking lot, how will the system keep track of the customer having already paid on a particular floor rather than at the exit?
> 
> > [!note]+ Parking spot type 
> > Different parking spot types—handicapped, compact, large, and motorcycle—regarding which you can ask the following questions:
> > 
> > - How will the parking capacity of each lot be considered?
> > - What happens when a lot becomes full?
> > - How can one keep track of the free parking spots on each floor if there are multiple floors in the parking lot?
> > - How will the division of the parking spots be carried out among the four different parking spot types in the lot?
> 
> > [!note]+ Vehicle
> > different vehicle types—car, truck, van, motorcycle—which can have the following set of questions:
> > 
> > - How will capacity be allocated for different vehicle types?
> > - If the parking spot of any vehicle type is booked, can a vehicle of another type park in the designated parking spot?
> 
> > [!note]+ Price
> > - How will pricing be handled? Should we accommodate having different rates
> > for each hour? For example, customers will have to pay $4$4 for the first hour, $3.5$3.5 for the second and third hours, and $2.5$2.5 for all the subsequent hours.
> > - Will the pricing be the same for the different vehicle types?

> [!note]+ Design Approach
> - Identify and design the smallest components first, like, the vehicle and parking spot types.
> - Use these small components to design bigger components, for example, the payment system at the exit.
> - Repeat the steps above until we design the whole system like the parking lot.

> [!note]+ Requirement collection
> **R1:** The parking lot should have the capacity to park 40,000 vehicles.
> 
> **R2:** The four different types of parking spots are handicapped, compact, large, and motorcycle.
> 
> **R3:** The parking lot should have multiple entrance and exit points.
> 
> **R4:** Four types of vehicles should be allowed to park in the parking lot, which are as follows:
> 
> - Car
> - Truck
> - Van
> - Motorcycle
> 
> **R5:** The parking lot should have a display board that shows free parking spots for each parking spot type.
> 
> **R6:** The system should not allow more vehicles in the parking lot if the maximum capacity (40,000) is reached.
> 
> **R7:** If 
> the parking lot is completely occupied, the system should show a message
>  on the entrance and on the parking lot display board.
> 
> **R8:** Customers should be able to collect a parking ticket from the entrance and pay at the exit.
> 
> **R9:** The customer can pay for the ticket either with an automated exit panel or pay the parking agent at the exit.
> 
> **R10:** The payment should be calculated at an hourly rate.
> 
> **R11:** Payment can be made using either a credit/debit card or cash.
> 
> ![](data:image/svg+xml,%3csvg%20xmlns=%27http://www.w3.org/2000/svg%27%20version=%271.1%27%20width=%27311.5999999999999%27%20height=%27276%27/%3e)

> [!note]+ Use case diagram
> | **Admin** | **Customer** | **Parking Agent** | **System**<br> |
> | --- | --- | --- | --- |
> | Add spot | Take ticket | Update account | Assigning parking spots to vehicles |
> | Add agent | Scan ticket | Login/Logout | Remove spot |
> | Add/modify rate | Pay ticket | View account | Show full |
> | Add entry/exit panel | Cash | Take ticket | Show available |
> | Update account | Credit card | Scan ticket |   |
> | Login/Logout | Park vehicle | Pay ticket |   |
> | View account |   | Cash |   |
> |   |   | Credit card |   |
> |   | Park vehicle |   |   |
> 
> ![](images/parking-lot-02.png)
> 
> 4. Vehicle: This is an abstract class that represents a vehicle. It could be a car, truck, van, or motorcycle. Each type of vehicle is a subclass of the Vehicle class.
> 5. ParkingSpot: This is another abstract class that represents a parking spot. There are four types of parking spots: handicapped, compact, large, and motorcycle. Each type of parking spot is a subclass of the ParkingSpot class.
> 6. Account: This is an abstract class that represents an account. There are two types of accounts: Admin and ParkingAgent. Each type of account is a subclass of the Account class.
> 7. DisplayBoard: This class represents the display board that shows the number of free parking spots for each type of parking spot.
> 8. Entrance and Exit: These classes represent the entrance and exit points of the parking lot. They are responsible for issuing tickets and validating the payment status of the tickets, respectively.
> 9. ParkingTicket: This class represents a parking ticket. It keeps track of the entrance and exit times of the vehicles, the amount, and the payment status.
> 10. Payment: This is an abstract class that represents a payment. There are two types of payments: cash and card. Each type of payment is a subclass of the Payment class.
> 11. ParkingRate: This class is responsible for calculating the final payment based on the time spent in the parking lot.
> 12. ParkingLot: This class represents the entire parking lot system. It is composed of smaller objects like entrance/exit, parking spots, parking rates, etc.
> 13. PaymentStatus and AccountStatus: These are enumerations to keep track of the payment status of the parking ticket and the status of the account, respectively.
> 14. Address: This is a custom data type that stores the location of the parking lot.
> 15. Person: This class is used to store information related to a person like a name, street address, country, etc.
> 
> In terms of relationships:
> 
> - The ParkingSpot class has a one-way association with the Vehicle class.
> - The Vehicle class has a one-way association with the ParkingTicket class.
> - The Payment class has a two-way association with the ParkingTicket class.
> - The ParkingLot class includes Entrance, Exit, ParkingRate, DisplayBoard, ParkingTicket, and ParkingSpot classes.

> [!note]+ Class diagram
> > [!note]+ Association
> > The class diagram has the following association relationships:
> > 
> > - The `ParkingSpot` has a one-way association with `Vehicle`.
> > - The `Vehicle` has a one-way association with `ParkingTicket`.
> > - The `Payment` has a two-way association with `ParkingTicket`.
> > 
> > ![](images/parking-lot-03.png)
> 
> > [!note]+ Composition
> > - The `ParkingLot` class includes `Entrance`, `Exit`, `ParkingRate`, `DisplayBoard`, `ParkingTicket`, and `ParkingSpot`.
> > - The `ParkingTicket` class includes `Payment` object.
> > 
> > ![](images/parking-lot-04.png)
> 
> ![](data:image/svg+xml,%3csvg%20xmlns=%27http://www.w3.org/2000/svg%27%20version=%271.1%27%20width=%27478%27%20height=%27146%27/%3e)
> 
> ![](images/parking-lot-05.png)
> 
> > [!note]+ The relationship between the ParkingLot and Vehicle classes
> > The ParkingLot class has an association relationship with the Vehicle class. This means that the ParkingLot class uses the Vehicle class, but the Vehicle class does not necessarily use the ParkingLot class. The arrow in the diagram points from the ParkingLot class to the Vehicle class, indicating the direction of this relationship.
> > 
> > In practical terms, this means that the ParkingLot class needs to know about the Vehicle class to perform its functions. For example, when a vehicle enters the parking lot, the ParkingLot class needs to create an instance of the Vehicle class to represent that vehicle within the system. The ParkingLot class might also need to call methods on the Vehicle class, such as getting the type of the vehicle to determine the appropriate parking spot.
> > 
> > On the other hand, the Vehicle class does not need to know about the ParkingLot class to perform its functions. The Vehicle class can exist independently of the ParkingLot class, and it does not call methods on the ParkingLot class.
> > 
> > This kind of relationship is common in object-oriented design, where one class uses another class to perform its functions, but the used class does not need to know about the using class. This helps to keep the classes decoupled and makes the system easier to maintain and extend.
> 
> > [!note]+ the relationship between the ParkingTicket and Vehicle classes
> > The Vehicle class has an association relationship with the ParkingTicket class. This means that the Vehicle class uses the ParkingTicket class, but the ParkingTicket class does not necessarily use the Vehicle class. The arrow in the diagram points from the Vehicle class to the ParkingTicket class, indicating the direction of this relationship.
> > 
> > In practical terms, this means that the Vehicle class needs to know about the ParkingTicket class to perform its functions. For example, when a vehicle enters the parking lot, the Vehicle class needs to create an instance of the ParkingTicket class to represent the parking ticket issued to that vehicle. The Vehicle class might also need to call methods on the ParkingTicket class, such as getting the time of entry or exit, or checking the payment status.
> > 
> > On the other hand, the ParkingTicket class does not need to know about the Vehicle class to perform its functions. The ParkingTicket class can exist independently of the Vehicle class, and it does not call methods on the Vehicle class.
> > 
> > This kind of relationship is common in object-oriented design, where one class uses another class to perform its functions, but the used class does not need to know about the using class. This helps to keep the classes decoupled and makes the system easier to maintain and extend.
> 
> > [!note]+ the relationship between the ParkingLot, Admin, and ParkingAgent classes
> > The ParkingLot class has an association relationship with both the Admin and ParkingAgent classes. This means that the ParkingLot class uses both the Admin and ParkingAgent classes, but these classes do not necessarily use the ParkingLot class. The arrows in the diagram point from the ParkingLot class to the Admin and ParkingAgent classes, indicating the direction of these relationships.
> > 
> > In practical terms, this means that the ParkingLot class needs to know about the Admin and ParkingAgent classes to perform its functions. For example, the ParkingLot class might need to call methods on the Admin class to handle administrative tasks like setting parking rates or managing parking spots. Similarly, the ParkingLot class might need to call methods on the ParkingAgent class to handle tasks like issuing parking tickets or validating payments.
> > 
> > On the other hand, the Admin and ParkingAgent classes do not need to know about the ParkingLot class to perform their functions. These classes can exist independently of the ParkingLot class, and they do not call methods on the ParkingLot class.
> > 
> > This kind of relationship is common in object-oriented design, where one class uses other classes to perform its functions, but the used classes do not need to know about the using class. This helps to keep the classes decoupled and makes the system easier to maintain and extend.
> 
> > [!note]+ Parking spot
> > - **Inheritance Relationship**:
> >     - `ParkingSpot` is an **abstract** class. It is **extended** by concrete subclasses: `Large`, `Motorcycle`, `Compact`, and `Handicapped`.
> >         - These subclasses represent different types of parking spaces.
> > - **Relationship with ParkingLot**:
> >     - `ParkingLot` **aggregates** multiple `ParkingSpot` instances (indicated by a filled diamond at `ParkingLot`), meaning a parking lot contains several parking spots.
> 
> > [!note]+ Additional requirement
> > > [!note]+ Parking floor
> > > **Parking floor:** The parking lot should have multiple floors where customers can park their cars
> > > 
> > > ![](images/parking-lot-06.png)
> > > 
> > > 16. ParkingFloor and ParkingLot: The ParkingLot class would have a composition relationship with the ParkingFloor class. This means that the ParkingLot class is composed of multiple ParkingFloor objects. Each ParkingLot object would contain a list of ParkingFloor objects. The ParkingFloor objects would not exist without the ParkingLot object, indicating a strong ownership.
> > > 17. ParkingFloor and Admin: The ParkingFloor class would have an association relationship with the Admin class. This means that the ParkingFloor class uses the Admin class, but the Admin class does not necessarily use the ParkingFloor class. The Admin class might need to interact with the ParkingFloor class to manage the parking spots on each floor.
> > > 18. Admin and ParkingLot: The Admin class would have an association relationship with the ParkingLot class. This means that the Admin class uses the ParkingLot class, but the ParkingLot class does not necessarily use the Admin class. The Admin class might need to interact with the ParkingLot class to manage the overall operations of the parking lot.
> > 
> > > [!note]+ Electric
> > > **Electric:** The parking lot should have some parking spots specified for electric cars. These spots should have an electric panel through which customers can pay and charge their vehicles
> > > 
> > > ![](images/parking-lot-07.png)
> > > 
> > > 19. ElectricVehicle and ParkingSpot: The ElectricVehicle class would have an association relationship with the ParkingSpot class. This means that an ElectricVehicle object can occupy a ParkingSpot object. The ParkingSpot class needs to know about the ElectricVehicle class to check if the spot is occupied and by which vehicle.
> > > 20. ElectricVehicle and ElectricPanel: The ElectricVehicle class would have an association relationship with the ElectricPanel class. This means that an ElectricVehicle object can interact with an ElectricPanel object to charge the vehicle. The ElectricPanel class needs to know about the ElectricVehicle class to provide the appropriate charging service.
> > > 21. ElectricPanel and ParkingSpot: The ElectricPanel class would have an association relationship with the ParkingSpot class. This means that an ElectricPanel object is associated with a ParkingSpot object. The ParkingSpot class needs to know about the ElectricPanel class to check if the spot has an electric panel for charging electric vehicles.
> > > 22. ElectricPanel and ParkingLot: The ParkingLot class would have a composition relationship with the ElectricPanel class. This means that the ParkingLot class is composed of multiple ElectricPanel objects. Each ParkingLot object would contain a list of ElectricPanel objects. The ElectricPanel objects would not exist without the ParkingLot object, indicating a strong ownership.
> > > 23. The ElectricPanel class would have an association relationship with the Payment class. This means that the ElectricPanel class uses the Payment class, but the Payment class does not necessarily use the ElectricPanel class. The arrow in the diagram would point from the ElectricPanel class to the Payment class, indicating the direction of this relationship.
> > >     In practical terms, this means that the ElectricPanel class needs to know about the Payment class to perform its functions. For example, when a vehicle uses the electric panel for charging, the ElectricPanel class needs to create an instance of the Payment class to represent the payment for that charging service. The ElectricPanel class might also need to call methods on the Payment class, such as calculating the total cost based on the charging time or checking the payment status.
> > >     On the other hand, the Payment class does not need to know about the ElectricPanel class to perform its functions. The Payment class can exist independently of the ElectricPanel class, and it does not call methods on the ElectricPanel class.

> [!note]+ Sequence diagram
> A sequence diagram is a great way to understand the interactions between different entities and objects in the system
> 
> ![](images/parking-lot-08.png)
> 
> ![](images/parking-lot-09.png)

> [!note]+ Activity diagram
> An activity diagram is a great way to visualize the flow of messages from one activity to the other in the system
> 
> ![](images/parking-lot-10.png)
> 
> ![](images/parking-lot-11.png)

> [!note]+ Code
> ```javascript
> // Enumeration
> enum PaymentStatus {
>   COMPLETED, 
>   FAILED, 
>   PENDING, 
>   UNPAID, 
>   REFUNDED
> }
> 
> enum AccountStatus {
>   ACTIVE, 
>   CLOSED, 
>   CANCELED, 
>   BLACKLISTED, 
>   NONE
> }
> 
> // Custom Person data type class
> class Person {
>   private string name;
>   private string address;
>   private string phone;
>   private string email;
> }
> 
> // Custom Address data type class
> class Address {
>   private int zipCode;
>   private string address;
>   private string city;
>   private string state;
>   private string country;
> }
> 
> 
> 
> // ParkingSpot is an abstract class
> public abstract class ParkingSpot {
>     private int id;
>     private bool isFree;
>     private Vehicle vehicle; 
> 
>     public bool GetIsFree(); 
>     public abstract bool AssignVehicle(Vehicle vehicle); 
>     public bool RemoveVehicle(){
>         // definition
>     } 
> }
> 
> class Handicapped : ParkingSpot {
>     public override bool AssignVehicle(Vehicle vehicle) {
>         // definition
>     }
> }
> 
> class Compact : ParkingSpot {
>     public override bool AssignVehicle(Vehicle vehicle) {
>         // definition
>     }
> }
> 
> class Large : ParkingSpot {
>     public override bool AssignVehicle(Vehicle vehicle) {
>         // definition
>     }
> }
> 
> class Motorcycle : ParkingSpot {
>     public override bool AssignVehicle(Vehicle vehicle) {
>         // definition
>     }
> }
> 
> 
> // Vehicle is an abstract class
> public abstract class Vehicle {
>     private string licenseNo;
>     public abstract void AssignTicket(ParkingTicket ticket); 
> }
> 
> class Car : Vehicle {
>     public override void AssignTicket(ParkingTicket ticket) {
>         // definition
>     }
> }
> 
> class Van : Vehicle {
>     public override void AssignTicket(ParkingTicket ticket) {
>         // definition
>     }
> }
> 
> class Truck : Vehicle {
>     public override void AssignTicket(ParkingTicket ticket) {
>         // definition
>     }
> }
> 
> class MotorCycle : Vehicle {
>     public override void AssignTicket(ParkingTicket ticket) {
>         // definition
>     }
> }
> 
> 
> public abstract class Account {
>   // Data members
>   private string userName;
>   private string password;
>   private Person person; // Refers to an instance of the Person class
>   private AccountStatus status; // Refers to the AccountStatus enum
> 
>   public abstract bool ResetPassword();
> }
> 
> class Admin : Account {
>   // spot here refers to an instance of the ParkingSpot class
>   public bool AddParkingSpot(ParkingSpot spot);
>   // displayBoard here refers to an instance of the DisplayBoard class
>   public bool AddDisplayBoard(DisplayBoard displayBoard);
>   // entrance here refers to an instance of the Entrance class
>   public bool AddEntrance(Entrance entrance);
>   // exit here refers to an instance of the Exit class
>   public bool AddExit(Exit exit);
> 
>   // Will implement the functionality in this class
>   public override bool ResetPassword() {
>     // definition
>   }
> }
> 
> class ParkingAttendant : Account {
>   public bool ProcessTicket(string ticketNumber);
> 
>   // Will implement the functionality in this class
>   public override bool ResetPassword() {
>     // definition
>   }
> }
> 
> class DisplayBoard {
>   // Data members
>   private int id;
>   private Dictionary<string, List<ParkingSpot>> parkingSpots;
> 
>   // Constructor
>   public DisplayBoard(int id) {
>     this.id = id;
>     this.parkingSpots = new Dictionary<string, List<ParkingSpot>>();
>   }
> 
>   // Member functions
>   public void AddParkingSpot(string spotType, List<ParkingSpot> spots);
>   public void ShowFreeSlot();
> }
> 
> class ParkingRate {
>   // Data members
>   private double hours;
>   private double rate;
> 
>   // Member function
>   public void Calculate();
> }
> 
> 
> class Entrance {
>     // Data members 
>     private int id;
> 
>     // Member function
>     public ParkingTicket GetTicket(); 
> }
> 
> class Exit {
>     // Data members 
>     private int id;
> 
>     // Member function
>     public void ValidateTicket(ParkingTicket ticket);{
>         // Perform validation logic for the parking ticket
>         // Calculate parking charges, if necessary
>         // Handle the exit process
>     }
> }
> 
> public class ParkingTicket {
>     private int ticketNo;
>     private DateTime timestamp;
>     private DateTime exit;
>     private double amount;
>     private bool status;
>     
>     // Following are the instances of their respective classes
>     private Vehicle vehicle;
>     private Payment payment;
>     private Entrance entrance;
>     private Exit exitIns;    
> }
> 
> // Payment is an abstract class
> public abstract class Payment {
>     private double amount;
>     private PaymentStatus status;
>     private DateTime timestamp;
>     public abstract bool InitiateTransaction();
> }
> 
> class Cash : Payment {
>     public override bool InitiateTransaction() {
>         // definition
>     }
> }
> 
> class CreditCard : Payment {
>     public override bool InitiateTransaction() {
>         // definition
>     }
> }
> 
> class ParkingLot {
>     private int id;
>     private string name;
>     private string address;
>     private ParkingRate parkingRate;
> 
>     private Dictionary<string, Entrance> entrance;
>     private Dictionary<string, Exit> exit;
> 
>     // Create a hashmap that identifies all currently generated tickets using their ticket number
>     private Dictionary<string, ParkingTicket> tickets;
> 
>     // The ParkingLot is a singleton class that ensures it will have only one active instance at a time
>     // Both the Entrance and Exit classes use this class to create and close parking tickets
>     private static ParkingLot parkingLot = null;
> 
>     // Created a private constructor to add a restriction (due to Singleton)
>     ParkingLot() {
>         // Call the name, address and parking_rate 
>         // Create initial entrance and exit hashmaps respectively
>     }
> 
>     // Created a static method to access the singleton instance of ParkingLot
>     public static ParkingLot GetInstance() {
>         get {
>             if (parkingLot == null) {
>                 parkingLot = new ParkingLot();
>             }
>             return parkingLot;
>         }
>     }
> 
>     public bool AddEntrance(Entrance entrance) {}
>     public bool AddExit(Exit exit) {}
> 
>     // This function allows parking tickets to be available at multiple entrances
>     public ParkingTicket GetParkingTicket(Vehicle vehicle) {}
> 
>     public bool IsFull(ParkingSpot type) {}
> }
> 
> 
> ```

> [!note]+ Code JS
> ```javascript
> // Enumeration
> const PaymentStatus = Object.freeze({
>   COMPLETED , 
>   FAILED ,
>   PENDING ,
>   UNPAID ,
>   REFUNDED
> });
> 
> const AccountStatus = Object.freeze({
>   ACTIVE, 
>   CLOSED, 
>   CANCELED, 
>   BLACKLISTED, 
>   NONE
> });
> 
> // Custom Person data type class
> class Person {
>   [[name]];
>   [[address]];
>   [[email]];
>   [[phone]];
> 
>   constructor(name, address, phone, email) {
>     this.#name = name;
>     this.#address = address;
>     this.#phone = phone;
>     this.#email = email;
>   }
> }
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
> // ParkingSpot is an abstract class
> class ParkingSpot {
>     [[id]];
>     [[isFree]];
>     [[vehicle]];
>     constructor(id, isFree, vehicle) {
>         if (this.constructor == ParkingSpot) {
>             throw new Error("Abstract classes can't be instantiated.");
>         }
>         else {
>             this.#id = id;
>             this.#isFree = isFree;
>             this.#vehicle = vehicle; // Refers to an instance of the Vehicle class
>         }
>     }
>     getIsFree() { }
>     // vehicle here refers to an instance of the Vehicle class
>     assignVehicle(vehicle) { }
>     removeVehicle() { }
> }
> 
> class Handicapped extends ParkingSpot {
>     // vehicle here refers to an instance of the Vehicle class
>     assignVehicle(vehicle) {
>         // definition
>     }
> }
> 
> class CompactSpot extends ParkingSpot {
>     // vehicle here refers to an instance of the Vehicle class
>     assignVehicle(vehicle) {
>         // definition
>     }
> }
> 
> class LargeSpot extends ParkingSpot {
>     // vehicle here refers to an instance of the Vehicle class
>     assignVehicle(vehicle) {
>         // definition
>     }
> }
> 
> class Motorcycle extends ParkingSpot {
>     // vehicle here refers to an instance of the Vehicle class
>     assignVehicle(vehicle) {
>         // definition
>     }
> }
> 
> 
> class Account {
>   [[userName]];
>   [[password]];
>   [[person]];
>   [[status]];
> 
>   // Data members
>   constructor(userName, password, person, status) {
>     if (this.constructor == Account) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>     else {
>       this.#userName = userName
>       this.#password = password
>       this.#person = person // Refers to an instance of the Person class
>       this.#status = status // Refers to the AccountStatus enum
>     }
>   }
> 
>   resetPassword() {}
> }
> 
> class Admin extends Account {
>   // spot here refers to an instance of the ParkingSpot class
>   addParkingSpot(spot) {}
>   // displayBoard here refers to an instance of the DisplayBoard class
>   addDisplayBoard(displayBoard) {}
>   // entrance here refers to an instance of the Entrance class
>   addEntrance(entrance) {}
>   // exit here refers to an instance of the Exit class
>   addExit(exit) {}
>   
>   // Will implement the functionality in this class
>   resetPassword() {
>     // definition
>   }
> }
> 
> class ParkingAttendant extends Account {
>   processTicket(ticketNumber) {}
>   
>   // Will implement the functionality in this class
>   resetPassword() {
>     // definition
>   }
> }
> 
> class DisplayBoard {
>     // Data members
>     [[id]];
>     [[parkingSpots]];
> 
>     constructor(id) {
>     this.#id = id;
>     this.#parkingSpots = new Map();
>   }
> 
>     // Member functions
>     addParkingSpot(spotType, spots) {}
>     showFreeSlot() {}
> }
> 
> class ParkinRate {
>     // Data members
>     [[id]];
>     [[hours]];
>     [[rate]];
>     constructor(id, hours, rate) {
>         this.#id = id;
>         this.#hours = hours;
>         this.#rate = rate;
>     }
> 
>     // Member function
>     calculate() {}
> }
> 
> class Entrance {
>     // Data members 
>     [[id]];
>     constructor(id) {
>         this.#id = id;
>     }
> 
>     // ticket here refers to an instance of the ParktingTicket class
>     getTicket() { }
> }
> 
> class Exit {
>     // Data members 
>     [[id]];
>     constructor(id, ticket) {
>         this.#id = id;
>     }
> 
>     // ticket here refers to an instance of the ParktingTicket class
>     validateTicket(ticket){
>         // Perform validation logic for the parking ticket
>         // Calculate parking charges, if necessary
>         // Handle the exit process
>      }
> }
> 
> class ParkingTicket{
>     [[ticketNo]];
>     [[timestamp]];
>     [[exit]];
>     [[amount]];
>     [[status]];
>     [[vehicle]];
>     [[payment]];
>     [[entrance]];
>     [[exitIns]];
> 
>     constructor(ticketNo, timestamp, exit,amount, status, vehicle, payment, entrance, exitIns) {
>         this.#ticketNo = ticketNo;
>         this.#timestamp = timestamp;
>         this.#exit = exit;
>         this.#amount = amount;
>         this.#status = status;
> 
>         // Following are the instances of their respective classes
>         this.#vehicle = vehicle;
>         this.#payment = payment;
>         this.#entrance = entrance;
>         this.#exitIns = exitIns;
>     }
> }
> 
> // Payment is an abstract class
> class Payment {
>     [[amount]];
>     [[status]];
>     [[timestamp]];
> 
>     constructor(amount, status, timestamp) {
>         if (this.constructor == Payment) {
>             throw new Error("Abstract classes can't be instantiated.");
>         }
>         else {
>             this.#amount = amount;
>             this.#status = status; // Refers to the PaymentStatus enum
>             this.#timestamp = timestamp;
>         }
>     }
>     initiateTransaction() { }
> }
> class Cash extends Payment{
>     initiateTransaction(){
>         // definition
>     }
> }
> class CreditCard extends Payment{
>     initiateTransaction(){
>         // definition
>     }
> }
> 
> class ParkingLot {
>     [[id]];
>     [[name]];
>     [[address]];
>     [[parkingRate]];
> 
>     constructor(id, name, address, parkingRate) {
>         if (ParkingLot._instance){
>             throw new Error("Singleton classes can't be instantiated more than once.")
>         }
>         // The ParkingLot is a singleton class that ensures it will have only one active instance at a time
>         // Both the Entrance and Exit classes use this class to create and close parking tickets
>         ParkingLot._instance = this;
> 
>        // Call the name, address and parking_rate 
>         this.#id = id;
>         this.#name = name;
>         this.#address = address;
>         this.#parkingRate = parkingRate;
> 
>         // Create initial entrance and exit hashmaps respectively
>         this.entrance = new Map();
>         this.exit = new Map();
> 
>         // Create a hashmap that identifies all currently generated tickets using their ticket number
>         this.tickets = new Map();
>     }
>     // Created a static method to access the singleton instance of ParkingLot
>     static getInstance() {
>         if(!ParkingLot._instance){
>             return new ParkingLot();
>         }
>         return ParkingLot._instance;
>     }
>     
>     // entrance here refers to an instance of the Entrance class
>     addEntrance(entrance) {}
>     // exit here refers to an instance of the Exit class
>     addExit(exit) {}
> 
>     // This function allows parking tickets to be available at multiple entrances
>     // vehicle here refers to an instance of the Vehicle class
>     // Returns a ParkingTicket instance
>     getParkingTicket(vehicle) {}
> 
>     // type here refers to an instance of the ParkingSpot class
>     isFull(type) {}
> }
> ```