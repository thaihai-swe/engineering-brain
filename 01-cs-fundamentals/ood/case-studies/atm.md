---
---
# atm
> [!note]+ Definition
> An ATM enables bank customers to conduct financial transactions remotely, eliminating the need for a teller or bank branch.
> 
> - **Key Functions**:
>     - Supports **deposits, withdrawals, balance inquiries, and account transfers**.
>     - Located in **convenient public places** like banks, grocery stores, and airports.
>     - Requires a **bank card** and **personal identification number (PIN)** for access.
>     - Users follow **onDentons on-screen prompts** to complete transactions.
> 
> ATMs provide convenient, self-service banking in various public locations.

> [!note]+ Expectation
> - What are the components of an ATM?
> - Is the ATM necessarily placed inside a room?
> - What is the withdrawal limit of an ATM?
> - Can we check our account balance using an ATM?
> - Can we set a PIN using an ATM?
> - What happens when the amount entered by the user for withdrawal is greater than the user's account balance?
> - What happens when the amount entered by the user for withdrawal is greater than the ATM's cash limit?
> - What happens when the amount entered by the user exceeds the total cash present in the ATM?
> - Can the ATM be used for online transactions?
> 
> > [!note]+ Design approach
> > - Identify and design the smallest components first—the screen, keypad, cash dispenser, printer, and card reader.
> > - Use these small components to design bigger ATM components—the state, machine, and room.
> > - Repeat the steps above until we design the whole ATM system.

> [!note]+ Design pattern
> Facade Pattern: This pattern can simplify the interface of the complex subsystems in an ATM, such as authentication, transaction processing, and cash dispensing. It hides the complexities of these subsystems and provides a unified interface for the ATM users.
> State Pattern: An ATM goes through different states during its operation, like idle, card inserted, pin entered, transaction processing. The State pattern can represent these states and manage transitions between them in a clean and organized way.
> Strategy Pattern: This pattern can define different algorithms for operations like cash withdrawal, balance inquiry, and fund transfer. Each operation can have multiple strategies, and the ATM can dynamically switch between them based on user input or system conditions.The State design pattern: This pattern enables the ATM to alter its behavior based on the internal changes in the machine. This way, an ATM can transition from one state to another, like switching from an idle state to displaying an account balance or money withdrawal state, and as soon as all the operations have been performed, it can switch back to the initial idle state.
> Observer Pattern: This pattern can be used to notify various components of the ATM system about state changes. For example, when a user completes a transaction, different components such as the transaction history module, receipt printer, and balance display can be notified to update their respective states.
> Command Pattern: This pattern can encapsulate requests as objects, allowing for parameterization of clients with different requests, queuing of requests, and logging of the operations. This can be useful for handling user input and executing corresponding actions in a flexible and extensible manner.
> Decorator Pattern: This pattern can add additional functionalities to the core ATM operations. For instance, different security layers or logging functionalities can be added dynamically to enhance the base functionality of the ATM system without modifying the existing code.
> Singleton Pattern: This pattern can be used for components that should have a single instance throughout the application, such as the card reader or the cash dispenser. This ensures that there is only one point of access and control for these critical components.
> Chain of Responsibility Pattern: This pattern can create a chain of processing objects, each responsible for handling a specific type of request. In an ATM system, this can be useful for handling different types of user requests (e.g., cash withdrawal, balance inquiry). Each processing object in the chain can either handle the request or pass it to the next object in the chain. This pattern allows for the decoupling of senders and receivers and provides flexibility in handling various types of requests.
> 
> The Composite design pattern can be used to combine different components of the ATM along with their functionalities.
> The Builder design pattern allows the same processes for a complex object to have different representations. In the ATM system, it can help separate different kinds of transactions like withdrawals, deposits, etc.

> [!note]+ Requirements
> **R1**:  Each user has a single account at the bank that they can access by inserting their card into the ATM.
> 
> **R2**: The main components of the ATM system that facilitate interactions between the user and the machine are listed below:
> 
> - **Card reader:** To read the user's ATM card
> - **Keypad:** To enter information such as the user's PIN
> - **Screen:** To display messages to the user, such as prompts or error messages
> - **Cash dispenser:** To dispense cash to the user
> - **Printer:** To print receipts for the user
> - **Network infrastructure:** To connect with the bank's computer system in order to access account information and complete transactions
> 
> **R3: **The ATM system must authenticate the user based on the PIN they enter to ensure that only authorized users can access their accounts.
> 
> **R4**: All transactions are possible after the successful authentication of the ATM card.
> 
> **R5**: The user can have two types of accounts—current and savings—and can perform the following operations on the ATM:
> 
> - Balance inquiry
> - Cash withdrawal
> - Funds/money transfer
> 
> **R6**: At the end of a transaction, the user has the option to start another transaction or end their session.
> 
> Valid Amount: If the amount entered by the user has a modulus equal to zero with any of the specified bills that the ATM can withdraw, then the amount is considered valid for the transaction. If the amount is invalid, then the transaction will not be processed.
> 
> ![](images/atm-01.png)

> [!note]+ Use cases
> **Cardholder: **This is the primary actor of the ATM who inserts or removes the ATM card, performs or cancels the transaction,  and changes the PIN.
> 
> **Card issuer:** This actor verifies the cardholder's identity, checks for sufficient funds, checks the cardholder's account transaction limit, and blocks/unblocks the cardholder's account.
> 
> **System:** This actor checks for sufficient funds in the ATM, checks the ATM’s transaction limit, and verifies the cardholder's identity. This actor also returns the card and dispenses the amount and receipts.
> 
> **Operator:** The operator is responsible for starting and shutting down the system. It can refill printer receipts and cash dispensers.
> 
> > [!note]+ Use case
> > ### Cardholder
> > 
> > - **Insert card:** To insert an ATM card into ATM
> > - **Transaction:** To perform an operation—balance inquiry, deposit, fund transfer, or cash withdrawal
> > - **Change pin:** To change the PIN of the ATM card
> > - **Cancel transaction: **To cancel a transaction
> > 
> > ### Card issuer
> > 
> > - **Verifying the cardholder's identity: **To validate the card and cardholder's bank account details
> > - **Check sufficient funds in account:** To check if the cardholder's bank account has more or equal funds than the fund being withdrawn or transferred
> > - **Check account transaction limits: **To check if the transaction limits of the cardholder's bank account are
> > more or equal to the funds being withdrawn or transferred
> > - **Block/Unblock account: **To block or unblock the cardholder's bank account
> > 
> > ### System
> > 
> > - **Verifying the cardholder's identity: **To validate the card and cardholder's bank account details
> > - **Check sufficient funds in ATM: **To check if the ATM has more or equal funds than the fund being withdrawn or transferred
> > - **Check ATM withdrawal limits: **To check if the transaction limits of the ATM are more or equal to the funds being withdrawn or transferred
> > - **Return card: **To return the card after completing or canceling the transaction
> > - **Dispense money:** To dispense cash in case of cash withdrawal from an ATM
> > - **Dispense receipt:** To dispense cash after completing the transaction
> > 
> > ### Operator
> > 
> > - **System startup/shutdown:** To start and shutdown the ATM session
> > - **Refill printer receipts:** To refill the paper in the printer
> > - **Refill cash dispenser:** To refill the cash in the dispenser
> 
> > [!note]+ Relationship
> > The “Transaction” use case has a generalization relationship with the “Balance Inquiry,” “Deposit,” “Transfer,” and “Cash withdrawal,” because a cardholder can use any of these options to perform a transaction.
> > 
> > The “Transaction” use case has an extend relationship with the “Dispense receipt” use case because we have the option to get a receipt in the case of transactions.
> > 
> > > [!note]+ Include
> > > - When the cardholder inserts the card into the ATM, both the bank and card issuer verify the card and the cardholder's account. Therefore, the “Insert card” use case has an include relationship with the “Verifying the cardholder's identity” use case.- 
> > > - When the cardholder performs a fund transfer from an ATM, the card issuer verifies two things—if the cardholder's bank account has sufficient funds and if the amount being transferred is within its account's transaction limits. Therefore, the “Transfer” use case has an include relationship with both “Check sufficient funds in account” and “Check account transaction limits.”
> > > - When the cardholder withdraws cash from an ATM, the card issuer verifies two things—if the cardholder's bank account has sufficient funds and if the amount being withdrawn is within its account's transaction limits. The bank also verifies two things—if the ATM has sufficient funds and if the amount being withdrawn is within ATM's withdrawal limits. Therefore, the “Cash withdrawal” use case has an include relationship with “Check sufficient funds in the account,” “Check account transaction limits,” “Check sufficient funds in ATM,” and “Check ATM withdrawal limits.”
> > > - The last cash withdrawal process is the system depositing the money. Therefore, the “Cash Withdrawal” use case has an include relationship with the “Dispense money’ use case.
> > > - When a transaction is performed or canceled, the ATM card is ejected by the ATM. Therefore, both the “Transaction” use case and the “Cancel Transaction” use case have an include relationship with the “Return card” use case.
> 
> > [!note]+ Diagram
> > ![](images/atm-02.png)

> [!note]+ Class diagram
> ![](images/atm-03.png)
> 
> ![](images/atm-04.png)

> [!note]+ Sequence diagram
> > [!note]+ Balance inquiry
> > ```mermaid
> > sequenceDiagram
> >     participant C as Cardholder
> >     participant A as ATM
> >     participant I as CardIssuer
> >     participant P as Printer
> > 
> >     C->>A: insert ATM card
> >     A->>C: ask for PIN code
> >     C->>A: enterPin()
> >     A->>I: verifyPin()
> >     alt PIN verified
> >         I-->>A: verification successful
> >         A->>C: displayMainMenu()
> >         C->>A: balanceInquiry()
> >         A->>I: getAccountBalance()
> >         I-->>A: return balance
> >         A->>C: display balance
> >         A->>C: ask for receipt
> >         alt accepted
> >             C->>A: accept
> >             A->>P: requestReceipt()
> >             P-->>A: print receipt
> >         else rejected
> >             C->>A: reject
> >         end
> >     else PIN not verified
> >         I-->>A: verification unsuccessful
> >         A->>C: error message
> >         A->>C: ATM card ejected
> >     end
> > ```

> [!note]+ Activity diagram
> > [!note]+ The cardholder performs ATM transactions
> > **Initial state: **The cardholder inserts an ATM card.
> > 
> > **Final state: **There are two final states in this activity diagram as shown below:
> > 
> > - The cardholder gets an error message for the wrong ATM PIN.
> > - The cardholder performs a transaction successfully.
> > 
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Cardholder insert ATM card]
> >     B --> C[Cardholder enter ATM pin code]
> >     C --> D{Is pin code valid?}
> >     D -->|Yes| E[Display transaction options]
> >     D -->|No| F[Retry?]
> >     F -->|Yes| C
> >     F -->|No| A
> >     E --> G[Deposit - Withdraw - Balance Inquiry - Transfer - Cancel]
> >     G --> H[Cardholder selects transaction option]
> >     H --> I{Is it a valid transaction?}
> >     I -->|Yes| J[ATM performs transaction]
> >     I -->|No| K[Retry?]
> >     K -->|Yes| H
> >     K -->|No| A
> >     J --> L[ATM removes ATM card]
> >     L --> M[End]
> > ```
> 
> > [!note]+ The cardholder performs an ATM cash withdrawal
> > ```mermaid
> > flowchart TD
> >     A[Start] --> B[Cardholder insert ATM card]
> >     B --> C[Cardholder enter ATM pin code]
> >     C --> D{Is pin code valid?}
> >     D -->|Yes| E[Display transaction options]
> >     D -->|No| F[Retry?]
> >     F -->|Yes| C
> >     F -->|No| A
> >     E --> G[Cardholder select cash withdraw]
> >     G --> H[Display withdraw options]
> >     H --> I[$10 - $50 - $100 - Custom - Cancel]
> >     I --> J[Cardholder enters amount]
> >     I -->|Cancel| K[ATM eject ATM card]
> >     J --> L{Amount > account balance?}
> >     L -->|Yes| M[Retry?]
> >     M -->|Yes| H
> >     M -->|No| K
> >     L -->|No| N[ATM dispense money]
> >     N --> K
> >     K --> O[End]
> > ```

> [!note]+ Code
> > [!note]+ JS
> 
> 
> > [!note]+ c#
> > ```c#
> > // Enumerations
> > enum ATMStatus {
> >   Idle,
> >   HasCard,
> >   SelestionOption,
> >   Withdraw,
> >   TransferMoney,
> >   BalanceInquiry
> > }
> > class User {
> >   private ATMCard card;
> >   private BankAccount account;
> > }
> > 
> > class ATMCard {
> >   private String cardNumber;
> >   private String customerName;
> >   private Date cardExpiryDate;
> >   private int pin;
> > }
> > class Bank {
> >   private String name;
> >   private String bankCode;
> > 
> >   public String getBankCode();
> >   public bool addATM();
> > }
> > 
> > class BankAccount {
> >   private int accountNumber;
> >   private double totalBalance;
> >   private double availableBalance;
> > 
> >   public double getAvailableBalance();
> > }
> > 
> > public class SavingAccount : BankAccount {
> >   public double withdrawLimit();
> > }
> > 
> > public class CurrentAccount : BankAccount {
> >   public double withdrawLimit();
> > }
> > class CardReader {
> >   public bool readCard();
> > }
> > 
> > class CashDispenser {
> >   public bool dispenseCash();
> > }
> > 
> > class Keypad {
> >   public String getInput();
> > }
> > 
> > class Screen {
> >   public void showMessage();
> > }
> > 
> > class Printer {
> >   public void printReceipt();
> > }
> > class CardReader {
> >   public bool readCard();
> > }
> > 
> > class CashDispenser {
> >   public bool dispenseCash();
> > }
> > 
> > class Keypad {
> >   public String getInput();
> > }
> > 
> > class Screen {
> >   public void showMessage();
> > }
> > 
> > class Printer {
> >   public void printReceipt();
> > }
> > public abstract class ATMState
> > {
> >     public abstract void InsertCard(ATM atm, ATMCard card);
> > 
> >     public abstract void AuthenticatePin(ATM atm, ATMCard card, int pin);
> > 
> >     public abstract void SelectOperation(ATM atm, ATMCard card, TransactionType tType);
> > 
> >     public abstract void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount);
> > 
> >     public abstract void DisplayBalance(ATM atm, ATMCard card);
> > 
> >     public abstract void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount);
> > 
> >     public abstract void ReturnCard();
> > 
> >     public abstract void Exit(ATM atm);
> > }
> > 
> > public class IdleState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > 
> > public class HasCardState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > 
> > public class SelectOperationState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > 
> > public class CheckBalanceState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > 
> > public class CashWithdrawalState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > 
> > public class TransferMoneyState : ATMState
> > {
> >     public override void InsertCard(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void AuthenticatePin(ATM atm, ATMCard card, int pin)
> >     {
> >         // definition
> >     }
> > 
> >     public override void SelectOperation(ATM atm, ATMCard card, TransactionType tType)
> >     {
> >         // definition
> >     }
> > 
> >     public override void CashWithdrawal(ATM atm, ATMCard card, int withdrawAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void DisplayBalance(ATM atm, ATMCard card)
> >     {
> >         // definition
> >     }
> > 
> >     public override void TransferMoney(ATM atm, ATMCard card, int accountNumber, int transferAmount)
> >     {
> >         // definition
> >     }
> > 
> >     public override void ReturnCard()
> >     {
> >         // definition
> >     }
> > 
> >     public override void Exit(ATM atm)
> >     {
> >         // definition
> >     }
> > }
> > class ATM {
> >   private static ATM atmObject = new ATM(); //Singleton
> >   private ATMState currentATMState;
> >   private int atmBalance;
> >   private int noOfHundredDollarBills;
> >   private int noOfFiftyDollarBills;
> >   private int noOfTenDollarBills;
> > 
> >   public void displayCurrentState();
> >   public void initializeATM(int atmBalance, int noOfHundredDollarBills, int noOfFiftyDollarBills, int noOfTenDollarBills);
> > }
> > 
> > class ATMRoom {
> >   private ATM atm;
> >   private User user;
> > }
> > ```
> 