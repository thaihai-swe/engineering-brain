---
---
# solid-principles
> [!note]+ Possible issue without following SOLID
> - The code may become tightly coupled with several components, which makes it difficult to integrate new features or bug fixes and sometimes leads to unidentified problems.
> - The code will be untestable, which effectively means that every change will need end-to-end testing.
> - The code may have a lot of duplication.
> - Fixing one issue results in additional errors.

> [!note]+ If we adhere to the SOLID principles, we are able to do the following:
> - Reduce the tight coupling of the code, which reduces errors.
> - Reduce the code’s complexity for future use.
> - Produce more extensible, maintainable, and understandable software code.
> - Produce the code that is modular, feature specific, and is extremely testable.

> [!note]+ Single Responsibility Principle
> "*A class should have only one reason to change*." This implies that any class or component in our code should only have one functionality. Everything in the class should be related to just one goal.The* *Single Responsibility Principle* *helps us create simple classes that perform just one task. This helps in making modifications or adding extensions to the existing code much easier. 
> 
> When a class performs one task, it contains a small number of methods and member variables that are self-explanatory. SRP achieves this goal, and due to this, our classes are more usable, and they provide easier maintenance.
> 
> ![](images/solid-principles-01.png)
> 
> **Violation**: If we want to change the logic of the printing or storage functionality in the future, we would need to change the class.
> 
> ![](images/solid-principles-02.png)

> [!note]+ Open Closed Principle
> A software artifact should be open for extension but closed for modification. This means that a system should improve easily by adding new code instead of changing the code core. This way, the core code always retains its unique identity, making it reusable.
> 
> - A software system should be easy to extend without the need for modification in the existing system. For the software systems, this goal is achieved by OCP.
> - The system must be divided into small components, which are arranged, so that core code is always protected from new code.
> 
> ![](images/solid-principles-03.png)

> [!note]+ Liskov Substitution Principle
> The LSP helps guide the use of inheritance in design so that the application does not break. It states that the objects of a subclass should behave the same way as the objects of the superclass, such that they are replaceable. This rule generally applies to abstraction concepts like inheritance and polymorphism.
> 
> The principle states that if you substitute a parent with any of its derived classes, the behavior of the program shouldn’t change.
> 
> The Liskov substitution principle is a pattern of coding that’ll help prevent unintended functionality from being introduced into the code when we extend existing classes via inheritance.
> 
> ![](images/solid-principles-04.png)
> 
> ![](images/solid-principles-05.png)

> [!note]+ Interface Segregation Principle (ISP) 
> The **Interface Segregation Principle (ISP) **is a design  principle that does not recommend having methods that an interface would not use and require. Therefore, it goes against having fat interfaces in classes and prefers having small interfaces with a group of methods, each serving a particular purpose.
> 
> The goal behind implementing the ISP is to have a precise code design that follows the correct abstraction guidelines and tends to be more flexible, which would help in making it more robust and reusable. This becomes key when more and more features are added to the software, making it bloated and harder to maintain. 

> [!note]+ Dependency Inversion Principle
> The **Dependency Inversion Principle (DIP) **states that high-level modules should not depend on low-level modules, but rather both should depend on abstractions. The abstractions should not depend on details. Instead, the details should depend on abstractions.