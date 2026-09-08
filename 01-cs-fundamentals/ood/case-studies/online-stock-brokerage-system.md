---
---
# online-stock-brokerage-system
> [!note]+ Definition
> An online stock brokerage system serves as an intermediary for buying and selling stocks online, streamlining trading processes.
> 
> - **Key Features**:
>     - Enables users to **monitor and execute transactions** and view **performance graphs** for portfolio stocks.
>     - Provides **transaction protection** and **notifications** for stock price changes.
>     - Utilizes automation to **speed up trading**, reduce costs, and offer quick access to **stock information**, **market trends**, and **current prices**.
> 
> The system enhances efficiency and accessibility in stock trading for users.

> [!note]+ Discoverability
> - How do the members search the stock inventory?
> - How will the search surface result?

> [!note]+ Visibility
> Can every member see the current levels of stock positions at any time?

> [!note]+ Order type
> How many types of stock trade orders are the users able to place, for example, a market order, loss order, etc?

> [!note]+ Multiplicity
> - Can the members have multiple watch lists containing multiple stock quotes?
> - Can a member buy multiple lots of the same stock at different times?

> [!note]+ Requirements
> **R1:** The system should allow the user to easily trade in stocks (buy or sell the stocks).
> 
> **R2:** Users are allowed to have numerous watchlists consisting of different stock quotes.
> 
> **R3:** Users may own different lots of the same stock. This implies that the system should be able to distinguish between several lots of the same stock if a user has purchased the same stock more than once.
> 
> **R4:** Every time a trade order is carried out, the system should be able to notify users.
> 
> **R5:** The system should allow the user to order the stock trade of the types given below:
> 
> - **Market order:** Buy or sell stocks at the current market price.
> - **Limit order:** Buy or sell stocks at the price set by the user.
> - **Stop-loss order:** Buy or sell stocks when they reach a certain price.
> - **Stop-limit order:** Buy or sell stocks with a restriction on the limit price (maximum price to be paid, minimum price to be received, etc).
> 
> **R6:** The system should allow the user to make deposits and withdrawals using checks, wire transfers, or electronic bank transfers.
> 
> Press+to interact

> [!note]+ Use case
> > [!note]+ Actors
> > **Member: **This actor can search the stock, place an order to buy or sell stocks, create an account, start a membership, add stocks to the wishlist, add buying and selling limits as well as perform transactions in three ways. It can also create and update accounts, perform login and logout, and cancel membership.
> > 
> > **Admin:** This can create and update accounts, perform login and logout, cancel membership, and block or unblock members.
> > 
> > **System:** This is responsible for notifying the member about the order status and transactions. It can also fetch stock quotes from the stock exchange.
> 
> > [!note]+ Use cases
> > > [!note]+ Member
> > > - **Create account: **To create a new account in** **the online stock brokerage system
> > > - **Cancel membership: **To cancel an old online stock brokerage system membership
> > > - **Update account: **To update account details in the online stock brokerage system
> > > - **Login/Logout:** To log in and out of the online stock brokerage system account
> > > - **Cancel order: **To cancel any buying or selling stock order in the online stock brokerage system
> > > - **View stock positions:** To view live positions and pricing of stocks in the stock exchange
> > > - **Add stock to wishlist: **To add a stock to a member's wishlist
> > > - **Create/update wishlist**: To add and remove stocks from the existing or new wishlist
> > > - **Search stock inventory:** To search for a stock in the stock inventory
> > > - **Place order**: To place an order to buy or sell the order
> > > - **Deposit/withdraw money: **To deposit or withdraw money to and from your account
> > 
> > > [!note]+ Admin
> > > - **Create account: **To create a new account in** **the online stock brokerage system
> > > - **Cancel membership: **To cancel an old online stock brokerage system membership
> > > - **Update account: **To update account details in the online stock brokerage system
> > > - **Login/Logout:** To log in and out of the online stock brokerage system account
> > > - **Block/unblock member:** To block and unblock a member from the online stock brokerage system
> > 
> > > [!note]+ System
> > > - **Fetch stocks quotes from stock exchange: **To fetch stock price from the stock inventory in the online stock brokerage system
> > > - **Send order status change notification:** To notify about the change in the order status in the online stock brokerage system
> > > - **Send deposit/withdrawal status change notification: **To notify about the deposit and withdrawal of money
> 
> > [!note]+ Diagram
> > ![](images/online-stock-brokerage-system-01.png)

> [!note]+ Class Diagram
> A member may purchase various lots of the same stock at various dates. The `StockLot` class will represent these particular lots.
> 
> All the stocks that the user owns will be included in the `StockPosition` class.
> 
> `MarketOrder`: This allows customers to purchase or sell equities immediately at the market's going rate (current market price).
> 
> `LimitOrder`: A user may specify a price at which they wish to purchase or sell a stock.
> 
> `StopLossOrder`: An order to purchase or sell whenever the stock hits a specific price.
> 
> `StopLimitOrder`**: **The `StopLimitOrder` becomes a limit order to purchase or sell at the limit price, or better, if the stop price is reached.
> 
> Multiple order parts might be used to complete an order. The `OrderPart` class contains the price, quantity, and execution date.
> 
> ![](images/online-stock-brokerage-system-02.png)

> [!note]+ Sequence diagram
> > [!note]+ Selling stock
> > ```mermaid
> > sequenceDiagram
> >     participant Member
> >     participant StockInventory
> >     participant StockExchange
> > 
> >     Member->>StockInventory: selectStock()
> >     Member->>StockInventory: selectOrderType()
> >     Member->>StockInventory: selectStockQty()
> >     Member->>StockInventory: selectTimePriceLimit()
> >     Member->>StockInventory: selectTimeEnforcement()
> > 
> >     alt stockStatus = available
> >         StockInventory->>StockInventory: deductStock()
> >         StockInventory->>StockExchange: sendOrderDetails()
> >         StockExchange-->>StockInventory: acknowledge
> >         StockInventory-->>Member: order placed
> >     else stockStatus = unavailable
> >         StockInventory-->>Member: stock unavailable
> >     end
> > ```

> [!note]+ Activity diagram
> **Initial state: **The member selects a stock to buy.
> 
> **Final state: **There are two final states present in this activity diagram, shown below:
> 
> - The member successfully buys a stock from the online stock brokerage system.
> - Due to the unavailability of a sufficient deposit, members aren't able to buy the stocks.
> 
> ```mermaid
> flowchart TD
>     A[Start] --> B[Member selects the stock to buy]
>     B --> C[Member selects the order type]
>     C -->|Market| D[Member selects the number of stock]
>     C -->|Limit| D
>     C -->|Stop loss| D
>     C -->|Stop limit| D
>     D --> E[Member selects the time price limit]
>     E --> F[Member selects time enforcement]
>     F --> G{Check if enough deposit is available?}
>     G -->|Yes| H[Funds deducted from the account]
>     G -->|No| I[Show error message]
>     H --> J[Order sent to the stock exchange]
>     J --> K[Acknowledgement received from exchange]
>     K --> L[Order placed message sent to the customer]
>     I --> M[End]
>     L --> M
> ```

> [!note]+ Code
> > [!note]+ Js
> > ```javascript
> > // Enumeration
> > const OrderStatus = Object.freeze({
> >   OPEN, 
> >   FILLED, 
> >   PARTIALLY_FILLED, 
> >   CANCELED
> > });
> > 
> > const TimeEnforcementType = Object.freeze({
> >   GOOD_TILL_CANCELED, 
> >   FILL_OR_KILL, 
> >   IMMEDIATE_OR_CANCEL, 
> >   ON_THE_OPEN,
> >   ON_THE_CLOSE
> > });
> > 
> > const AccountStatus = Object.freeze({
> >   ACTIVE, 
> >   CLOSED, 
> >   CANCELED, 
> >   BLACKLISTED, 
> >   NONE
> > });
> > 
> > // Custom Addres data type class
> > class Address {
> >   [[zipCode]];
> >   [[address]];
> >   [[city]];
> >   [[state]];
> >   [[country]];
> > 
> >   constructor(zipCode, address, city, state, country) {
> >     this.#zipCode = zipCode;
> >     this.#address = address;
> >     this.#city = city;
> >     this.#state = state;
> >     this.#country = country;
> >   }
> > }
> > 
> > // Account is an abstract class
> > class Account {
> >   [[id]];
> >   [[password]];
> >   [[name]];
> >   [[status]];
> >   [[address]];
> >   [[email]];
> >   [[phone]];
> > 
> >   constructor(id, password, name, status, address, email, phone) {
> >         if (this.constructor == Account) {
> >             throw new Error("Abstract classes can't be instantiated.");
> >         }
> >         else {
> >             this.#id = id;
> >             this.#password = password;
> >             this.#name = name;
> >             this.#status = status;
> >             this.#address = address;
> >             this.#email = email;
> >             this.#phone = phone;
> >         }
> >   }
> >   resetPassword();
> > }
> > 
> > class Member extends Account {
> >   [[availableFundsForTrading]];
> >   [[dateOfMembership]];
> >   [[stockPositions]];
> >   [[activeOrders]];
> > 
> >   placeSellLimitOrder(stockId, quantity, limitPrice, enforcementType);
> >   placeBuyLimitOrder(stockId, quantity, limitPrice, enforcementType);
> >   callbackStockExchange(orderId, orderParts, status);
> > }
> > 
> > class Admin extends Account {
> >   blockMember();
> >   unblockMember();
> >   cancelMembership();
> > }
> > 
> > class Watchlist {
> >   [[name]];
> >   [[stocks]];
> > 
> >   constructor(name, stocks) {
> >     this.#name = name;
> >     this.#stocks = stocks;
> >   }
> >   getStocks();
> > }
> > 
> > class Stock {
> >   [[symbol]];
> >   [[price]];
> > }
> > 
> > class Search {
> >     searchSymbol(symbol);
> > }
> > 
> > class StockInventory extends Search {
> >     [[inventoryName]];
> >     [[lastUpdate]];
> > 
> >     constructor(inventoryName, lastUpdate){
> >         this.inventoryName = inventoryName;
> >         this.lastUpdate = lastUpdate;
> >     }
> >     searchSymbol(symbol);
> > }
> > 
> > class StockPosition {
> >   [[symbol]];
> >   [[quantity]];
> > 
> >   constructor(symbol, quantity) {
> >     this.#symbol = symbol;
> >     this.#quantity = quantity;
> >   }
> > }
> > 
> > class StockLot {
> >   [[iotNumber]];
> >   [[buyingOrder]];
> > 
> >   constructor(iotNumber, buyingOrder) {
> >     this.#iotNumber = iotNumber;
> >     this.#buyingOrder = buyingOrder;
> >   }
> >   getBuyingPrice();
> > }
> > class OrderPart {
> >   [[price]];
> >   [[quantity]];
> >   [[executedAt]];
> > 
> >   constructor(price, quantity, executedAt) {
> >     this.#price = price;
> >     this.#quantity = quantity;
> >     this.#executedAt = executedAt;
> >   }
> > }
> > 
> > // Order is an abstract class
> > class Order {
> >   [[orderNumber]];
> >   [[isBuyOrder]];
> >   [[status]];
> >   [[timeEnforcement]];
> >   [[creationTime]];
> >   [[parts]];
> > 
> >   constructor(orderNumber, isBuyOrder, status, timeEnforcement, creationTime, parts) {
> >     if (this.constructor == Account) {
> >       throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >       this.#orderNumber = orderNumber;
> >       this.#isBuyOrder = isBuyOrder;
> >       this.#status = status;
> >       this.#timeEnforcement = timeEnforcement;
> >       this.#creationTime = creationTime;
> >       this.#parts = parts;
> >     }
> >   }
> >   setStatus(status);
> >   saveInDatabase();
> >   addOrderParts(parts);
> > }
> > 
> > class LimitOrder extends Order {
> > }
> > 
> > class StopLimitOrder extends Order {
> > }
> > 
> > class StopLossOrder extends Order {
> > }
> > 
> > class MarketOrder extends Order {
> > }
> > 
> > // TransferMoney is an abstract class
> > class TransferMoney {
> >   [[id]]
> >   [[creationDate]];
> >   [[fromAccount]];
> >   [[toAccount]];
> > 
> >   constructor(id, creationDate, fromAccount, toAccount) {
> >     if (this.constructor == Account) {
> >         throw new Error("Abstract classes can't be instantiated.");
> >     }
> >     else {
> >         this.#id = id;
> >         this.#creationDate = creationDate;
> >         this.#fromAccount = fromAccount;
> >         this.#toAccount = toAccount;
> >     }
> >   }
> >   initiateTransaction();
> > }
> > 
> > class ElectronicBank extends TransferMoney {
> >   [[bankName]];
> > 
> >   constructor(bankName) {
> >     this.#bankName = bankName;
> >   }
> >   initiateTransaction();
> > }
> > 
> > class Wire extends TransferMoney {
> >   [[wire]];
> > 
> >   constructor(wire) {
> >     this.#wire = wire;
> >   }
> >   initiateTransaction();
> > }
> > 
> > class Check extends TransferMoney {
> >   [[checkNumber]];
> > 
> >   constructor(checkNumber) {
> >     this.#checkNumber = checkNumber;
> >   }
> > }
> > 
> > class DepositMoney {
> >   [[transactionId]];
> > 
> >   constructor(transactionId) {
> >     this.#transactionId = transactionId;
> >   }
> > }
> > 
> > class WithdrawMoney {
> >   [[transactionId]];
> > 
> >   constructor(transactionId) {
> >     this.#transactionId = transactionId;
> >   }
> > }
> > 
> > class StockExchange {
> > 
> >   constructor() {
> >     if (StockExchange._instance) {
> >       throw new Error("Singleton classes can't be instantiated more than once.")
> >     }
> >     // The StockExchange is a singleton class that ensures it will have only one active instance at a time
> >     StockExchange._instance = this;
> >     }
> >     // Created a static method to access the singleton instance of StockExchange
> >     static getInstance() {
> >         if(!StockExchange._instance){
> >             return new StockExchange();
> >         }
> >         return StockExchange._instance;
> >     }
> >   
> >   placeOrder(order);
> > }
> > ```