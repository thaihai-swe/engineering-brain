---
---
# oop

OOP is a programming style, not a tool, so despite being old, it’s vastly popular and established. This programming style involves dividing a program into pieces of objects that can communicate with each other. Every object has its own unique set of properties. These properties are later accessed and modified through the use of various operations.

**Attributes** are variables that represent the state of the object

**Methods** are like functions that represent the behavior of the object

> [!note]+ Data hiding (Encapsulation - Abstraction)
> Data hiding is an essential concept in object-oriented programming. In simple terms, it can be defined as masking a class's internal operations and only providing an interface through which other entities can interact with the class without being aware of what is happening within.
> 
> The goal is to implement classes in a way that prevents unauthorized access to or modification of the original contents of a class by its instances (or objects). The underlying algorithms of one class need not be known to another class. The two classes can still communicate, though.

> [!note]+ Encapsulation
> Encapsulation in OOP refers to binding data and the methods to manipulate that data together in a single unit—class.
> 
> - Classes are simpler to modify and maintain.
> - Which data member we wish to keep hidden or accessible can be specified.
> - We choose which variables are read-only and write-only (increases flexibility).
> 
> ```javascript
> class Movie {
>     [[title]];
>     [[year]];
>     [[genre]];
> 
>     constructor(t = "", y = -1, g = "") {
>         this.#title = t;
>         this.#year = y;
>         this.#genre = g;
>     }
> 
>     get_title() {
>         return this.#title;
>     }
> 
>     set_title(t) {
>         this.#title = t;
>     }
> 
>     get_year() {
>         return this.#year;
>     }
> 
>     set_year(y) {
>         this.#year = y;
>     }
> 
>     get_genre() {
>         return this.#genre;
>     }
> 
>     set_genre(g) {
>         this.#genre = g;
>     }
> 
>     print_details() {
>         console.log("Title: ", this.get_title());
>         console.log("Year: ", this.get_year());
>         console.log("Genre: ", this.get_genre());
>     }
> }
> 
> const movie = new Movie('The Lion King', 1994, 'Adventure');
> movie.print_details();
> 
> console.log("---");
> movie.set_title("Forrest Gump");
> console.log("New title: ", movie.get_title());
> ```

> [!note]+ Abstraction
> **Abstraction** is a technique used in object-oriented programming that simplifies the program's structure. It focuses only on revealing the necessary details of a system and hiding irrelevant information to minimize its complexity. In simpler words, we can say that it means to show what an object does and hides how it does it.
> 
> - It reduces the complexity of the system from a user's perspective.
> - It makes the code extendable and reusable.
> - It refines the modularity of the application or the system.
> - It makes the code more maintainable.
> 
> | **Abstraction** | **Encapsulation** |
> | --- | --- |
> | It focuses on the design level of the system. | It focuses on the application level of the system. |
> | It hides unnecessary data to simplify the structure. | It restricts access to data to prevent its misuse. |
> | It highlights the work that the object performs. | It deals with the internal working of the object. |
> | Abstraction means to hide implementation using interface and abstract classes. | Encapsulation means to hide data using getter and setter functions. |

> [!note]+ Inheritance
> **Inheritance** provides a way to create a new class from an existing class. The new class is a specialized version of the existing class such that it inherits all the public attributes (variables) and methods of the existing class. The existing class is used as a starting point or base to create the new class.
> 
> ```javascript
> class Vehicle {
>   constructor(name, model) {
>     this.name = name;
>     this.model = model;
>   }
>   getName() {
>     return 'The car is a '+ this.name + ' ' + this.model
>   }
> }
> 
> // Single inheritance
> // FuelCar class extending from Vehicle class
> // Derived class (Child)
> class FuelCar extends Vehicle {
>   constructor(name, model, combustType) {
>     super(name, model);
>     this.combustType = combustType;
>   }
>   getFuelCar() {
>     return this.getName() + ', combust type is ' + this.combustType;
>   }
> }
> 
> // Hierarchical inheritance
> // Alongside the FuelCar class, the ElectricCar class is also extending from Vehicle class
> // Another Derived class (Child)
> class ElectricCar extends Vehicle {
>   constructor(name, model, batteryPower) {
>     super(name, model);
>     this.batteryPower = batteryPower;
>   }
>   getElectricCar() {
>     return this.getName() + ', battery power is ' + this.batteryPower;
>   }
> }
> 
> // Multi-level inheritance
> // GasolineCar class is derived from the FuelCar class, which is further derived from the Vehicle class
> // Derived class (Grandchild)
> class GasolineCar extends FuelCar {
>   constructor(name, model, combustType, gasCapacity) {
>     super(name, model, combustType);
>     this.gasCapacity = gasCapacity;
>   }
>   getGasolineCar() {
>     return this.getFuelCar() + ', gas capacity is ' + this.gasCapacity;
>   }
> }
> ```
> 
> | **Advantages** | **Description** |
> | --- | --- |
> | Reusability | We don’t need to duplicate methods inside the child classes that also occur in the parent classes. |
> | Code modification | Ensures that all changes are localized and inconsistencies are avoided. |
> | Extensibility | We can extend the base class as per the requirements of the derived class. It provides an easy way to upgrade or enhance specific parts of a product without changing the core attributes. |
> | Data hiding | A base class can keep some data private so that the derived class cannot alter it. This concept is called encapsulation. |
> 

> [!note]+ Polymorphism
> The word **polymorphism** is a combination of two Greek words, “poly” meaning many, and “morph” meaning forms. In programming, polymorphism is a phenomenon that allows an object to have several different forms and behaviors.
> 
> ![](images/oop-01.png)
> 
> > [!note]+ **Dynamic** **polymorphism** 
> > Is the mechanism that defines the methods with the same name, return type, and parameters in the base class and derived classes. Hence, the call to an overridden method is decided at runtime. That is why dynamic polymorphism is also known as **runtime** **polymorphism**. It is achieved by method overriding.
> > 
> > ```javascript
> > class Animal {
> >     printAnimal() {
> >         console.log("I am from the Animal class")
> >     }
> >     printAnimalTwo() {
> >         console.log("I am from the Animal class")
> >     }
> > }
> > 
> > class Lion extends Animal {
> >     printAnimal(){  // method overriding
> >         console.log("I am from the Lion class")
> >     }
> > }
> > ```
> 
> > [!note]+ **Static** **polymorphism**
> > **Static** **polymorphism** is also known as compile-time polymorphism, and it is achieved by method overloading or operator overloading.
> > 
> > ```c#
> > class ComplexNumber {
> >     float real;
> >     float imaginary;
> >     // Constructor
> >     public ComplexNumber(float real, float imaginary) {
> >       this.real = real;
> >       this.imaginary = imaginary;
> >     }
> >     
> >     public override string ToString() {
> >         return(String.Format("( {0} + {1} i )", real, imaginary));
> >     }
> >     
> >     // Overloading function for + 
> >     public static ComplexNumber operator+(ComplexNumber c1, ComplexNumber c2) {
> >         return(new ComplexNumber(c1.real + c2.real, c1.imaginary + c2.imaginary));
> >     }
> > }
> > ```
> 
> | **Static Polymorphism** | **Dynamic Polymorphism** |
> | --- | --- |
> | Polymorphism that is resolved during compile-time is known as static polymorphism. | Polymorphism that is resolved during runtime is known as dynamic polymorphism. |
> | Method overloading is used in static polymorphism. | Method overriding is used in dynamic polymorphism. |
> | Mostly used to increase the readability of the code. | Mostly used to have a separate implementation for a method that is already defined in the base class. |
> | Arguments must be different in the case of overloading. | Arguments must be the same in the case of overriding. |
> | Return type of the method does not matter. | Return type of the method must be the same. |
> | Private and sealed methods can be overloaded. | Private and sealed methods cannot be overridden. |
> | Gives better performance because the binding is being done at compile-time. | Gives worse performance because the binding is being done at runtime. |
> 