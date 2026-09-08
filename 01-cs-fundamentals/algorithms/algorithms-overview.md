---
---
# algorithms-overview
> [!note]+ Sort
> > [!note]+ Bubble Sort (N2)
> > In each pass-through, the highest unsorted value “bubbles” up to its correct position.
> > 
> > Worst-case scenario—an array in descending order—we have to make a swap for each and every comparison.
> > 
> > ![](images/algorithms-overview-01.png)
> > 
> > The first thing we do is create a variable called unsorted_until_index. This keeps
> > track of the rightmost index of the array that has not yet been sorted
> 
> > [!note]+ Selection Sort (N2)
> > Select min/max and set it from begin to end 
> > 
> > Does not adapt to the data in anyway
> > 
> > Minizing the number of swap
> > 
> > ![](images/algorithms-overview-02.png)
> > 
> > [Selection Sort - Sorting Algorithm Animations | Toptal®](https://www.toptal.com/developers/sorting-algorithms/selection-sort)
> 
> > [!note]+ Merge (D&C)
> > Stable
> > 
> > Extra space for temp array
> > 
> 
> > [!note]+ Quick Sort(D&C)
> > ![](images/algorithms-overview-03.png)
> > 
> > ![](images/algorithms-overview-04.png)
> > 
> > 
> > 

> [!note]+ Quick Select:  Want to know the tenth-lowest value in the array, or the fifth-highest
> ![](images/algorithms-overview-05.png)

> [!note]+ Greedy
> Greedy algorithm is making local optimal choice first. Every stage, just make greedy choice and pray that you will find global answer. It’s greedy.
> 
> ***Steps to do:***
> 
> - Make a greedy choice.
> - Prove that it is a safe move. (aka prove that you’re safely greedy).
> - Reduce to a subproblem.
> - Solve the subproblem.
> 
> > [!note]+ Example by toy problem:
> > - What is the largest number that consists of digits 3, 9, 5, 9, 7, 1? Use all digits.
> > 
> > Posible solutions: 359179, 537991, 913579, . . .
> > 
> > In solve this problem by greedy algorithm, we do step by step:
> > 
> > - **Make a greedy choice**: maximum digit in list ( digit 9 ).
> > - **Prove that it is a safe move**: List contains only digit(no number is larger than 10) and largest number is beginning with valid largest digit(not zero). So, choosing the maximum number is a safe move.
> > - **Reduce to a subproblem**: We choose maximum digit ( 9 ) and we remove it out of list. The left list contains [ 3, 5, 9, 7, 1 ]. We have smaller size of list at each step.
> > - ** Solve the subproblem**: We have a list again, just choose maximum and keep doing until the list is empty. You will get the answer.
> > 
> > Correct answer: 997531.
> 
> > [!note]+ Fractional Knapsack
> > **Input:** Weights w1, w2, …, wn and values v1, v2, ….vn of n items; Capacity W. Find the maximum total value of fractional of items that fit into a bag of capacity W.( the easy version, means we can divide wi into many units of weight)
> > 
> > **Example:** We have 3 kind of packages: $20 of value with weight 4kg, $18 of value with weight 3kg, $14 of value with weight 2kg. We can only carry 7kg. So, how do we choose to maximum the values we carry?
> > 
> > The clearly answer is to choose 2kg of $14, 3kg of $18 and 2kg of $20, so we can carry $14 + $18 + $20/2 = $42 of value.
> > 
> > Note: 2kg and 3kg had largest values $14/2 and $18/3 per unit.
> > 
> > To solve this problem using greedy strategy. We do it step by step.
> > 
> > - **Make a greedy choice:** Choose many as possible items with maximum value per unit of weight.
> > 
> > A = $20/4 = $5/unit
> > 
> > B = $18/3 = $6/unit
> > 
> > C = $14/2 = $7/unit.
> > 
> > So we choose A first, B then C.
> > 
> > - **Prove that it is a safe move:** we divide any item i into wi smaller item, each item has vi/wi weight per unit. we have w0 + w1 + …+ w2 number of unit item. Because it’s unit, so we just choose as much as unit has maximum value as possible.
> > - **Reduce problem to subproblem:** After we choose a greedy choice wi has value vi, we remove it out of list, so we have n-1 items with n-1 values corresponding.
> > - **Solve the subproblem:** Keep choosing maximum value per unit until the capacity W is full. (you can divide the last one in smaller weight to fit the capacity W)
> > 
> > ![](images/algorithms-overview-06.png)
> > 
> > ```c#
> > using System;
> > using System.Linq;
> > 
> > namespace Couresa
> > {
> >     class Item
> >     {
> >         public int Value { get; set; }
> >         public int Weight { get; set; }
> >         public decimal Average => decimal.Divide(Value, Weight);
> > 
> >     }
> >     class Program
> >     {
> >         static void Main(string[] args)
> >         {
> > 
> >             string firstInput = Console.ReadLine();
> > 
> >             var array = firstInput.Trim().Split(' ').Select(x => int.Parse(x)).ToArray();
> > 
> >             int n = array[0];
> >             decimal value = 0;
> >             int capacity = array[1];
> >             var items = new Item[n];
> > 
> >             for (int i = 0; i < n; i++)
> >             {
> >                 var input = (Console.ReadLine()).Split(' ');
> >                 items[i] = new Item
> >                 {
> >                     Value = int.Parse(input[0]),
> >                     Weight = int.Parse(input[1]),
> >                 };
> >             }
> > 
> >             items = items.OrderByDescending(x => x.Average).ToArray();
> > 
> >             for (int i = 0; i < n; i++)
> >             {
> >                 if (capacity <= 0) break;
> >                 var minTake = Math.Min(capacity, items[i].Weight);
> >                 value += minTake * items[i].Average;
> >                 capacity -= minTake;
> >             }
> > 
> >             Console.WriteLine(Math.Round(value, 3));
> >             Console.ReadKey();
> >         }
> > 
> >     }
> > }
> > 
> > 
> > ```

> [!note]+ Divide and Conquer
> 1. Break into non-overlapping subproblems of the same type.
> 2. Solve subproblems.
> 3. Combine results.

> [!note]+ Dynamic programming
> Dynamic programming is the process of optimizing recursive problems that have overlapping subproblems.
> 
> dynamic programming likes recursive and “re-use”. So to solve problems with dynamic programming, we do it by 2 steps:
> 
> - Find out the right recurrences(sub-problems).
> - Compute and memorize all result of sub-problems to “re-use”.
> 
> The nice way to implement Dynamic Programming is we compute smaller sub-problems first, save results into a dp_array, continue util we get the result. For example, to solve changing 9 cents, we will compute minimum number of coins that we want to change for 0, 1, 2, 3, 4… first, save result into a dp_array, continue util we compute the 9 cents and we get the answer.