---
---
# overview

[[array]]

> [!note]+ String
> Strings are immutable sequences of Unicode characters; they are reference types.
> 
> Immutable which ensures thread safety but lead to performance issues with frequent modifications
> 
> > [!note]+ Memory representation
> > Stored in a special area of the heap called “string intern pool”
> > 
> > ```c#
> > string greeting = "hello"
> > Stack: greeting 0x2000 (points to srting object on heap)
> > Heap (string intern pool)
> > 	0x2000: object header, type
> > 	0x2010: charater storage begins
> > ```
> > 
> > ```c#
> > string str1 ="hello";
> > string str2 ="word";
> > var result = str1 + str2; =>create a new string object
> > str1 += "word" => create a new string, does not modify the original
> > ```
> > 
> > ```c#
> > string s1 ="Hello";
> > string s2 ="Hello";
> > 
> > C# automatically interns string literals, which can save memory
> > When create string literal, the CLR checkes if an identical string already exist in the intern pool. 
> > If it does, it returns a refernce to the existing instead of creating a new object. This save memory
> > Console.WriteLine(object.ReferenceEquals(s1,s2)); // true
> > ```

> [!note]+ Dynamic array - array list
> Unlike static arrays, dynamic arrays can be resized
> 
> Some space is wasted

> [!note]+ List
> Linear data structure where elements are stored in nodes. Each node contains data field and reference link to the next node in sequence

[[linked-list]]

[[graph]]

[[tree]]

[[trie-prefix-tree]]

[[hash]]

> [!note]+ Summary
> ![](images/overview-01.png)