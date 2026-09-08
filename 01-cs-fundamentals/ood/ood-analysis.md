---
---
# ood-analysis

Observer system ⇒ Determine object ⇒ Establish the  relationship between objects ⇒ Model and build design

> [!note]+ OOA
> Object-oriented analysis is a method used to identify system requirements. This method creates a model by defining the roles of the objects in the system. It also defines the tasks for which the system is responsible. The analysis step excludes any implementation details. Instead, we focus on identifying different use cases. 
> 
> At the OOA phase, the goal is to understand what the system should do, identify the objects involved, and understand how these objects interact. The focus is on **requirements gathering** and **system modeling** without considering how to implement them.
> 
> 1. **Identify Objects**: In OOA, you identify the entities or objects involved in the system. For an online library system, some key objects might be:
>     - **Book**: Represents a book in the library.
>     - **User**: Represents a user (could be a library member).
>     - **Library**: Represents the library system itself.
>     - **Loan**: Represents a transaction where a user borrows a book.
> 2. **Identify Use Cases**: The system's behavior is captured in use cases that represent how users interact with the system. Some use cases might include:
>     - **Search for a book**: A user wants to search the library for a book by title, author, or genre.
>     - **Borrow a book**: A user borrows a book from the library.
>     - **Return a book**: A user returns a borrowed book.
> 3. **Define Responsibilities**: Each object has responsibilities in the system, but without worrying about implementation details.
>     - The **Book** object could be responsible for holding attributes like title, author, ISBN, and availability status.
>     - The **User** object could have responsibilities like keeping track of borrowed books and user details.
>     - The **Library** object might be responsible for managing the collection of books and tracking all active loans.
> 4. **Modeling Relationships**: OOA focuses on how the objects interact with each other. Relationships could include:
>     - A **User** can have multiple **Loans** (one-to-many relationship).
>     - A **Loan** is linked to one **Book** and one **User** (many-to-one relationships).
>     - A **Library** holds multiple **Books** (one-to-many relationship).
> 
> At this stage, the focus is on **what** the system must do, **who** the main objects are, and **what** their responsibilities are.

> [!note]+ OOD
> Object-oriented design is the phase where the implementation of the defined requirements and the models created during the analysis phase begins. In this step, the models are further refined by adding additional constraints and making decisions such as adding new elements to the given initial structure. At this stage, the designer also goes into the inner details of the defined models and elaborates if any object-oriented principle is required. These models are usually built using Unified Modeling Language (UML) diagrams such as class or sequence diagrams which will be explained in detail in this chapter.
> 
> Once the analysis phase is complete, the OOD phase focuses on how to **implement** the system, including how objects will interact and the specific details of their structures. The analysis model is refined to create a blueprint for implementation.
> 
> 1. **Refining Objects**: Based on the analysis, we now define the **internal details** and **behavior** of each object. For example:
>     - **Book**: We now define the methods and attributes. A **Book** object might have attributes such as `title`, `author`, `ISBN`, and `isAvailable` (boolean). Methods could include `borrowBook()`, `returnBook()`, and `reserveBook()`.
>     - **User**: We might define methods such as `borrowBook()`, `returnBook()`, and `getUserDetails()`.
>     - **Library**: The **Library** object could have methods like `addBook()`, `removeBook()`, and `findBookByTitle()`.
> 2. **Class Diagram**: The OOD phase often uses UML diagrams to represent the design. For example, a **Class Diagram** might represent the classes (`Book`, `User`, `Library`, `Loan`) and their relationships (e.g., inheritance, associations, or dependencies).
>     For example, the **Loan** class might have associations to both the **User** and the **Book** classes, showing that each loan involves one user and one book.
> ```plain text
> plaintext
> Copy code
> +---------+        +--------+        +-------+
> |  Book   |<------>|  Loan  |<------>| User  |
> +---------+        +--------+        +-------+
> | -title  |        | -dueDate|        | -name |
> | -author |        | -status |        | -email|
> +---------+        +--------+        +-------+
> 
> 
> ```
> 3. **Sequence Diagram**: A **Sequence Diagram** could be used to represent how the objects interact over time. For example, when a user borrows a book:
>     - The user calls the `borrowBook()` method on the **Library** object.
>     - The **Library** checks if the book is available.
>     - If the book is available, the **Library** creates a **Loan** object linking the **Book** and **User**, and updates the status of the **Book** object.
> 4. **Implementing Constraints**: The designer also defines any constraints and specific rules. For example:
>     - A book can only be borrowed if it is not already borrowed.
>     - A user can borrow only up to 5 books at a time.
>     These constraints are added to the **Loan** class methods, or the **Book** and **User** classes' attributes, as appropriate.
> 5. **Refining Methods**: Methods are defined in greater detail. For example, the `borrowBook()` method in the **Book** class might check if `isAvailable` is `true` before allowing the user to borrow the book, and then set `isAvailable` to `false` after the loan is created.

> [!note]+ OOAD Advantages
> - It’s extremely easy to understand, which helps in creating models of complex problems.
> - Concepts such as inheritance help make the data reusable and scalable.
> - It’s easily maintainable, which helps identify the issues in the early processes and saves time.
> 

> [!note]+ Compare OOA OOD
> - **Object-Oriented Analysis** is about **understanding the problem** and **modeling the system** at a high level (e.g., identifying objects like `User`, `Book`, `Loan` and their basic relationships).
> - **Object-Oriented Design** is about **defining the solution**, specifying **how** the system will work by refining objects, creating class diagrams, and detailing method implementations.
> - OOA helps us understand **what** the system needs to do, while OOD helps us figure out **how** we will implement those requirements using object-oriented principles.

> [!note]+ Use case diagram
> **Use case diagram** describes the specification of users and their possible interactions with the system. These possible interactions are called **use cases.**
> 
> > [!note]+ Components:
> > - **Actor:** Users are called actors. They interact with the system. They could be humans, machines/hardware, or other external systems. There are two types of actors:
> >     - **Primary actors: **These are the humans or external systems that interact with that system and are responsible for initiating the use case. They are placed on the left side in a use case diagram. Primary actors are also called **active actors**.
> >     - **Secondary actors: **These are the ones that are used by the system to assist the primary actors in a use case. They cannot interact with the system on their own. They need primary actors to initiate a use case. Secondary actors are also called **passive actors**, and they are placed on the right side in a use case diagram.
> > - **Use case:** This is a single function performed on a system by an actor. It is represented by an oval shape.
> > - **Package:** This is a group of different elements. These groups are represented inside a folder icon.
> > 
> 
> > [!note]+ Relationships
> > 1. **Association:** This shows the relationship between and among actor(s) and use case(s). It represents how an actor can perform certain functions. It is denoted by a solid line without arrows. All the actors in a use case diagram must have at least one association with any use case. More than one actor can be associated with the same use case, and a single actor can be associated with more than one use case.
> >     - **Definition**: A connection between an actor and a use case, showing that the actor participates in the use case.
> >     - **Notation**: A solid line.
> >     - **Example**: A "Customer" actor is associated with the "Place Order" use case.
> > 2. **Generalization (Inheritance): **This relationship is also known as inheritance. In inheritance, we have parent and children classes. Similarly, in a use case diagram, we have parent and child use cases. The child use case has generalization with the parent use case. Each child inherits the behavior of its parent. It is denoted by a solid line with an arrow on only one side (toward the parent use case).
> >     - **Definition**: An actor or use case can inherit the behaviour of another.
> >     - **Notation**: A solid line with a hollow arrowhead pointing to the parent.
> >     - **Used for**:
> >         - **Actors**: When one actor is a specialisation of another (e.g., "Admin" is a type of "User").
> >         - **Use cases**: When one use case is a specialised version of another.
> >     - **Example**: "Registered User" is a generalisation of "Guest".
> > 3. **Include: **We use this to show the relationship between two use cases. It shows that one use case includes the behavior of another use case. The included use case will execute only after the execution of the base use case. We can also say that the base use case requires an included use case in order to be completed. It is represented by a dashed line with an arrow on only one side (toward the included use case), and we write `<<include>>` above the line.
> >     - **Definition**: One use case **always** uses the behaviour of another use case. It represents mandatory inclusion.
> >     - **Notation**: A dashed arrow with label `<<include>>`, pointing from the base use case to the included one.
> >     - **Purpose**: To **reuse common functionality** shared by multiple use cases.
> >     - **Example**: "Place Order" includes "Validate Payment".
> > 4. **Extend: **We use this to show the relationship between two use cases. It shows that one use case extends the behaviors of another use case. The extended use case does not execute every time. It always depends on certain conditions. It is used to extend the functionality of the base use case. It is represented by a dashed line with an arrow on only one side (toward the base use case), and we write `<<extend>>` above the line.
> >     - **Definition**: One use case **optionally** adds extra behaviour to another use case under certain conditions.
> >     - **Notation**: A dashed arrow with label `<<extend>>`, pointing from the extending use case to the base use case.
> >     - **Purpose**: To model **optional or conditional** behaviour.
> >     - **Example**: "Place Order" is extended by "Apply Discount" (only if a discount is available).
> > 
> > | Relationship Type | Symbol | Direction | Use Case | Purpose |
> > | --- | --- | --- | --- | --- |
> > | Association | Solid line |—| Actor ↔ Use Case | Shows participation |
> > | Include | Dashed arrow + `<<include>>` | Base → Included | Use Case → Use Case | Reuse common logic |
> > | Extend | Dashed arrow + `<<extend>>` | Extension → Base | Use Case → Use Case | Optional behaviour |
> > | Generalization | Solid line with hollow arrow | Child → Parent | Actor → Actor / Use Case → Use Case | Inheritance |
> 
> > [!note]+ Benefit:
> > - It explains the flow and objective of all use cases.
> > - It helps in understanding the high-level functional requirements of the system.
> > - It defines a system's context and needs.
> > - It explains system behavior from a user perspective.
> > - It explains the scope of the system.

> [!note]+ Class diagram
> **Class diagrams** are used to depict the system's static  perspective. They are used in the design process to show the shared  roles and responsibilities of the entities that produce the behavior of  the system.
> 
> > [!note]+ Why
> > - Represents the system's static structure.
> > - Directly maps with object-oriented languages.
> > - Represents what the system's duties or responsibilities are.
> > - Uses in both forward and reverse engineering.
> 
> > [!note]+ Class Association / Inheritance
> > ![](images/ood-analysis-03.png)
> > 
> 
> > [!note]+ Object association
> > > [!note]+  Bi-directional
> > > An association represents a bi-directional relationship between two classes. It indicates that instances of one class are connected to instances of another class.
> > > 
> > > ![](images/ood-analysis-04.png)
> > 
> > > [!note]+ Directed Association
> > > The association is used either when one component initiates communication with the other component or when one component holds a reference to another component.
> > > 
> > > ![](images/ood-analysis-05.png)
> > 
> > > [!note]+ Aggregation
> > > - **"Has-a" relationship**
> > > - **Loosely coupled**
> > > - One object **can exist independently** of the other.
> > > 
> > > **Aggregation** is used to add details to directional association relationships. In this relationship, although the components are associated, they can exist independently of each other and can be instantiated separately.
> > > 
> > > Aggregation is a specialized form of association that represents a “whole-part” relationship. It denotes a stronger relationship where one class (the whole) contains or is composed of another class (the part).
> > > 
> > > **Aggregation** implies a relationship where the child can exist independently of the parent. Example: Class (parent) and Student  (child). Delete the Class and the Students still exist.
> > > 
> > > ![](images/ood-analysis-06.png)
> > > 
> > > ![](images/ood-analysis-07.png)
> > > 
> > > ![](images/ood-analysis-08.png)
> > 
> > > [!note]+ Composition
> > > - **"Part-of" relationship**
> > > - **Tightly coupled**
> > > - One object **cannot exist independently** of the other.
> > > 
> > > It implies that the associated components strongly depend on one another and must be instantiated together.
> > > 
> > > Composition is a stronger form of aggregation, indicating a more significant ownership or dependency relationship. In composition, the part class cannot exist independently of the whole class.
> > > 
> > > **Composition** implies a relationship where the child  cannot exist independent of the parent. Example: House (parent) and Room (child). Rooms don't exist separate to a House.
> > > 
> > > ![](images/ood-analysis-09.png)
> > > 
> > > ![](images/ood-analysis-10.png)
> > 
> > > [!note]+ Generalization (Inheritance)
> > > - **"Is-a" relationship** (used for classification)
> > > - A subclass **inherits** attributes and behaviors from a superclass.
> > > - Represented with a **solid line and hollow triangle** pointing to the superclass.
> > > 
> > > Inheritance represents an “is-a” relationship between classes, where one class (the subclass or child) inherits the properties and behaviors of another class (the superclass or parent).
> > > 
> > > This arrow shows that one class inherits from another class. The arrow originates at the inherited class and goes toward the original base class.
> > > 
> > > ![](images/ood-analysis-11.png)
> > 
> > > [!note]+ Implementation (Realization)
> > > - Used when a class **implements an interface**.
> > > - Represented with a **dashed line and hollow triangle**.
> > > 
> > > This arrow shows that a specific type of class implements a specific type of interface. The arrow originates at the class and goes toward the interface that the class implements.
> > > 
> > > ![](images/ood-analysis-12.png)
> > 
> > > [!note]+ Dependency
> > > - A **temporary relationship** between classes.
> > > - One class uses another **only for a short time** (e.g., as a parameter or local variable).
> > > - Represented with a **dashed arrow**.
> > > 
> > > A dependency exists between two classes when one class relies on another, but the relationship is not as strong as association or inheritance. It represents a more loosely coupled connection between classes.
> > > 
> > > This relationship means that one object receives another object as a parameter in its constructor or one of its methods. The source object of the arrow uses the target object as its parameter.
> > > 
> > > ![](images/ood-analysis-13.png)

> [!note]+ Sequence diagram
> > [!note]+ How to draw a diagram
> > Identify use case
> > 
> > Identify objects and actors
> > 
> > Identify order of actions:
> >     1. The customer requests a cash withdrawal from the ATM with their account information and the amount.
> >     2. The ATM initiates a cash withdrawal transaction against the account and the given amount.
> >     3. The transaction amount is verified for the given account.
> >     4. In case the amount entered is valid, the account verifies the transaction.
> >     5. The ATM signals the cash dispenser to release the required cash amount.
> >     6. The cash dispenser confirms the release of cash.
> >     7. The ATM prompts the user to collect the cash.
> > 
> 
> ![](images/ood-analysis-01.png)

> [!note]+ Activity diagram
> An **activity diagram** is a communication diagram that is used to show the dynamic aspects performed by a system. This diagram is used to represent a series of actions, similar to how they may appear in a flowchart.
> 
> Activity diagrams are also used to show the sequence through which events occur in the system
> 
> ![](images/ood-analysis-02.png)
> 
> | **Sequence Diagram** | **Activity Diagram** |
> | --- | --- |
> | It is used for dynamic modeling. | It is used for functional modeling. |
> | It visualizes the flow of messages from one object to the other. | It visualizes the flow of messages from one activity to the other. |
> | It helps in modeling the systems workflow. | It helps in visualizing a systems sequence of calls for a particular functionality. |
> | It describes the behavior of various objects just for an independent use case. | It describes the general sequence of actions for various objects as well as various use cases. |
> 