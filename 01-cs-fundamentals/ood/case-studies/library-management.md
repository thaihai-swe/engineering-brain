---
---
# library-management
> [!note]+ Expectation
> > [!note]+ Searching
> > - Would the user be able to search for a book using attributes other than the book name?
> > - How will the user be able to search for a book by its author name, publication date, etc.?
> > - How will the user search a specific category of books like magazines, journals, newspapers, etc.?
> 
> > [!note]+ Book reservation
> > - What is the mechanism of book reservation?
> > - Can a member reserve a book again if it is already reserved?
> > - How does the status of the book change when a member returns a book?
> 
> > [!note]+ Book Renewal
> > What is the mechanism of book renewal if a member wants to hold a book for a longer period of time?
> 
> > [!note]+ Fine management
> > How is the calculation and deduction of fines handled if the book is returned late?

> [!note]+ Requirements
> **R1:**The system should be able to store the information about books and members of the library. Moreover, the complete log of the book borrowing process should also be stored.
> 
> **R2:** Every book is supposed to have a unique identification number and other details including a rack number to help locate the book physically.
> 
> **R3:** Every book should have an associated ISBN, title, author name, subject, and publication date.
> 
> **R4:** There can be multiple copies of the book. Each copy will be recognized as a book item.
> 
> **R5:** There can be two types of users, i.e., the librarian and the members.
> 
> **R6:** Every user must have a library card with a unique card number.
> 
> **R7:** One member can issue a maximum of 10 books at a time.
> 
> **R8:** The member can issue a book for a maximum of 15 days.
> 
> **R9:** Each book item can only be reserved by a single member.
> 
> **R10:** The system should be able to keep a record of who issued or reserved a particular book and on which date.
> 
> **R11:** The system should allow the user to renew the reserved book.
> 
> **R12:** The system should send a notification if the book is not returned within the due date.
> 
> **R13:** If the book is currently not available, then the member should be able to reserve it for whenever it is available.
> 
> **R14:** The system should allow the user to search a book by its title, author name, subject, or publication date.

> [!note]+ Use case diagram
> > [!note]+ Actor
> > - **Member: **This actor is the client of the library. It can search, reserve, renew, or return a book and modify its library membership.
> > - **Librarian: ** It acts as an admin in a library management system. It can add or remove a book as well as modify the status of members or books. It can also issue and return books.
> > - **System:** It can send alerts related to reservations and late returns of books.
> 
> > [!note]+ Use case
> > > [!note]+ Librarian
> > > - **Add book: **To add a new book to the library
> > > - **Remove book: **To remove an existing book from the library
> > > - **Edit book: **To modify a book
> > > - **Register new account: **To register a new library member
> > > - **Cancel membership: **To cancel the library membership of a member
> > > - **Register/Update account: **To create or update an account
> > > - **Login/Logout: **To log in or log out account
> > > - **Issue book:** To issue a book to a member
> > > - **Remove reservation:** To remove reservation of books
> > > - **Renew book:** To renew the issuance of the book
> > > - **Reserve book: **To reserve a book that is currently not available
> > > - **View account: **To view the account and access all account details
> > 
> > > [!note]+ Member
> > > - **Search catalog: **To search for a book in the library
> > > - **Cancel membership: **To cancel the library membership of a member
> > > - **Register/Update account: **To create or update an account
> > > - **Login/Logout: **To log in or log out of the account
> > > - **Checkout book: **To complete the issue book process
> > > - **Remove reservation:** To remove the reservation of books
> > > - **Renew book:** To renew the issuance of the book
> > > - **Reserve book: **To reserve a book that is currently not available
> > > - **View account: **To view the account and access all account details
> > > - **Return book: **To return a book to the library
> > 
> > > [!note]+ System
> > > - **Overdue notification:** To send an alert if the book is not returned on time
> > > - **Reservation available notification:** To send an alert when the book is available for reservation
> > > - **Reservation canceled notification: **To send an alert when a book reservation is canceled
> > 
> > ![](images/library-management-01.png)

> [!note]+ Class diagram
> > [!note]+ Book and Book item
> > The `Book `class represents the conceptual essence of a book. This includes  metadata or descriptive information about a book that isn’t specific to any single physical copy. It serves as a blueprint that captures the  shared attributes of all instances or copies of the book, whether they exist in the world or within the library’s collection.
> > 
> > The `BookItem` class, in contrast, represents a specific physical or digital instance of a `Book` in the library’s collection. Rather than extending the `Book`, it has a composition relationship with it, meaning each `BookItem` is tightly associated with a `Book`. If a `Book` is deleted, all corresponding `BookItem` instances must also be deleted. The `BookItem`class handles the properties and behaviors associated with individual copies that patrons can borrow, reserve, or reference within the library. Each `BookItem` has unique attributes to manage and track its status within the library system. The UML representation of `Book` and `BookItem` is shown in the class diagram below:
> > 
> > ![](images/library-management-02.png)
> > 
> > ![](data:image/svg+xml,%3csvg%20xmlns=%27http://www.w3.org/2000/svg%27%20version=%271.1%27%20width=%27398%27%20height=%27211%27/%3e)
> > 
> 
> > [!note]+ Rack
> > We have seen a complex object `Rack` that was defined in the `BookItem` class. Now, we are going to create a `Rack`class. This class is used to identify the physical location of any book item in the library. Every rack has a specific rack number assigned to it and a location identifier to represent the exact location of the book item in the library.
> > 
> > Rack:  Number, localtion
> 
> > [!note]+ User, librarian, and library member
> > `User` is an abstract class that represents the system users of LMS. There can be two types of users: librarians and library members.
> > 
> > The `Librarian` class is a derived class of the `User` class. This class is responsible for adding a new book item and blocking or unblocking any library member.
> > 
> > Similar to the `Librarian` class, the `Member` class also extends the `User` class. The variable `totalBooksCheckedout` is used to store the number of books a certain member has already  checked out. A member can reserve a book, return a book, or renew an  already reserved book.
> > 
> > ![](images/library-management-03.png)
> 
> > [!note]+ Library card
> > To manage each user’s library card information, we have a `LibraryCard` class. Each library card has an identification number, issue date, and information on whether or not it is active. 
> > 
> > ![](images/library-management-04.png)
> 
> > [!note]+ Book reservation
> > ![](images/library-management-05.png)
> 
> > [!note]+ Book lending
> > Manages the process of checking out the book items.
> > 
> > ![](images/library-management-06.png)
> 
> > [!note]+ Notification
> > ![](images/library-management-07.png)
> 
> > [!note]+ Search and catalog
> > ![](images/library-management-08.png)
> 
> > [!note]+ Library
> 
> 
> > [!note]+ Book Format
> > ![](images/library-management-09.png)
> 
> > [!note]+ Relationship
> > > [!note]+ Composition
> > > ![](images/library-management-10.png)
> > 
> > > [!note]+ Aggregation
> > > ![](images/library-management-11.png)
> > 
> > > [!note]+ 2-way association
> > > ![](images/library-management-12.png)
> > 
> > > [!note]+ 1-way association
> > > ![](images/library-management-13.png)
> 
> > [!note]+ Addition requirements
> > > [!note]+ Barcode Reader
> > > Each member should have a unique barcode on their library card and each book should also have a distinct barcode associated with it, and the system should be able to scan the barcode of every book and member.
> > > 
> > > ![](images/library-management-14.png)
> > 
> > > [!note]+ Fine Transaction
> > > Since there is a fine for not returning the book within the time, there should exist some mechanism to pay the fine. There are three ways to pay the fine: check transaction, cash transaction and credit card transaction.
> > > 
> > > ![](images/library-management-15.png)
> 
> > [!note]+ Diagram
> > ![](images/library-management-16.png)

> [!note]+ Design pattern
> We can apply the `**Factory**` design pattern to create objects in a controlled and consistent way. For instance, we can introduce a `BookFactory` class to create `Book` objects, ensuring that all instances are created in a uniform manner.
> 
> The `Observer` design pattern can be used to notify library members about changes in book availability. For instance, if a member searches for a book that is currently unavailable, the system can notify the member (via an observer interface) when the book becomes available for reservation.

> [!note]+ Sequence diagram
> ![](images/library-management-17.png)
> 
> ![](images/library-management-18.png)

> [!note]+ Activity diagram
> > [!note]+ Checkout book
> > **Initial state: **The member selects a book and initiates checkout.
> > 
> > **Final state: **There are two final states present in this activity diagram, shown below:
> > 
> > - The member completes the checkout process successfully, and the book will be allocated to the member.
> > - An error occurred during the checkout process due to book unavailability or issue book limit exceeds.
> > 
> > ![](images/library-management-19.png)
> 
> > [!note]+ Return book
> > **Initial state: **The member returns a book back to the library.
> > 
> > **Final state: **There are two final states present in this activity diagram, shown below:
> > 
> > - The member completes the return process and pays a fine, if any.
> > - The system allocates a book to someone who reserved that book.
> > 
> > ![](images/library-management-20.png)
> 
> > [!note]+ Renew book
> > ![](images/library-management-21.png)
> 

> [!note]+ Code
> > [!note]+ Enum
> > ```javascript
> > // definition of enumerations used in library management system
> > enum BookFormat {
> >     HARDCOVER,
> >     PAPERBACK,
> >     AUDIOBOOK,
> >     EBOOK,
> >     NEWSPAPER,
> >     MAGAZINE,
> >     JOURNAL
> > }
> >   
> > enum BookStatus {
> >     AVAILABLE,
> >     RESERVED,
> >     LOANED,
> >     LOST
> > }
> > 
> > enum ReservationStatus {
> >     WAITING,
> >     PENDING,
> >     CANCELED,
> >     NONE
> > }
> > 
> > enum AccountStatus {
> >     ACTIVE,
> >     CLOSED,
> >     CANCELED,
> >     BLACKLISTED,
> >     NONE
> > }
> > ```
> 
> > [!note]+ User
> > ```c#
> > // User is an abstract class
> > public abstract class User {
> >     private String id;
> >     private String password;
> >     private AccountStatus status;
> >     private Person person;
> >     private LibraryCard card;
> > 
> >     public abstract boolean ResetPassword();
> > }
> > 
> > class Librarian : User {
> >     public bool AddBookItem(BookItem bookItem);
> >     public bool BlockMember(Member member);
> >     public bool UnBlockMember(Member member);
> >     public override bool ResetPassword();
> > }
> > 
> > class Member : User {
> >     private DateTime dateOfMembership;
> >     private int totalBooksCheckedOut;
> > 
> >     public bool ReserveBookItem(BookItem bookItem);
> >     private void IncrementTotalBooksCheckedout();
> >     public bool CheckoutBookItem(BookItem bookItem); 
> >     private void CheckForFine(String bookItemBarcode);
> >     public void ReturnBookItem(BookItem bookItem);
> >     public bool RenewBookItem(BookItem bookItem);
> >     public override boolean ResetPassword();
> > }
> > ```
> 
> > [!note]+ Reservation, Lending
> > ```c#
> > class BookReservation {
> >     private DateTime creationDate;
> >     private ReservationStatus status;
> >     private String memberId;
> >     private String ItemId;
> > 
> >     public static BookReservation FetchReservationDetails(String bookItemId);
> > }
> > 
> > class BookLending {
> >     private String ItemId;
> >     private DateTime creationDate;
> >     private DateTime dueDate;
> >     private DateTime returnDate;
> >     private String memberId;
> >     private BookReservation bookReservation;
> >     private User user;
> > 
> >     public static bool LendBook(String bookItemId, String memberId);
> >     public static BookLending FetchLendingDetails(String bookItemId);
> > }
> > 
> > class Fine {
> >     private DateTime creationDate;
> >     private double bookItemBarcode;
> >     private String memberId;
> > 
> >     public static void CollectFine(String memberId, long days);
> > }
> > ```
> 
> > [!note]+ Book, rack
> > ```c#
> > // User is an abstract class
> > public abstract class Book {
> >     private String isbn;
> >     private String title;
> >     private String subject;
> >     private String publisher;
> >     private String language;
> >     private int numberOfPages;
> >     private BookFormat bookFormat;
> >     private List<Author> authors;
> > }
> > 
> > public class BookItem
> > {
> >     private string id;
> >     private bool isReferenceOnly;
> >     private DateTime borrowed;
> >     private DateTime dueDate;
> >     private double price;
> >     private BookStatus status;
> >     private DateTime dateOfPurchase;
> >     private DateTime publicationDate;
> >     private Rack placedAt;
> >     private Book book;  // Aggregation: BookItem has a reference to a Book
> > 
> >     // Constructors, getters, and other existing methods...
> > 
> >     public bool Checkout(string memberId)
> >     {
> >         // Implementation for checkout logic
> >         // Update the status, set due date, etc.
> >         // Return true if checkout is successful, false otherwise
> >         return true;  // Placeholder, replace with actual logic
> >     }
> > 
> >     public void SetPlacedAt(Rack rack)
> >     {
> >         this.placedAt = rack;
> >         // Additional logic if needed
> >     }
> > 
> >     public void SetAddedBy(Librarian librarian)
> >     {
> >         // Implementation for setting the librarian who added the book item
> >         // This might involve updating logs or other data related to the librarian
> >         // No return value as it's a setter method
> >     }
> > 
> >     // Other methods...
> > 
> >     public Book GetBook()
> >     {
> >         return book;
> >     }
> > }
> > 
> > class Rack {
> >     private int number;
> >     private String locationIdentifier;
> >     private List<BookItem> bookItems;
> >     public void addBookItem(BookItem bookItem) {
> >         // definition
> >     }
> > }
> > ```
> 
> > [!note]+ Notification
> > ```c#
> > // User is an abstract class
> > abstract class Notification {
> >     Private String notificationId;
> >     Private DateTime creationDate;
> >     Private String content;
> >     private BookLending bookLending;
> >     private BookReservation bookReservation;
> > 
> >     public abstract bool SendNotification();
> > }
> > 
> > class PostalNotification : Notification {
> >     private Address address;
> > 
> >     public override bool sendNotification(){
> >         // definition
> >     }
> > }
> > 
> > class EmailNotification : Notification {
> >     private String email;
> > 
> >     public override bool sendNotification(){
> >         // definition
> >     }
> > }
> > ```
> 
> > [!note]+ Search and catalog
> > ```c#
> > public interface ISearch {
> >     // Interface method (does not have a body)
> >     public List<Book> SearchByTitle(String title);
> >     public List<Book> SearchByAuthor(String author);
> >     public List<Book> SearchBySubject(String subject);
> >     public List<Book> SearchByPublicationDate(DateTime date);
> > }
> > 
> > public class Catalog : ISearch {
> >     private HashMap<String, List<Book>> bookTitles;
> >     private HashMap<String, List<Book>> bookAuthors;
> >     private HashMap<String, List<Book>> bookSubjects;
> >     private HashMap<String, List<Book>> bookPublicationDates;
> > 
> >     public List<Book> SearchByTitle(String title) {
> >         // definition
> >     }
> >     public List<Book> SearchByAuthor(String author) {
> >         // definition
> >     }
> >     public List<Book> SearchBySubject(String subject) {
> >         // definition
> >     }
> >     public List<Book> SearchByPublicationDate(DateTime date) {
> >         // definition
> >     }
> > }
> > ```