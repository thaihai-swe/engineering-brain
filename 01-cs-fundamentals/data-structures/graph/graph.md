---
---
# graph
> [!note]+ Structure
> A **vertex** is the most essential part of a graph. A collection of vertices forms a graph. In that sense, vertices are similar to linked list nodes.
> 
> An **edge** is the link between two vertices. It can be unidirectional or bidirectional depending on your graph. An edge can also have a cost associated with it (this will be discussed in detail later on)
> 
> ![](images/graph-01.png)

> [!note]+ Represent
> > [!note]+ Adjacency matrix
> > ![](images/graph-02.png)
> > 
> 
> > [!note]+ Adjacency list
> > An array of linked lists is used to store all the edges in the graph. The size of the array is equal to the number of vertices.
> > 
> > ![](images/graph-03.png)
> 

> [!note]+ Time Complexity
> ![](images/graph-04.png)
> 
> ### Adjacency list
> 
> - Addition operations in adjacency lists take constant time as you only need to insert at the **head** node of the corresponding vertex.
> - Removing an edge takes O(E) time because in the worst case, all the edges could be at a single vertex; hence, you would have to traverse all **E** edges to reach the last one.
> - Removing a vertex takes O(V+E) time because you have to delete all its edges and then reindex the rest of the list one step back to fill the deleted spot.
> 
> ### Adjacency matrix
> 
> - Edge operations are performed in constant time as you only need to manipulate the value in the particular cell.
> - Vertex operations are performed in O(V2) since you need to add rows and columns. You will also need to fill all the new cells.
> 
> ## Comparison
> 
> Both representations are suitable for different situations. If your model frequently manipulates vertices, then the adjacency list is a better choice.
> 
> If you are dealing primarily with edges, the adjacency matrix is the more efficient approach.

> [!note]+ BFS
> ![](images/graph-05.png)

> [!note]+ DFS
> ![](images/graph-06.png)

> [!note]+ Implementation
> [https://github.com/haint97/Learning/blob/master/Learning/Graph.cs](https://github.com/haint97/Learning/blob/master/Learning/Graph.cs)
> 
> ```c#
> namespace Learning
> {
>     public class Graph
>     {
>         int vertices;
>         public LinkedList<int>[] Items;
> 
>         public Graph(int v)
>         {
>             Items = new LinkedList<int>[v + 1];
>             vertices = v;
>             for (int i = 0; i <= v; i++)
>             {
>                 Items[i] = new LinkedList<int>();
>             }
>         }
> 
>         public void AddEdge(int source, int destination)
>         {
>             if (source <= vertices && destination <= vertices)
>                 Items[source].AddFirst(destination);
>         }
> 
>         public void PrintGraph()
>         {
>             Console.WriteLine("Adjacency List of Directed Graph");
>             LinkedListNode<int> temp;
>             for (int i = 0; i < vertices; i++)
>             {
>                 Console.Write("|" + i + "| => ");
>                 temp = Items[i].First;
> 
>                 while (temp != null)
>                 {
>                     Console.Write("[" + temp.Value + "] -> ");
>                     temp = temp.Next;
>                 }
>                 Console.WriteLine("NULL");
>             }
>         }
> 
>         public int GetVertices()
>         {
>             return vertices;
>         }
> 
>         public string BreadthSearch(int source = 1)
>         {
>             string result = "";
>             var verticeLength = this.GetVertices();
>             bool[] visited = new bool[verticeLength + 1];
> 
>             Queue<int> queue = new Queue<int>();
>             queue.Enqueue(source);
> 
>             while (queue.Count > 0)
>             {
>                 var visitedNode = queue.Dequeue();
>                 result += visitedNode + "=>";
>                 visited[visitedNode] = true;
>                 //Get adjacent vertices to the current_node from the array,
>                 //and if they are not already visited then enqueue them in the Queue
>                 var current = this.Items[visitedNode].First;
> 
>                 while (current is not null)
>                 {
>                     if (visited[current.Value] == false)
>                     {
>                         queue.Enqueue(current.Value);
>                         visited[current.Value] = true;
>                     }
>                     else
>                     {
>                         Console.WriteLine("Cycle: " + result + current.Value.ToString());
>                     }
>                     current = current.Next;
>                 }
>             }
>             Console.Write(result);
>             return result;
>         }
> 
>         public int FindShortedPath(int source, int target)
>         {
>             string result = "";
>             var verticeLength = this.GetVertices();
>             bool[] visited = new bool[verticeLength + 1];
>             int[] parent = new int[verticeLength + 1];
> 
>             //For keeping track of distance of current_node from source
>             int[] distance = new int[verticeLength + 1];
> 
>             Queue<int> queue = new Queue<int>();
>             queue.Enqueue(source);
>             visited[source] = true;
> 
>             while (queue.Count > 0)
>             {
>                 var visitedNode = queue.Dequeue();
>                 result += visitedNode + "=>";
>                 visited[visitedNode] = true;
> 
>                 var current = this.Items[visitedNode].First;
> 
> 
>                 while (current is not null)
>                 {
>                     parent[current.Value] = visitedNode;
>                     if (visited[current.Value] == false)
>                     {
>                         queue.Enqueue(current.Value);
>                         distance[current.Value] = distance[visitedNode] + 1;
>                     }
>                     if (current.Value == target)
>                     {
>                         var trackNode = target;
>                         while (trackNode != 0)
>                         {
>                             Console.Write(trackNode + "<=");
>                             trackNode = parent[trackNode];
>                         }
> 
>                         return distance[current.Value];
>                     }
> 
>                     current = current.Next;
>                 }
>             }
> 
>             return 0;
>         }
> 
>         public string DepthSearch(int verticeStart = 1)
>         {
>             string result = "";
>             var verticeLength = this.GetVertices();
>             bool[] visited = new bool[verticeLength + 1];
>             Stack<int> stack = new Stack<int>();
>             stack.Push(verticeStart);
>             while (stack.Count > 0)
>             {
>                 var visitedNode = stack.Pop();
>                 Console.WriteLine("visit " + visitedNode);
>                 result += visitedNode + "=>";
>                 visited[visitedNode] = true;
>                 //Get adjacent vertices to the current_node from the array,
>                 //and if they are not already visited then push them in the stack
>                 var current = this.Items[visitedNode].First;
> 
>                 while (current is not null)
>                 {
>                     if (visited[current.Value] == false)
>                     {
>                         stack.Push(current.Value);
>                     }
>                     current = current.Next;
>                 }
>             }
>             return result;
>         }
> 
>         public int CountEdges()
>         {
>             int edgeCount = 0;
> 
>             // Iterate through all vertices in the graph
>             for (int i = 0; i < vertices; i++)
>             {
>                 // Count the number of outgoing edges from each vertex
>                 edgeCount += Items[i].Count;
>             }
> 
>             return edgeCount;
>         }
> 
>         bool IsPathExistByDFS(int source, int target)
>         {
>             if (source.Equals(target))
>                 return true;
>             var verticeLength = this.GetVertices();
>             bool[] visited = new bool[verticeLength + 1];
>             Stack<int> stack = new Stack<int>();
>             stack.Push(source);
>             var result = string.Empty;
>             while (stack.Count > 0)
>             {
>                 var visitedNode = stack.Pop();
>                 Console.WriteLine("visit " + visitedNode);
>                 result += visitedNode + "=>";
>                 visited[visitedNode] = true;
>                 //Get adjacent vertices to the current_node from the array,
>                 //and if they are not already visited then push them in the stack
>                 var current = this.Items[visitedNode].First;
> 
>                 while (current is not null)
>                 {
>                     if (current.Value == target) return true;
>                     if (visited[current.Value] == false)
>                     {
>                         stack.Push(current.Value);
>                     }
>                     current = current.Next;
>                 }
>             }
>             return false;
>         }
>     }
> 
>     public class GraphExample
>     {
>         public void ExecuteShortedPath()
>         {
>             Graph g = new Graph(7);
>             g.AddEdge(1, 2);
>             g.AddEdge(1, 3);
>             g.AddEdge(2, 4);
>             g.AddEdge(4, 5);
>             g.AddEdge(2, 5);
>             g.AddEdge(5, 6);
>             g.AddEdge(3, 6);
>             var shorted = g.FindShortedPath(1, 6);
>             Console.WriteLine("shorted path " + shorted);
>         }
> 
>         public void CountNoOfEdges()
>         {
>             Graph g = new Graph(9);
>             g.AddEdge(0, 2);
>             g.AddEdge(0, 5);
>             g.AddEdge(2, 3);
>             g.AddEdge(2, 4);
>             g.AddEdge(5, 3);
>             g.AddEdge(5, 6);
>             g.AddEdge(3, 6);
>             g.AddEdge(6, 7);
>             g.AddEdge(6, 8);
>             g.AddEdge(6, 4);
>             g.AddEdge(7, 8);
>             //11
> 
>             Graph g2 = new Graph(7);
>             g2.AddEdge(1, 2);
>             g2.AddEdge(1, 3);
>             g2.AddEdge(3, 4);
>             g2.AddEdge(3, 5);
>             g2.AddEdge(2, 5);
>             g2.AddEdge(2, 4);
>             g2.AddEdge(4, 6);
>             g2.AddEdge(4, 5);
>             g2.AddEdge(6, 5);
> 
>             //9
>         }
> 
>         public void ExecuteDfs(int verticeStart = 1)
>         {
>             Graph g = new Graph(7);
>             g.AddEdge(1, 2);
>             g.AddEdge(1, 3);
>             g.AddEdge(2, 4);
>             g.AddEdge(2, 5);
>             g.PrintGraph();
>             g.DepthSearch();
>         }
> 
>         public void ExecuteBfs()
>         {
>             Graph g = new Graph(6);
>             g.AddEdge(1, 2);
>             g.AddEdge(1, 3);
>             g.AddEdge(2, 4);
>             g.AddEdge(2, 5);
>             g.PrintGraph();
>             g.BreadthSearch();
>         }
> 
>         public void ExecuteBfsDetectLoop()
>         {
>             Graph g = new Graph(6);
>             g.AddEdge(0, 1);
>             g.AddEdge(1, 2);
>             g.AddEdge(3, 4);
>             g.AddEdge(4, 5);
>             g.BreadthSearch(3);
>             g.AddEdge(5, 3);
>             g.BreadthSearch(3);
>         }
> 
>         public void ExecuteCheckPathExist()
>         {
>             Graph g1 = new Graph(9);
>             g1.AddEdge(0, 2);
>             g1.AddEdge(0, 5);
>             g1.AddEdge(2, 3);
>             g1.AddEdge(2, 4);
>             g1.AddEdge(5, 3);
>             g1.AddEdge(5, 6);
>             g1.AddEdge(3, 6);
>             g1.AddEdge(6, 7);
>             g1.AddEdge(6, 8);
>             g1.AddEdge(6, 4);
>             g1.AddEdge(7, 8); // true
>             Graph g2 = new Graph(4);
>             g2.AddEdge(0, 1);
>             g2.AddEdge(1, 2);
>             g2.AddEdge(1, 3);
>             g2.AddEdge(2, 3); // false
>         }
>     }
> }
> 
> 
> ```
> 