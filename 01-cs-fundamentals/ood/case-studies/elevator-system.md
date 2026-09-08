---
---
# elevator-system
> [!note]+ Expectation
> > [!note]+ Display
> > 1. How can passengers see the status of the elevator car and request an elevator car?
> > 2. Would the display be the same inside and outside of the elevator?
> 
> > [!note]+ Optimization
> > 1. What would be an optimized solution to minimize the wait time of the passengers?
> > 2. How are we going to minimize the running cost of the elevator system?

> [!note]+ Design approach
> - Identify and design the smallest components first, like, the button and door.
> - Use these small components to design bigger components, for example, the panel, elevator car, and building.
> - Repeat the steps above until we design the whole system.

> [!note]+ Requirement
> **R1:** There exist multiple elevator cars and floors in the building.
> 
> **R2:** The building can have a maximum of 15 floors and three elevators.
> 
> **R3:** The elevator car can move up or down or be in an idle state.
> 
> **R4:** The elevator door can only be opened when it is in an idle state.
> 
> **R5:** Every elevator car passes through each floor.
> 
> **R6:** The panel outside the elevator should have buttons to call an elevator car and to specify whether the passenger wants to go up or down.
> 
> **R7:** The panel inside the elevator should have buttons to go to every floor. There should be buttons to open or close the lift doors.
> 
> **R8: T**here should be a display inside and outside the elevator car to show the current floor number and direction of the elevator car.
> 
> **R9:** The display inside the elevator should also show the capacity of the elevator car.
> 
> **R10:** Each floor has a separate panel and a display for each elevator car.
> 
> ![](data:image/svg+xml;base64,PHN2ZyB3aWR0aD0iMjAxIiBoZWlnaHQ9IjE4MiIgeG1sbnM9Imh0dHA6Ly93d3cudzMub3JnLzIwMDAvc3ZnIiB2ZXJzaW9uPSIxLjEiLz4=)
> 
> **R11:** Multiple passengers can go to the same or different floors in the same or opposite direction.
> 
> **R12:** The elevator system should be able to control the elevator car movement and the door functioning and monitor the elevator car.
> 
> **R13:** The 
> elevator control system should be able to send the most appropriate 
> elevator to the passenger when the passenger calls the elevator car.
> 
> **R14:** The elevator car can carry a maximum of eight persons or 680 kilograms at once.

> [!note]+ Use case
> > [!note]+ Actor
> > **Passenger: **This actor is the passenger in an elevator. It can request an elevator, open and close the door of an elevator, move up and down using the elevator, and press the emergency button. 
> >     - **Press elevator panel button: **To press the button on the elevator panel to select the destination floor, request to open/close the elevator door while it is stopped, or call
> > an emergency
> >     - **Press hall panel button: **To press the button on the hall panel to select the request for the elevator
> > 
> > **System:** It can open and close the elevator door, display floor level, and move the elevator according to the dispatcher algorithm.
> >     - **Move/stop elevator: **To move up or down or to stop the elevator on a specific floor
> >     - **Dispatcher algorithm: **For proper elevator functionality according to the algorithm
> >     - **Display (inside/outside): **To display the floor number on the screen inside and outside the elevator
> >     - **Open/close door: **To open and close the elevator door
> > 
> > There are some use cases that are not directly related to any actor. These are elaborated below
> > 
> > - **Request for elevator: **To request the elevator
> > - **Floor request: **To submit a request for the destination floor
> > - **Door open/close request: **To submit a request to open/close the elevator door
> > - **Call Emergency: **To call the support team in case of emergency
> 
> > [!note]+ Relationships
> > > [!note]+ Generalization
> > > We can press the elevator panel button to select the destination floor, request to open/close the elevator door while it is stopped, or call an emergency. This demonstrates that the “Press elevator panel button” use case has a generalization relationship with “Floor request,” “Door open/close request,” and “Call emergency” use cases.
> > 
> > > [!note]+ Associations
> > 
> > 
> > > [!note]+ Include
> > > - When a floor request is submitted, the system will move the elevator andstop it at the requested floor. Hence, the “Floor request” use case hasan include relationship with the “Move/stop elevator” use case.
> > > - When a door open/close request is submitted, the system will open/close theelevator door. Hence, the “Door open/close request” use case has aninclude relationship with the “Open/close door” use case.
> > > - When any button on the hall panel is pressed, a request for the elevator issubmitted. Hence, the “Press hall panel button” use case has an include relationship with the “Request for elevator” use case.
> 
> ![](images/elevator-system-01.png)

> [!note]+ Class diagram
> > [!note]+ Button
> > `Button` is an abstract class. There can be two types of buttons i.e., the elevator button and the hall button. The status of the button determines whether the button is pressed or unpressed. We can press the button or check the status of the button through the `Button` class.
> > 
> > The `ElevatorButton` subclass is inherited from the `Button `class and represents the buttons that are inside the elevator. When the elevator button is pressed, it specifies what would be the destination floor of the elevator car or where the passenger wants to go.
> > 
> > Similar to `ElevatorButton`, `HallButton` is also a subclass of the `Button`class. This class represents the buttons that are outside the elevator.This class used the enumeration Direction to specify whether the button is for going up or down. The hall button has two important pieces of 
> > information, the floor from where the button is pressed and the 
> > direction in which the passenger wants to move.
> > 
> > ![](images/elevator-system-02.png)
> > 
> 
> > [!note]+ Panel
> > ![](images/elevator-system-03.png)
> 
> > [!note]+ Door
> > The `Door` class symbolizes the door of an elevator. This class has a reference to enum `DoorState` which depicts that the status of the door can be either open or closed.
> 
> > [!note]+ Display
> > Every elevator has a display to represent the current floor number and 
> > direction (up or down) of an elevator. It also gives information about 
> > the capacity of the elevator. So we will use the `Display` class which represents this information. The `Display`
> >  class consists of floor number, capacity, and direction. It has 
> > separate methods for both elevator display and hall display. The `showHallDisplay()` will present only the current floor the lift is in and the direction of the lift while the `showElevatorDisplay()` will display all of the class attributes. 
> 
> > [!note]+ Elevator car
> > `ElevatorCar` is the class that expresses the elevators of 
> > the building. Each elevator has a unique ID. This class consists of an 
> > enumeration named `state` that tells the present state of the
> >  elevator. Moreover, in every elevator car, there is a door, an elevator
> >  panel, and a display. 
> > 
> > ![](images/elevator-system-04.png)
> 
> > [!note]+ Floor
> > The `Floor` class represents the floors of a building. Each 
> > floor consists of a number/list of hall panels to call the lift and has 
> > displays to indicate the current floor and direction of the lift since 
> > there is a separate panel and display for each elevator. Moreover, we 
> > will have `isBottomMost()` and `isTopMost() `functions
> >  to check if the floor is at the bottom or top, respectively. The down 
> > button will be disabled if the floor is at the lowest of the building 
> > and the up button will be disabled if the floor is topmost. 
> > 
> > ![](images/elevator-system-05.png)
> 
> > [!note]+ Building
> > The `Building` class represents an actual building that consists of the number of floors and elevators. 
> 
> > [!note]+ Elevator system
> > `ElevatorSystem` is the main functional class of the whole 
> > elevator control system. The elevator system has a display of each 
> > elevator and monitors the elevator cars. The elevator system has a `dispatcher` to select the best elevator car. Moreover, the system takes control of the elevator doors. 
> > 
> 
> > [!note]+ Enumerations
> > `ElevatorState`: It describes the state of an elevator, which could be idle, up, or down.
> > 
> > `Direction`: When the elevator is not in an idle state, it describes the direction of the motion of an elevator which could be up or down.
> > 
> > `DoorState`: When the elevator is in an idle state, it describes the status of a door of an elevator that could be open or close.
> 
> > [!note]+ Relationship
> > > [!note]+ Aggregation
> > > ![](images/elevator-system-06.png)
> > 
> > > [!note]+ Composition
> > > - The `Building` is composed of `ElevatorCar` and `Floor`.
> > > - The `ElevatorCar` is composed of `Door`, `ElevatorPanel`, and `Display`.
> > > - The `Floor` is composed of `HallPanel` and `Display`.
> > > - The `HallPanel` is composed of the `HallButton`.
> > > - The `ElevatorPanel` is composed of the `ElevatorButton`.
> > > 
> > > ![](images/elevator-system-07.png)
> 
> ![](images/elevator-system-08.png)