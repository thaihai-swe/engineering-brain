---
---
# binary-search-tree
> [!note]+ Delete a node
> ### **1. Deleting an empty tree**
> 
> If the given starting node is `null`, then do nothing and return `False`. This is an edge case for error handling.
> 
> ### **2. Deleting a leaf node**
> 
> When the node to be deleted is a leaf node in a binary search tree, you will simply free the space taken by that leaf node. Then make the parent node’s left or right child (whichever one the leaf node was) `null`. Have a look at the following example for a demonstration.
> 
> ### **3. Deleting a node, which has one child**
> 
> If the node that you want to delete has only one child, then delete the node first. After doing that, take the deleted node’s child, and link it with the parent node of the deleted node. Now the parent of the deleted node will become the parent of the child node.
> 
> ### **4. Deleting a node with two children**[**#**](https://www.educative.io/courses/data-structures-interviews-cs/deletion-in-binary-search-tree#4-Deleting-a-node-with-two-children)
> 
> 1. From the given node to be deleted, find either the **node with the smallest value in the right-subtree** or the **node with the largest value in the left-subtree.** Suppose you want to find the smallest value in the right-subtree, do this by moving on to every node’s left child until the last left child is reached.
> 
> 2.Replace the node to be deleted with the node found (the smallest node in the right-subtree or the largest node in the left-subtree).
> 
> 3.Finally, delete the node found (the smallest in the right-subtree).

> [!note]+ Traverse
> > [!note]+ DFS (Left Node Right / In Order Traversal): Traverse 1 sub tree before exploring a sibling sub tree. Sorted ascending order
> > ![](images/binary-search-tree-05.png)
> > 
> > ![](images/binary-search-tree-01.png)
> 
> > [!note]+ DFS  (Left Right Node / Post Order)
> > ![](images/binary-search-tree-04.png)
> > 
> > ![](images/binary-search-tree-03.png)
> 
> > [!note]+ DFS (Node Left Right / Pre Order Traversal):
> > ![](images/binary-search-tree-02.png)
> 

> [!note]+ Implementation
> ```c#
> 
> class BinarySearchTree
> {
>     public TreeNode Root { get; set; }
>     public BinarySearchTree(int rootValue)
>     {
>         Root = new TreeNode(rootValue);
>     }
> 
>     public void Insert(int val)
>     {
>         if (Root is null)
>         {
>             Root = new TreeNode(val);
>             return;
>         }
>         //starting from the Root
>         TreeNode currentNode = Root;
>         TreeNode parent = Root;
>         //while we get to the null node
>         while (currentNode != null)
>         {
>             parent = currentNode; //update the parent
>             if (val < currentNode.Value)
>             {
>                 //if newValue < currentNode.val,
>                 //iterate to the left subtree
>                 currentNode = currentNode.Left;
>             }
>             else
>             {
>                 //if newValue >= currentNode.val,
>                 //iterate to the right subtree
>                 currentNode = currentNode.Right;
>             }
>         }
>         //by now, we will have the parent of the null
>         //node where we have to insert the newValue
>         if (val < parent.Value)
>         {
>             //if newValue < parent.val
>             //insert into the Left
>             parent.Left = new TreeNode(val);
>         }
>         else
>         {
>             //if newValue >= parent.val
>             //insert into the Right
>             parent.Right = new TreeNode(val);
>         }
>     }
> 
>     public void InsertRecursive(int value)
>     {
>         if (Root is null)
>         {
>             Root = new TreeNode(value);
>             return;
>         }
>         this.Insert(Root, value);
>     }
> 
>     private TreeNode Insert(TreeNode currentNode, int value)
>     {
>         if (currentNode == null)
>         {
>             return new TreeNode(value);
>         }
>         else if (currentNode.Value > value)
>         {
>             currentNode.Left = Insert(currentNode.Left, value);
>         }
>         else
>         {
>             currentNode.Right = Insert(currentNode.Right, value);
>         }
> 
>         return currentNode;
>     }
> 
>     public TreeNode Search(int value)
>     {
> 
>         //let's start with the Root 
>         TreeNode currentNode = Root;
>         while ((currentNode != null) && (currentNode.Value != value))
>         {
>             //the loop will run until the currentNode IS NOT null
>             //and until we get to our value
>             if (value < currentNode.Value)
>             {
>                 //traverse to the left subtree
>                 currentNode = currentNode.Left;
>             }
>             else
>             { //traverse to the right subtree
>                 currentNode = currentNode.Right;
> 
>             }
> 
>         }
>         //after the loop, we'll have either the searched value
>         //or null in case the value was not found
>         return currentNode!;
>     }
> 
>     /// <summary>
>     /// Search by recursive
>     /// </summary>
>     /// <param name="currentNode">At the first time, it should be Root node</param>
>     /// <param name="value"></param>
>     /// <returns></returns>
>     public TreeNode Search(TreeNode currentNode, int value)
>     {
>         // If currentNode is null, return null
>         if (currentNode is null)
>             return null;
>         else if (currentNode.Value == value) // If currentNode's value is the searched value, return it
>             return currentNode;
>         else if (currentNode.Value > value) // If currentNode;s value > the searched value, move on the the left child
>             return Search(currentNode.Left, value);
>         else
>             return Search(currentNode.Right, value); // Otherwise, move on the the right child
>     }
> 
>     /// <summary>
>     /// Helper function to find least value node in right-subtree of currentNode
>     /// </summary>
>     /// <param name="currentNode"></param>
>     /// <returns></returns>
>     private TreeNode FindLeftLeastNode(TreeNode currentNode)
>     {
>         TreeNode temp = currentNode;
>         while (temp.Left is not null)
>         {
>             temp = temp.Left;
>         }
>         return temp;
>     }
> 
> 
>     public bool Delete(int value)
>     {
>         return Delete(Root, value);
>     }
>     public bool Delete(TreeNode currentNode, int value)
>     {
>         if (Root is null)
>             return false;
> 
>         TreeNode parent = Root; //To Store parent of currentNode
>                                 //current node will be the node to be deleted
>         while ((currentNode is not null) && (currentNode.Value != value))
>         {
>             parent = currentNode;
>             if (currentNode.Value > value)
>                 currentNode = currentNode.Left;
>             else
>                 currentNode = currentNode.Right;
> 
>         }
> 
>         if (currentNode is null)
>             return false;
>         // Delete Leaf Node
>         else if ((currentNode.Left == null) && (currentNode.Right == null))
>         {
>             //1. Node is Leaf Node
>             //if that leaf node is the Root (a tree with just Root)
>             if (Root.Value == currentNode.Value)
>             {
>                 Root = null;
>                 return true;
>             }
>             else if (currentNode.Value < parent.Value)
>             {
>                 parent.Left = null;
>                 return true;
>             }
>             else
>             {
>                 parent.Right = null;
>                 return true;
>             }
> 
>         }
>         //Deleting a node with a left child only
>         else if (currentNode.Right == null)
>         {
> 
>             if (Root.Value == currentNode.Value)
>             {
>                 Root = currentNode.Left;
>                 return true;
>             }
>             else if (currentNode.Value < parent.Value)
>             {
> 
>                 parent.Left = currentNode.Left;
>                 return true;
>             }
>             else
>             {
> 
>                 parent.Right = currentNode.Left;
>                 return true;
>             }
> 
>         }
>         //Deleting a node with a right child only
>         else if (currentNode.Left == null)
>         {
>             if (Root.Value == currentNode.Value)
>             {
> 
>                 Root = currentNode.Right;
>                 return true;
>             }
>             else if (currentNode.Value < parent.Value)
>             {
> 
>                 parent.Left = currentNode.Right;
>                 return true;
>             }
>             else
>             {
> 
>                 parent.Right = currentNode.Right;
>                 return true;
>             }
> 
>         }
>         else
>         {
>             //Find Least Value Node in right-subtree of current Node
>             TreeNode leastNode = FindLeftLeastNode(currentNode.Right);
>             //Set CurrentNode's Data to the least value in its right-subtree
>             int tmp = leastNode.Value;
>             Delete(Root, tmp);
>             currentNode.Value = leastNode.Value;
>             //Delete the leafNode which had the least value
> 
> 
>             return true;
>         }
> 
>     }
> 
> 
>     public void PreOrderNodeLeftRight(TreeNode currentNode)
>     {
>         if (currentNode != null)
>         {
>             Console.WriteLine(currentNode.Value);
>             PreOrderNodeLeftRight(currentNode.Left);
>             PreOrderNodeLeftRight(currentNode.Right);
>         }
> 
>     }
> 
>     public void PostOrderLeftRightNode(TreeNode currentNode)
>     {
>         if (currentNode != null)
>         {
>             PostOrderLeftRightNode(currentNode.Left);
>             PostOrderLeftRightNode(currentNode.Right);
>             Console.WriteLine(currentNode.Value);
>         }
> 
>     }
>     public void InOrderNodeLeftRight(TreeNode currentNode)
>     {
>         if (currentNode != null)
>         {
>             InOrderNodeLeftRight(currentNode.Left);
>             Console.WriteLine(currentNode.Value);
>             InOrderNodeLeftRight(currentNode.Right);
>         }
>     }
> }
> 
> class TreeNode
> {
>     public int Value { get; set; }
>     public TreeNode Left { get; set; }
>     public TreeNode Right { get; set; }
>     public TreeNode(int value)
>     {
>         this.Value = value;
>     }
> }
> 
> ```