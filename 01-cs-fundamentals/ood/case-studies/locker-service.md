---
---
# locker-service
> [!note]+ Definition
> **Amazon** is an online retail platform that allows its customers to place orders and buy products online. There are times when the customer is not available in the particular location to pick up the order. In such a case, Amazon Locker can be one of the most secure way of delivery.
> 
> **Amazon Locker** is also known as Amazon Hub or Amazon Hub Locker. It is a fully automated package delivery service provided by Amazon. Customers can choose any locker location as their delivery address and pick up the package from that location at no additional cost. In particular, when a customer places an order and chooses to get their item delivered to locker service, the system suggests the nearest available locker based on preferences. The order is packaged and placed in the locker. The customer gets the notification containing the code to open the locker, and they can pick up the package using that code within a valid amount of time. This is how the Amazon Locker service functions.This problem is applicable to any retailer who wants to deliver goods safely to their customers.
> 
> ![](data:image/svg+xml,%3csvg%20xmlns=%27http://www.w3.org/2000/svg%27%20version=%271.1%27%20width=%27501%27%20height=%27455.81%27/%3e)

> [!note]+ Expectation
> > [!note]+ Locker size
> > - Will every locker be of the same size?
> > - Is there any size restriction on an item that can be kept in the locker?
> 
> > [!note]+ Locker selection
> > More than one customer should not be able to access a locker at a single time. 
> > 
> > How will the system make sure that multiple customers do not get the same locker?
> > 
> > Will the customer choose the locker of his own choice, or will the system assign him a locker based on availability?
> > 
> > Can a customer get two lockers for different orders at the same time?
> > 
> > Will the system keep in mind the locker and package sizes while assigning the locker to the customer?
> > 
> 
> > [!note]+ Locker Status
> > Is there any time constraint on the package that can be kept in the locker?
> > 
> > What will happen if the customer does not come to pick up his package within the valid time period?
> 
> > [!note]+ Return an item
> > - Can the customer return an item through the Amazon Locker service?
> > - If yes, will they get the same locker from which they picked up the item?
> > - How will the locker be assigned to the customer while returning an item?

> [!note]+ Requirements
> ![](images/locker-service-02.png)
> 
> **R1:** While ordering the item(s), the customer can choose the nearest location to pick up the order package from the locker.
> 
> **R2:** One or more items can be contained in one order. An order will be placed in a package before the delivery.
> 
> **R3:** There can be different sizes of lockers including extra small, small, medium, large, extra large, and double extra large.
> 
> **R4:** The locker is assigned to the customer based on the size of the order package.
> 
> **R5:**When the order package is delivered to the locker location specified by the customer, a 6-digit code will be sent to the customer to open the locker.
> 
> **R6:** The package will be kept or placed inside the locker for three days only.
> 
> **R7:** If the customer does not pick up the package from their locker within three days, the refund process will be initiated and the customer won’t be  allowed to pick up the package any longer.
> 
> **R8:** Only eligible packages can be placed in the locker such that the size of the package must be less than the size of the locker.
> 
> **R9:** There can be multiple lockers at every locker location.
> 
> **R10:** The Amazon Locker is accessed within a specific time. Every location has its opening and closing time. Therefore, the customer should pick up the  package during this time period.
> 
> **R11:** The item can be returned to the Amazon Locker if it doesn’t match the expectation of the customer or is faulty, and there is a refund policy available for that product.
> 
> **R12:** To return an item, the customer needs to choose the nearest locker location. An available locker will be assigned to them based on the size and location.
> 
> **R13:** When the customer picks up the order package from the locker, the locker’s state is changed to closed, and the customer will no longer be able to open the locker with the given code.

> [!note]+ Use case
> > [!note]+ Actors
> > - **Customer: **This is Amazon's customer who ordered a package delivered to the Amazon
> > Locker. It can enter the code at the locker and get its product. This
> > actor can also request a return and put the package back at the locker.
> > - **Delivery guy: **This can also enter the code and add the product to the locker so the
> > "Customer" can pick it up. This actor can pick up a returned package
> > from the locker.
> > - **System:** This can send the delivery and due date 
> > notifications, generate code, validate code, and choose a locker. It can
> >  also find the locker and open or close the locker door.
> 
> > [!note]+ Use case
> > ### Customer
> > 
> > - **Enter code: **To enter the code to open a locker
> > - **Add product: **To add a product to the locker
> > - **Remove product: **To pick up the product from the locker
> > - **Delivery notification: **To notify about the product location status
> > - **Submit return request: **To submit a return request to return a product
> > - **Overdue notification: **To notify if the date and time for the product pickup are passed
> > 
> > ### Delivery guy
> > 
> > - **Enter code: **To enter the code to open a locker
> > - **Add product: **To add a product to the locker
> > - **Remove product: **To pick up the product from the locker
> > - **Return notification: **To notify about the product return status
> > 
> > ### System
> > 
> > - **Validate code: **To validate the locker code entered
> > - **Find locker: **To find the locker as per the code entered
> > - **Lock/unlock door: **To lock or unlock the door lock
> > - **Return notification: **To notify about the product return status
> > - **Generate code: **To generate the locker code
> > - **Issue locker: **To issue the appropriate locker depending upon product size
> > - **Overdue notification: **To notify if the date and time for the product pickup are passed
> > - **Delivery notification: **To notify about the product location status
> 
> ![](images/locker-service-01.png)

> [!note]+ Class diagram
> ![](images/locker-service-03.png)
> 
> ![](images/locker-service-04.png)
> 
> > [!note]+ Notification
> > The notification is sent to the customer when an order is shipped. A `Notification` class has a `customerId`, `orderId`, and `lockerId` that specify the customer to whom the notification has to be sent, against the order the notification has to be sent, and the locker where the order has arrived, respectively. Moreover, this class contains a 6-digit code to open the locker. 
> > 
> > ![](images/locker-service-05.png)
> 
> > [!note]+ Package and locker package
> > The `Package` class represents the order which is packaged. The package is what can be kept in the locker. Each package has its own id and size. Moreover, the `Package` class has an `Order `type attribute to show against which order the package is sent
> > 
> > The package that is kept inside the locker is represented by the `LockerPackage` class. Since an item kept in a locker has a validity of certain days, we have `codeValidDays` to keep track of this. This class contains `lockerId` to keep track of which locker contains a particular package. The code to open the locker for that package is stored in the `code` class and the `packageDeliverTime` class stores information about when the package is delivered to the particular locker. 
> > 
> > ![](images/locker-service-06.png)
> 
> > [!note]+ Locker
> > Every locker has its ID, size, and reference to the location ID. Moreover, the `Locker` class has a member, `lockerState`, to specify the present state of the locker. We can add a package to the locker and remove a package from the locker.
> > 
> > ![](images/locker-service-07.png)
> 
> > [!note]+ Location
> > A locker is kept at the location. Since a location may contain more than one locker, we have a list of lockers in the `LockerLocation` class. The `longitude` and `latitude` are used to store the location. According to the requirements, the specific locker is opened only for a particular period of time and the customer can only get a package from the locker if they visit the locker during the location timing. The `openTime` and `closeTime` variables store information about the timings applicable to the particular locker location.
> > 
> > ![](images/locker-service-08.png)
> 
> > [!note]+ Locker services
> > The `LockerService` class is the main class of the Amazon Locker service system and contains a reference to the list of locker locations.
> 
> > [!note]+ Enum
> > `LockerStatus`: The locker status describes the current status of the locker, whether it is closed, booked, or available.
> > 
> > `LockerSize`:
> >  The locker size expresses the size of the locker, whether it is extra 
> > small, small, medium, large, extra large, or double extra large.
> 
> > [!note]+ Relationship
> > > [!note]+ Association
> > > ![](images/locker-service-09.png)
> > 
> > > [!note]+ Composition
> > > ![](images/locker-service-10.png)
> 
> ![](images/locker-service-11.png)
> 
> 

> [!note]+ Design pattern
> In the Amazon Locker service, there are multiple lockers at the given locker location. There are also different locker locations which are specified by the customer. Therefore, the system assigns the most appropriate locker to the customer by considering the customer’s location, and locker size. Therefore, the Strategy design pattern can be applied here. Other than that, our system can also have the following strategies:
> 
> - OTP generation
> - Random number generation
> - Locker assignment
> - Locker filtration
> 
> We can also use the Repository design pattern for the Amazon Locker system, where we can make the following repositories:
> 
> - Locker repository
> - Package repository

> [!note]+ Sequence diagram
> Sequence diagrams are a great way to understand the interactions between different entities and objects in the system. 
> 
> ```mermaid
> 
> sequenceDiagram
>     participant Customer
>     participant System
>     participant Locker
>     Customer->>System: requestReturn(package)
>     alt request approved
>         System-->>Customer: send OTP code
>         Customer->>System: verifyOTP(code)
>         alt verification successful
>             System->>Locker: requestLocker()
>             Locker-->>System: return locker
>             System-->>Customer: assign locker
>             Customer->>Locker: place package
>         else verification failed
>             System-->>Customer: error
>         end
>     else request unapproved
>         System-->>Customer: return not approved
>     end
> ```

> [!note]+ Activity diagram
> Activity diagrams are a great way to visualize the flow of messages from one activity to the other in the system. 
> 
> > [!note]+ Pickup
> > **Initial state: **A customer who has ordered a product from Amazon comes to the Amazon Locker to pick up the product.
> > 
> > **Final state: **The customer either successfully gets the product or the system shows an incorrect code error.
> > 
> > ```mermaid
> > 
> > graph TD;
> >     start([Start]) --> A[Customer receives OTP];
> >     A --> B[Customer goes to locker];
> >     B --> C[Customer enters code];
> >     C --> D{Code validation};
> >     D -- Incorrect --> endd;
> >     D -- Correct --> E[Search for locker];
> >     E --> F[Open locker];
> >     F --> G[Customer picks up product];
> >     G --> endd[End];
> > 
> > ```

> [!note]+ Code
> > [!note]+ JS
> > ```javascript
> > // definition of enumerations used in the Amazon Locker service
> > const LockerSize = Object.freeze({
> >     EXTRA_SMALL,
> >     SMALL,
> >     MEDIUM,
> >     LARGE,
> >     EXTRA_LARGE,
> >     DOUBLE_EXTRA_LARGE
> > });
> > const LockerState = Object.freeze({
> >     CLOSED,
> >     BOOKED,
> >     AVAILABLE
> > });
> > 
> > 
> > 
> > class Item {
> >   [[itemId]];
> >   [[quantity]];
> >   constructor(itemId, quantity) {
> >     this.#itemId = itemId;
> >     this.#quantity = quantity; 
> >   }
> > }
> > 
> > class Order {
> >   [[orderId]];
> >   [[items]];
> >   [[deliveryLocation]];
> >   constructor(orderId, items, status) {
> >     this.#orderId = orderId;
> >     this.#items = items; // List of items
> >     this.#deliveryLocation = deliveryLocation; 
> >   }
> > }
> > 
> > 
> > class Package {
> >   [[packageId]];
> >   [[packageSize]];
> >   [[order]];
> > 
> >     constructor(packageId, packageSize, order) {
> >         this.#packageId = packageId;
> >         this.#packageSize = packageSize;
> >         this.#order = order;
> >     }
> >   pack();
> > }
> > 
> > class LockerPackage extends Package {
> >   [[codeValidDays]];
> >   [[lockerId]];
> >   [[packageId]];
> >   [[code]];
> >   [[packageDeliveryTime]];
> >     constructor(codeValidDays, lockerId, packageId, code, packageDeliveryTime, packageId, packageSize, order) {
> >         this.#codeValidDays = codeValidDays;
> >         this.#lockerId = lockerId; 
> >         this.#packageId = packageId;
> >         this.#code = code; 
> >         this.#packageDeliveryTime = packageDeliveryTime;
> >         super(packageId, packageSize, order);
> >     }
> >   isValidCode();
> >   verifyCode(code);
> > }
> > 
> > 
> > class Locker {
> >   [[lockerId]];
> >   [[lockerSize]];
> >   [[locationId]];
> >   [[lockerState]];
> > 
> >   constructor(lockerId, lockerSize, locationId, lockerState){
> >     this.#lockerId = lockerId;
> >     this.#lockerSize = lockerSize;
> >     this.#locationId = locationId;
> >     this.#lockerState = lockerState;
> >   }
> >   addPackage();
> >   removePackage();
> > }
> > 
> > class LockerLocation {
> >   [[name]];
> >   [[lockers]];
> >   [[longitude]];
> >   [[latitude]];
> >   [[openTime]];
> >   [[closeTime]];
> > 
> >   constructor(name, lockers, longitude, latitude, openTime, closeTime){
> >     this.#name = name;
> >     this.#lockers = new Array();  // list of lockers
> >     this.#longitude = longitude;
> >     this.#latitude = latitude;
> >     this.#openTime = openTime;
> >     this.#closeTime = closeTime; 
> >   }
> > }
> > 
> > 
> > class LockerService {
> >     [[locations]];
> >     constructor(){
> >         this.#locations = new Array();
> >     }
> > 
> >     // The LockerService is a singleton class that ensures it will have only one active instance at a time
> >     [[lockerService]] = null;
> >     
> >     // Created a static method to access the singleton instance of LockerService class
> >     getInstance() {
> >         if (lockerService == null) {
> >             lockerService = new LockerService();
> >         }
> >         return lockerService;
> >     }
> > }
> > 
> > class Notification {
> >     [[customerId]];
> >     [[orderId]];
> >     [[lockerId]];
> >     [[code]];
> >     constructor(customerId, orderId, lockerId, code) {
> >         this.#customerId = customerId;
> >         this.#orderId = orderId;
> >         this.#lockerId = lockerId;
> >         this.#code = code;
> >     }
> >     send();
> > }
> > 
> > ```
> 
> > [!note]+ C#
> > ```c#
> > // definition of enumerations used in the Amazon Locker service
> > enum LockerSize {
> >     EXTRA_SMALL,
> >     SMALL,
> >     MEDIUM,
> >     LARGE,
> >     EXTRA_LARGE,
> >     DOUBLE_EXTRA_LARGE
> > }
> > enum LockerState {
> >     CLOSED,
> >     BOOKED,
> >     AVAILABLE
> > }
> > 
> > class Item {
> >   private string itemId;
> >   private int quantity;
> > }
> > 
> > class Order {
> >   private string orderId;
> >   private List<Item> items;
> >   private string deliveryLocation;
> > }
> > 
> > class Package {
> >   private string packageId;
> >   private double packageSize;
> >   private Order order;
> > 
> >   public void Pack();
> > }
> > 
> > class LockerPackage : Package {
> >   private int codeValidDays;
> >   private string lockerId;
> >   private string packageId;
> >   private string code;
> >   private DateTime PackageDeliveryTime;
> > 
> >   public bool IsValidCode();
> >   public bool VerifyCode(String code);
> > }
> > 
> > 
> > class Locker {
> >   private string lockerId;
> >   private LockerSize lockerSize;
> >   private string locationId;
> >   private LockerState lockerState;
> > 
> >   public bool AddPackage();
> >   public bool RemovePackage();
> > }
> > 
> > class LockerLocation {
> >   private string name;
> >   private List<Locker> lockers;
> >   private double longitude;
> >   private double latitude;
> >   private DateTime openTime;
> >   private DateTime closeTime;
> > }
> > 
> > 
> > 
> > class LockerService {
> >     private List<LockerLocation> locations;
> > 
> >     // The LockerService is a singleton class that ensures it will have only one active instance at a time
> >     private static LockerService lockerService = null;
> >     
> >     // Created a static method to access the singleton instance of LockerService class
> >     public static LockerService GetInstance() {
> >         if (lockerService == null) {
> >             lockerService = new LockerService();
> >         }
> >         return lockerService;
> >     }
> > }
> > 
> > class Notification {
> >     private String customerId;
> >     private String orderId;
> >     private String lockerId;
> >     private String code;
> > 
> >     public void Send();
> > }
> > 
> > 
> > 
> > 
> > ```