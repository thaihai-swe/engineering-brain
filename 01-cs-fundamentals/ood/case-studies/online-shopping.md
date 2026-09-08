---
---
# online-shopping
> [!note]+ Definition
> Online retail platform enabling users to buy and sell products across various categories.
> 
> - **Key Features**:
>     - Offers **numerous product categories** for customers to browse and select.
>     - Provides **product reviews and ratings** to aid purchasing decisions.
>     - Allows customers to add products to a **shopping cart** and select a **payment method** during checkout.
>     - Sends **notifications** on order and shipment statuses until delivery.
>     - Enables users to **list products for sale** on the platform.
> 
> The system streamlines buying and selling, enhancing user experience with reviews, cart functionality, and order tracking.

> [!note]+ Expectation
> > [!note]+ Discoverability
> > - How will the buyer discover a product?
> > - How will the search surface result?
> 
> > [!note]+ Cart and check out
> > - How will the design adhere to such known best practices while also introducing innovative checkout semantics like “one-click purchase?”
> 
> > [!note]+ Payment methods
> > - How will the users pay? Will they use credit cards, gift cards, and so on?
> > - How will the payment method work with the checkout process?
> 
> > [!note]+ Reviews and ratings
> > - When can a user post a review and a rating?
> > - How are useful reviews tracked and less useful reviews deprioritized?

> [!note]+ Requirements
> **R1:** A customer can either be an authenticated user or a guest. The authenticated user is one with a registered account on the Amazon online shopping system, whereas a guest does not have a registered account.
> 
> **R2:** An authenticated user should be able to buy, sell, and search the products via the product name or category. A guest is only able to search for products.
> 
> **R3:** A product can have multiple reviews and ratings from multiple customers.
> 
> **R4:** An authenticated user should be able to add, remove, or modify product items in their shopping cart. The authenticated user can further check out and buy the items.
> 
> **R5:** The authenticated user should be able to specify a shipping address at the time of order.
> 
> **R5:** The authenticated user should be able to specify a shipping address at the time of order.
> 
> **R7:** An order can be canceled, only in the case that it hasn’t been shipped.
> 
> **R8:** Notifications are sent whenever there is a change in the order or shipping status.
> 
> **R9:** Shipment can be tracked to see the current status and the estimated time of arrival for the order.
> 
> **R10:** An admin should exist that can add, modify, or remove product categories and block users.
> 
> **Wish list**: Only users with an account (an authenticated user) can add a product to their wishlist. The `WishList` class can be used to move products to a cart and also check if it is currently available
> 
> **Discount**: A discount will be applied to the payment depending on special events such as Christmas, Black Friday, and so on. The class diagram provided below shows the relationship of `Discount` with the `Payment` class

> [!note]+ Use case
> > [!note]+ Actors
> > - **Admin:** This can add, remove, or update an account as well as add, modify, or delete existing product categories.
> > - **System: **This is responsible for sending out notifications for orders and shipping updates.
> > - **Authenticated user: **This actor can search for products using the catalog, place or cancel orders, and add new products to sell.
> > - **Guest:** The guest actor can search for products using the catalog, add items to a shopping cart and update it. However, it needs to become a registered/authenticated member to place an order.
> > 
> 
> > [!note]+ Use cases
> > > [!note]+ Admin
> > > - **Login/Logout: **To log in or log out of your account on Amazon
> > > - **Block/Unblock/Update/Delete account: **To block, unblock, or delete an account as well as modify account details
> > > - **Add/Modify/Delete product category: **To add, modify, or delete product categories
> > > - **Modify product: **To modify the details of any existing product
> > 
> > > [!note]+ Authenticated user
> > > - **Login/Logout: **To log in or log out of your account on Amazon
> > > - **Update/Delete account: **To delete an account or modify their own account details
> > > - **Add/Modify/Delete product: **To add a new product or modify the details of any existing product that a customer themselves added for selling. A user can also delete a product that they added for selling
> > > - **Search product: **To search for any particular product based on the given criteria (name or category)
> > > - **Add item to shopping cart: **To add an item to a shopping cart
> > > - **Update shopping cart: **To update the item quantities present in the shopping cart
> > > - **Checkout shopping cart: **To check out from the shopping cart into the payment section
> > > - **Add shipping address: **To add a shipping address
> > > - **Add credit card: **To pay the order amount via credit card
> > 
> > > [!note]+ Guest
> > > - **Register account: **To register for an account on Amazon
> > > - **Search product: **To search for any particular product based on the given criteria (name or category)
> > > - **Add item to shopping cart: **To add an item to a shopping cart
> > > - **Update shopping cart: **To update the item quantities present in the shopping cart
> > 
> > > [!note]+ System
> > > - **Send order notification: **To send a notification of an order after payment
> > > - **Send shipment update notification: **To send a notification of any updates in shipment
> > 
> > ![](images/online-shopping-01.png)

> [!note]+ Class diagram
> ![](images/online-shopping-02.png)
> 
> ![](images/online-shopping-03.png)
> 
> ![](images/online-shopping-04.png)

> [!note]+ Sequence diagram
> > [!note]+ Checkout and payment
> > ```mermaid
> > sequenceDiagram
> >     participant C as Customer
> >     participant SC as ShoppingCart
> >     participant O as Order
> >     participant P as Product
> >     participant PM as Payment
> > 
> >     C->>SC: getCart()
> >     SC-->>C: return items, amount
> >     C->>O: placeOrder(items, amount)
> >     O->>P: verify(items)
> >     alt product available
> >         P-->>O: available
> >         O->>O: updateOrderStatus
> >         O-->>C: ready for payment
> >         O->>PM: initiatePayment(amount)
> >         PM->>PM: process payment
> >         PM-->>O: return paymentStatus
> >     else product unavailable
> >         P-->>O: unavailable
> >         O-->>C: error: item unavailable
> >         
> >     end
> > ```

> [!note]+ Activity diagram
> > [!note]+ Buying a product
> > **Initial state: **The customer opens Amazon.
> > 
> > **Final state:** The customer proceeds with checkout.
> 
> > [!note]+ Customer receive order
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[The customer lands on checkout page]
> >     B --> C{The customer is asked for a payment option}
> >     C -->|Customer selects credit card| D[Customer submits credit card information]
> >     C -->|Customer selects cash on delivery| E[Selected items from the customers cart are removed]
> >     D --> F{The payment is confirmed?}
> >     F -->|Yes| G[The customer is shown their order summary]
> >     F -->|No| E
> >     G --> H[Shipment status is set as Active]
> >     H --> I[Shipment status is set as Completed]
> >     I --> J[Customer receives a notification]
> >     J --> K{The customer receives their package}
> >     E --> K
> >     C --> L{Cash on delivery was selected?}
> >     L -->|Yes| M[Customer pays cash to the delivery person]
> >     L -->|No| K
> >     M --> K
> >     K --> N[End]
> > ```

> [!note]+ Code
> ```javascript
> class Address {
>   [[zipCode]]
>   [[address]]
>   [[city]]
>   [[state]]
>   [[country]]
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
> const OrderStatus = Object.freeze({
>   UNSHIPPED, 
>   PENDING, 
>   SHIPPED, 
>   CONFIRMED, 
>   CANCELED, 
>   REFUNDED
> });
> 
> const AccountStatus = Object.freeze({
>   ACTIVE, 
>   INACTIVE, 
>   BLOCKED
> });
> 
> const ShipmentStatus = Object.freeze({
>   PENDING, 
>   SHIPPED, 
>   DELIVERED, 
>   ON_HOLD
> });
> 
> const PaymentStatus = Object.freeze({
>   CONFIRMED, 
>   DECLINED, 
>   PENDING, 
>   REFUNDED
> });
> 
> class Account {
>   [[userName]];
>   [[password]];
>   [[name]];
>   [[shippingAddress]];
>   [[status]];
>   [[email]];
>   [[phone]];
>   [[creditCards]];
>   [[bankAccounts]];
> 
>   constructor(userName, password, name, shippingAddress, status, email, phone, creditCards, bankAccounts) {
>     this.#userName = userName;
>     this.#password = password;
>     this.#name = name;
>     this.#shippingAddress = shippingAddress; // List of shipping addresses
>     this.#status = status; // Refers to the AccountStatus enum
>     this.#email = email;
>     this.#phone = phone;
>     this.#creditCards = creditCards; // List of credit cards
>     this.#bankAccounts = bankAccounts; // List of bank accounts
>   }
>   
>   // Returns list of shipping addresses
>   getShippingAddress();
>   // product here refers to an instance of the Product class
>   addProduct(product);
>   // review here refers to an instance of the ProductReview class
>   // product here refers to an instance of the Product class
>   addProductReview(review, product);
>   // product here refers to an instance of the Product class
>   deleteProduct(product);
>   // review here refers to an instance of the ProductReview class
>   // product here refers to an instance of the Product class
>   deleteProductReview(review, product);
>   resetPassword();
> }
> 
> class Admin {
>   [[account]]
> 
>   constructor(account) {
>     this.#account = account // Refers to an instance of the Account class
>   }
> 
>   // account here refers to an instance of the Account class
>   blockUser(account);
>   // category here refers to an instance of the ProductCategory class
>   addNewProductCategory(category);
>   // category here refers to an instance of the ProductCategory class
>   modifyProductCategory(category);
>   // category here refers to an instance of the ProductCategory class
>   deleteProductCategory(category);
> }
> 
> // Customer is an abstract class
> class Customer {
>   [[cart]];
>   constructor(cart) {
>     if (this.constructor == Customer) {
>       throw new Error("Abstract classes can't be instantiated.");
>     }
>     else {
>       this.#cart = cart; // Refers to an instance of the ShopppingCart class
>     }
>   }
>   // Returns the ShopppingCart class
>   getShoppingCart();
> }
> 
> class Guest extends Customer {
>   constructor(cart) {
>     super(cart);
>   }
>   registerAccount();
>   // Returns the ShopppingCart class
>   getShoppingCart() {
>     // functionality
>   }
> }
> 
> class AuthenticatedUser extends Customer {
>   [[account]];
>   [[order]];
> 
>   constructor(cart, order, account) {
>     this.#account = account; // Refers to an instance of the Account class
>     this.#order = order; // Refers to an instance of the Order class
>     super(cart, order);
>   }
> 
>   // order here refers to an instance of the Order class
>   // Returns a value from the OrderStatus enum
>   placeOrder(order);
>   // Returns the ShopppingCart class
>   getShoppingCart() {
>     // functionality
>   }
> }
> 
> class Product {
>   [[productId]];
>   [[name]];
>   [[description]];
>   [[image]];
>   [[price]];
>   [[category]];
>   [[reviews]];
>   [[availableItemCount]];
>   [[account]];
> 
>   constructor(productId, name, description, image, price, category, reviews, availableItemCount, account) {
>     this.#productId = productId;
>     this.#name = name;
>     this.#description = description;
>     this.#image = image;
>     this.#price = price;
>     this.#category = category; // Refers to an instance of the ProductCategory class
>     this.#reviews = reviews; // Refers to the list of the ProductReview instances
>     this.#availableItemCount = availableItemCount;
>     this.#account = account; // Refers to an instance of the Account class
>   }
> 
>   getAvailableCount();
>   updateAvailableCount();
>   updatePrice(newPrice);
> }
> 
> class ProductCategory {
>   [[name]];
>   [[description]];
>   [[products]];
> 
>   constructor(name, description, products) {
>     this.#name = name;
>     this.#description = description;
>     this.#products = products; // Refers to the list of products
>   }
> }
> 
> class ProductReview {
>   [[rating]];
>   [[review]];
>   [[image]];
>   [[user]];
> 
>   constructor(rating, review, image, user) {
>     this.#rating = rating;
>     this.#review = review;
>     this.#image = image;
>     this.#user = user; // Refers to an instance of the AuthenticatedUser class
>   }
> }
> 
> class CartItem {
>   [[quantity]];
>   [[price]];
> 
>   constructor(quantity, price) {
>     this.#quantity = quantity;
>     this.#price = price;
>   }
>   
>   updateQuantity(quantity);
> }
> 
> class ShoppingCart {
>   [[totalPrice]];
>   [[items]];
> 
>   constructor(totalPrice, items) {
>     this.#totalPrice = totalPrice;
>     this.#items = items; // List of items
>   }
> 
>   // item here refers to an instance of the Item class
>   addItem(item);
>   // item here refers to an instance of the Item class
>   removeItem(item);
>   getItems(); // Returns list of items
>   checkout();
> }
> 
> class Order {
>   [[orderNumber]];
>   [[status]];
>   [[orderDate]];
>   [[orderLog]];
>   [[shoppingCart]];
> 
>   constructor(orderNumber, status, orderDate, orderLog, shoppingCart) {
>     this.#orderNumber = orderNumber;
>     this.#status = status; // Refers to the OrderStatus enum
>     this.#orderDate = orderDate;
>     this.#orderLog = orderLog; // List of order logs
>     this.#shoppingCart = shoppingCart;
>   }
> 
>   sendForShipment();
>   // payment here refers to an instance of the Payment class
>   makePayment(payment);
>   // order_log here refers to an instance of the OrderLog class
>   addOrderLog(orderLog);
> }
> 
> class OrderLog {
>   [[orderNumber]];
>   [[creationDate]];
>   [[status]];
> 
>   constructor(orderNumber, creationDate, status) {
>     this.#orderNumber = orderNumber;
>     this.#creationDate = creationDate;
>     this.#status = status; // Refers to the OrderStatus enum
>   }
> }
> 
> class Shipment {
>   [[shipmentNumber]];
>   [[shipmentDate]];
>   [[estimatedArrival]];
>   [[shipmentMethod]];
>   [[shipmentLogs]];
> 
>   constructor(shipmentNumber, shipmentDate, estimatedArrival, shipmentMethod, shipmentLogs) {
>     this.#shipmentNumber = shipmentNumber;
>     this.#shipmentDate = shipmentDate;
>     this.#estimatedArrival = estimatedArrival;
>     this.#shipmentMethod = shipmentMethod;
>     this.#shipmentLogs = shipmentLogs; // List of shipment logs
>   }
> 
>   // shipmentLog here refers to an instance of the ShipmentLog class
>   addShipmentLog(shipmentLog);
> }
> 
> class ShipmentLog {
>   [[shipmentNumber]];
>   [[creationDate]];
>   [[status]];
> 
>   constructor(shipmentNumber, creationDate, status) {
>     this.#shipmentNumber = shipmentNumber;
>     this.#shipmentDate = creationDate;
>     this.#estimatedArrival = status; // Refers to the ShipmentStatus enum
>   }
> }
> 
> // Payment is an abstract class
> class Payment {
>   [[amount]];
>   [[timestamp]];
>   [[status]];
> 
>   constructor(amount, timestamp, status) {
>     if (this.constructor == Payment) {
>         throw new Error("Abstract classes can't be instantiated.");
>     }
>     else {
>       this.#amount = amount;
>       this.#timestamp = timestamp;
>       this.#status = status; // Refers to the PaymentStatus enum
>     }
>   }
>   
>   // Returns the PaymentStatus enum
>   makePayment();
> }
> 
> class CreditCard extends Payment {
>   [[nameOnCard]];
>   [[cardNumber]];
>   [[billingAddress]];
>   [[code]];
> 
>   constructor(amount, timestamp, status, nameOnCard, cardNumber, billingAddress, code) {
>     this.#nameOnCard = nameOnCard;
>     this.#cardNumber = cardNumber;
>     this.#billingAddress = billingAddress;
>     this.#code = code;
>     super(amount, timestamp, status);
>   }  
> 
>   // Returns the PaymentStatus enum
>   makePayment() {
>       // functionality
>   }
> }
> 
> class ElectronicBankTransfer extends Payment {
>   [[bankName]];
>   [[routingNumber]];
>   [[accountNumber]];
>   [[billingAddress]];
> 
>   constructor(amount, timestamp, status, bankName, routingNumber, accountNumber, billingAddress) {
>     this.#bankName = bankName;
>     this.#routingNumber = routingNumber; 
>     this.#accountNumber = accountNumber;
>     this.#billingAddress = billingAddress;
>     super(amount, timestamp, status);
>   } 
>   
>   // Returns the PaymentStatus enum
>   makePayment() {
>       // functionality
>   }
> }
> 
> class Cash extends Payment {
>   [[billingAddress]];
> 
>   constructor(amount, timestamp, status, billingAddress) {
>     this.#billingAddress = billingAddress;
>     super(amount, timestamp, status);
>   }
> 
>   // Returns the PaymentStatus enum
>   makePayment() {
>       // functionality
>   }
> }
> ```