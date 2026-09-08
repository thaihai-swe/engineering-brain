---
---
# vending-machine
> [!note]+ Expectation
> > [!note]+ Money handling
> > - What should the system do if we pay less money than the product price?
> > - What should the system do if we pay more money than the product price?
> > - Can the credit card be used to input money or can only cash be used?
> 
> > [!note]+ States
> > - What function do the vending machines perform? Alternatively, how many different states can the vending machines have?
> > - After inserting money into the machine, what does the system do?
> > - Who presses the vending machine button, and what happens after pressing it?
> > - What does the dispense function do?
> > - If the vending machine is in a dispense state, is it possible to insert money?
> > - If you are in `NoMoneyInsertedState` and try to select a product without paying money, would you be able to select a product?

> [!note]+ Requirement collection
> **R1:** There are different products placed at different positions in the vending machine.
> 
> **R2:** The vending machine can be in one of these three states:
> 
> - `NoMoneyInsertedState`: There is no money inserted into the machine.
> - `MoneyInsertedState`: Money is inserted into the machine.
> - `DispenseState`: The machine gives out the product.
> 
> **R3:** There can be two actors in the system. One is the user and the other is the admin.
> 
> **R4:** The admin can add a product to the machine or remove a product from the machine.
> 
> **R5:** The system should allow the users to select a product they want to purchase from the machine by specifying the rack number.
> 
> **R6:** The user can insert money into the machine in the form of cash.
> 
> **R7:** The system should be able to calculate the money inserted into the machine.
> 
> **R8:** The system should check whether the user inserted the exact amount required for the specific product into the machine.
> 
> **R9:** If the amount is greater than the product price, the system should change back the user and dispense the product.
> 
> **R10:** If the amount is less than the product price, the system should display an error message and return the money.
> 
> **Refund/Cancel**: The vending machine should have the 
> option to cancel the operation. In that case, the customers will get a 
> refund. The class diagram provided below shows the refund functionality 
> in all states:

> [!note]+ Use case diagram
> > [!note]+ Actors
> > - **Customer: **This actor can view, select and take products, insert money, and take out change from the machine.
> > - **Operator:** This actor can do everything a "Customer" can do. It can also add or remove products and remove cash from the machine.
> > - **System:** This actor can search for the selected product and dispatch it after validating money.
> 
> > [!note]+ Use case
> > ### Customer
> > 
> > - **View products: **To view all available products in the vending machine
> > - **Select products: **To select a product to buy from the vending machine
> > - **Insert money: **To insert money to buy products from the vending machine
> > - **Take product: **To take out products from the vending machine
> > - **Take change:** To take out change from the vending machine
> > 
> > ### Operator
> > 
> > - **Add product:** To add new products inside the vending machine
> > - **Remove product:** To remove products from the vending machine
> > - **Cash remove:** To remove collected cash from the vending machine
> > 
> > ### System
> > 
> > - **Search product: **To search for the selected product in the machine to dispatch it
> > - **Validate money: **To validate that the money is legal
> > - **Dispense product:** To dispense selected products so customers can take them
> > - **Return change: **To return the change to the customer if the inserted amount is less than the purchased product price
> 
> ![](images/vending-machine-01.png)

> [!note]+ Class diagram
> ![](images/vending-machine-02.png)
> 
> ![](images/vending-machine-03.png)
> 
> In the class diagram above, we can see a function,` refundFullMoney()`, in all states which is used to refund the full money. Here is the definition of the `refundFullMoney()` function according to each state:
> 
> - `NoMoneyInsertedState`: In this state, the `refundFullMoney() `function throws an exception or warning, “please insert some cash first” because we we have not inserted any money yet.
> - `MoneyInsertedState`: In this state, we know the customer inserted the cash because, due to this, we shifted the state of the vending machine from `NoMoneyInsertedState` to `MoneyInsertedState`. If the customer uses the refund option, then the `refundFullMoney()` function will call and return the full amount back in the change tray.
> - `DispenseState`: In this state, the `refundFullMoney()` function is blocked. We can say that if the customer uses the refund
> option, then the system does not do anything. This is because, in this
> state, the customer has already selected a product, and the vending
> machine is in the dispense state.
> 
> > [!note]+ Relationship
> > - The `VendingMachine` class is composed of the `Rack` class.
> > - The `Inventory` class is composed of the `Product` class.
> > - The `VendingMachine` class contains the `State` interface.
> > - The `VendingMachine` class has a one-way association with the `Inventory` class.
> > - The `Rack` class has a one-way association with the `Product` class.

> [!note]+ Activity diagram
> Activity diagrams are a great way to visualize the flow of messages from one activity to the other in the system. There can be different activity diagrams that we can create for our vending machine. In this lesson, we will create an activity diagram for the following activity.
> 
> [https://github.com/haint97/mark-down/blob/master/OOD/Vending Machine/Product Purchase.md](https://github.com/haint97/mark-down/blob/master/OOD/Vending%20Machine/Product%20Purchase.md)
> 
> ![](images/vending-machine-04.png)

> [!note]+ Code
> > [!note]+ JS
> > ```c#
> > // Enumerations
> > const ProductType = Object.freeze({
> >   CHOCOLATE, 
> >   SNACK, 
> >   BEVERAGE, 
> >   OTHER
> > });
> > class State {
> >     insertMoney(machine, amount);
> >     pressButton(machine, rackNumber);
> >     returnChange(amount);
> >     updateInventory(machine, rackNumber);
> >     dispenseProduct(machine, rackNumber);
> > }
> > 
> > class NoMoneyInsertedState extends State {
> >     insertMoney(machine, amount) {
> >         // changes state to MonenInsertedState
> >     }
> >     pressButton(machine, rackNumber);
> >     returnChange(amount);
> >     updateInventory(machine, rackNumber);
> >     dispenseProduct(machine, rackNumber);
> > }
> > 
> > class MoneyInsertedState extends State {
> >     insertMoney(machine, amount);
> >     pressButton(machine, rackNumber) {
> >         // check if product item is available
> >         // validate money
> >         // change state to DispenseState 
> >     }
> >     returnChange(amount);
> >     updateInventory(machine, rackNumber);
> >     dispenseProduct(machine, rackNumber);
> > }
> > 
> > class DispenseState extends State {
> >     insertMoney(machine, amount);
> >     pressButton(machine, rackNumber);
> >     returnChange(amount);
> >     updateInventory(machine, rackNumber);
> >     dispenseProduct(machine,rackNumber) {
> >         // dispense product
> >         // change state to NoMoneyInsertedState
> >     }
> > }
> > 
> > class Product {
> >   [[name]];
> >   [[id]];
> >   [[price]];
> >   [[type]];
> >     constructor(name, id, price, type){
> >         this.#name = name;
> >         this.#id = id;
> >         this.#price = price;
> >         this.#type = type; // ProductType object
> >     }
> > }
> > class Rack {
> >   [[productIds]];
> >   [[rackNumber]];
> >     constructor(productIds, rackNumber){
> >         this.#productIds = productIds;
> >         this.#rackNumber = rackNumber;
> >     }
> >   isEmpty();
> > }
> > 
> > class Inventory {
> >   [[noOfProducts]];
> >   [[products]];
> >     constructor(noOfProducts, products){
> >         this.#noOfProducts = noOfProducts;
> >         this.#products = products; 
> >     }
> >   addProduct(productId, rackId);
> >   removeProduct(productId,rackId);
> > }
> > 
> > class VendingMachine {
> >     [[currentState]];
> >     [[amount]];
> >     [[noOfRacks]];
> >     [[racks]];
> >     [[availableRacks]];
> >     constructor(currentState, amount, noOfRacks, racks, availableRacks) {
> >         if (VendingMachine._instance){
> >             throw new Error("Singleton classes can't be instantiated more than once.")
> >         }
> >         // The VendingMachine is a singleton class that ensures it will have only one active instance at a time
> >         VendingMachine._instance = this;
> > 
> >         this.#currentState = currentState;
> >         this.#amount = amount;
> >         this.#noOfRacks = noOfRacks;
> >         this.#racks = racks;
> >         this.#availableRacks = availableRacks;
> >     }
> >     // Created a static method to access the singleton instance of VendingMachine
> >     static getInstance() {
> >         if(!VendingMachine._instance){
> >             return new VendingMachine();
> >         }
> >         return VendingMachine._instance;
> >     }
> >     insertMoney(amount);
> >     pressButton(rackNumber);
> >     returnChange(amount);
> >     updateInventory(rackNumber);
> >     dispenseProduct(rackNumber);
> >     getProductIdAtRack(rackNumber);
> > }
> > 
> > ```
> 
> > [!note]+ C#
> > ```c#
> > // Enumerations
> > enum ProductType {
> >   CHOCOLATE,
> >   SNACK,
> >   BEVERAGE,
> >   OTHER
> > }
> > // State is an interface
> > public interface State {
> >     // Interface method (does not have a body)
> >     public void InsertMoney(VendingMachine machine, double amount);
> >     public void PressButton(VendingMachine machine, int rackNumber);
> >     public void ReturnChange(double amount);
> >     public void UpdateInventory(VendingMachine machine, int rackNumber);
> >     public void DispenseProduct(VendingMachine machine, int rackNumber);
> > }
> >  
> > class NoMoneyInsertedState : State {
> >     public void InsertMoney(VendingMachine machine,double amount) {
> >       // changes state to MonenInsertedState
> >     }
> >     public void PressButton(VendingMachine machine, int rackNumber) {}
> >     public void ReturnChange(double amount) {}
> >     public void UpdateInventory(VendingMachine machine, int rackNumber) {}
> >     public void DispenseProduct(VendingMachine machine, int rackNumber) {}
> > }
> > 
> > class MoneyInsertedState : State {
> >     public void InsertMoney(VendingMachine machine, double amount) {}
> >     public void PressButton(VendingMachine machine, int rackNumber) {
> >         // check if product item is available
> >         // validate money
> >         // change state to DispenseState 
> >     }
> >     public void ReturnChange(double amount) {}
> >     public void UpdateInventory(VendingMachine machine, int rackNumber) {}
> >     public void DispenseProduct(VendingMachine machine, int rackNumber) {}
> > }
> > 
> > class DispenseState : State {
> >     public void InsertMoney(VendingMachine machine, double amount) {}
> >     public void PressButton(VendingMachine machine, int rackNumber){ }
> >     public void ReturnChange(double amount) {}
> >     public void UpdateInventory(VendingMachine machine, int rackNumber) {}
> >     public void DispenseProduct(VendingMachine machine, int rackNumber) {
> >         // dispense product
> >         // change state to NoMoneyInsertedState
> >     }
> > }
> > class Product {
> >   private string name;
> >   private int id;
> >   private double price;
> >   private ProductType type;
> > }
> > 
> > class Rack {
> >   private List<int> productIds;
> >   private int rackNumber;
> >   
> >   public bool IsEmpty();
> > }
> > 
> > class Inventory {
> >   private int noOfProducts;
> >   private List<Product> products;
> > 
> >   public void AddProduct(int productId, int rackId);
> >   public void RemoveProduct(int productId, int rackId);
> > }
> > class VendingMachine {
> >     private State currentState;
> >     private double amount;
> >     private int noOfRacks;
> >     private List<Rack> racks; 
> >     private List<int> availableRacks; 
> > 
> >     // The VendingMachine is a singleton class that ensures it will have only one active instance at a time
> >     private static VendingMachine vendingMachine = null;
> > 
> >     // Created a private constructor to add a restriction (due to Singleton)
> >     VendingMachine() {}
> > 
> >     // Created a static method to access the singleton instance of VendingMachine
> >     public static VendingMachine GetInstance {
> >         get {
> >             if (vendingMachine == null) {
> >                 vendingMachine = new VendingMachine();
> >             }
> >             return vendingMachine;
> >         }
> >     }
> > 
> >     public void InsertMoney(double amount) {}
> >     public void PressButton(int rackNumber) {}
> >     public void ReturnChange(double amount) {}
> >     public void UpdateInventory(int rackNumber) {}
> >     public void DispenseProduct(int rackNumber) {}
> >     public int GetProductIdAtRack(int rackNumber) {}
> > }
> > ```