---
---
# avl-tree

To put it simply, for each node, the height of the left and right-subtrees in an AVL tree can differ at most by one or the tree is *balanced*. If at any point, their difference becomes more than one, then steps are taken to rebalance the tree.

> [!note]+ Insert - Balance
> - Node U–An unbalanced node
> - Node C–Child node of node U
> - Node G–Grandchild node of node U
> 
> To rebalance the tree, you will perform rotations on the subtree with node U being the root node. There are two types of rotations (left and right). You came across four different scenarios based on the arrangements of nodes U, C, and G:
> 
> - **Left-Left:** Node C is the left child of node U, and node G is the left child of node C.
> - **Left-Right:** Node C is the left child of node U, and node G is the right child of node C.
> - **Right-Right:** Node C is the right child of node U, and node G is the right child of node C.
> - **Right-Left:** Node C is the right child of node U, and node G is the left child of node C.
> 
> > [!note]+ Left left
> > ![](images/avl-tree-01.png)
> > 
> > ![](images/avl-tree-02.png)
> 
> > [!note]+ Left right
> > ![](images/avl-tree-03.png)
> > 
> > ![](images/avl-tree-04.png)
> > 
> > ![](images/avl-tree-07.png)
> > 
> > ![](images/avl-tree-08.png)
> > 
> 
> > [!note]+ Right right
> > ![](images/avl-tree-05.png)
> > 
> > ![](images/avl-tree-06.png)
> 
> > [!note]+ Right left
> > ![](images/avl-tree-09.png)
> > 
> > ![](images/avl-tree-10.png)
> > 
> > ![](images/avl-tree-11.png)
> > 
> > ![](images/avl-tree-12.png)