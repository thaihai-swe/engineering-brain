---
---
# trie-prefix-tree

`Trie` basically comes from the word **“retrieval”** as the main purpose of using this structure is that it provides fast retrieval. Tries are mostly used for searching words in the dictionary.  It provides auto-suggestions in search engines, and IP routing as well.

> [!note]+ Properties
> - Tries are similar to graphs as they are a combination of nodes where **each node represents a unique alphabet**.
> - Each node can point to `None` or other children nodes.
> - The size of a trie depends upon the number of alphabets. For example, in English, there are **26** letters in the alphabet. Therefore, the number of unique `nodes` cannot exceed 26.
> - The depth of a trie depends on the **longest word** that it stores.
> - Another important property of a trie is that it provides the same path for words that share a common prefix. For example, **“there”** and **“their”** have a common prefix of **“the.”** Hence, they will share the same path until ***"e."*** After that, the path will split into two branches. This is the backbone of the trie functionality.

> [!note]+ Total number of words
> ![](images/trie-prefix-tree-01.png)

> [!note]+ Find all words
> ![](images/trie-prefix-tree-02.png)

> [!note]+ Sort array of string
> ![](images/trie-prefix-tree-03.png)

> [!note]+ Word formation
> ![](images/trie-prefix-tree-04.png)

> [!note]+ Implementation
> ```c#
> using System.Text;
> 
> class TrieNode
> {
>     const int ALPHABET_SIZE = 26;
> 
>     public TrieNode[] children = new TrieNode[ALPHABET_SIZE];
>     public bool isEndWord;
> 
>     public TrieNode()
>     {
>         this.isEndWord = false;
>         for (int i = 0; i < ALPHABET_SIZE; i++)
>         {
>             this.children[i] = null; ;
>         }
>     }
>     //Function to unMark the currentNode as Leaf
>     public void markAsLeaf()
>     {
>         this.isEndWord = true;
>     }
>     //Function to unMark the currentNode as Leaf
>     public void unMarkAsLeaf()
>     {
>         this.isEndWord = false;
>     }
> 
> }
> class Trie
> {
>     const int ALPHABET_SIZE = 26;
>     public TrieNode root { get; set; }
>     public TrieNode getRoot()
>     {
>         return root;
>     }
>     public Trie()
>     {
>         root = new TrieNode();
>     }
>     //Function to get the index of a character 't'
>     public int getIndex(char t)
>     {
>         return t - 'a';
>     }
>     //Function to insert a key,value pair in the Trie
>     public void insertNode(string key)
>     {
>         //Empty string is not allowed
>         if (key == string.Empty)
>             return;
> 
>         //using transform() function and ::tolower in STL to convert 'key' to lowercase
>         //transform(key.begin(), key.end(), key.begin(), ::tolower);
>         key = key.ToLower();
>         TrieNode currentNode = root;
>         int index = 0;
> 
>         //Iterate the trie with the given character index,
>         //If the index points to NULL
>         //simply create a TrieNode and go down a level
>         for (int level = 0; level < key.Length; level++)
>         {
>             index = getIndex(key[level]);
> 
>             if (currentNode.children[index] == null)
>             {
>                 currentNode.children[index] = new TrieNode();
>                 Console.WriteLine(key[level] + " inserted");
>             }
>             currentNode = currentNode.children[index];
>         }
> 
>         //Mark the end character as leaf node
>         currentNode.markAsLeaf();
>         Console.WriteLine("'" + key + "' inserted");
>     }
>     //Function to search given key in Trie
>     public bool searchNode(string key)
>     {
>         if (key == string.Empty)
>             return false;
> 
>         key = key.ToLower();
>         TrieNode currentNode = root;
>         int index = 0;
> 
>         //Iterate the Trie with given character index,
>         //If it is NULL at any point then we stop and return false
>         //We will return true only if we reach leafNode and have traversed the
>         //Trie based on the length of the key
>         for (int level = 0; level < key.Length; level++)
>         {
>             index = getIndex(key[level]);
> 
>             if (currentNode.children[index] == null)
>                 return false;
>             currentNode = currentNode.children[index];
>         }
>         if ((currentNode != null) & (currentNode.isEndWord))
>         {
>             return true;
>         }
> 
>         return false;
>     }
>     //Helper Function to return true if currentNode does not have any children
>     public bool hasNoChildren(TrieNode currentNode)
>     {
>         for (int i = 0; i < ALPHABET_SIZE; i++)
>         {
>             if ((currentNode.children[i]) != null)
>                 return false;
>         }
>         return true;
>     }
>     //Recursive function to delete given key
>     public bool deleteHelper(string key, TrieNode currentNode, int length, int level)
>     {
>         bool deletedSelf = false;
> 
>         if (currentNode == null)
>         {
>             Console.WriteLine("Key does not exist");
>             return deletedSelf;
>         }
> 
>         //Base Case: If we have reached at the node which points to the alphabet at the end of the key.
>         if (level == length)
>         {
>             //If there are no nodes ahead of this node in this path
>             //Then we can delete this node
>             if (hasNoChildren(currentNode))
>             {
> 
>                 currentNode = null; //clear the pointer by pointing it to NULL
>                 deletedSelf = true;
>             }
>             //If there are nodes ahead of currentNode in this path 
>             //Then we cannot delete currentNode. We simply unmark this as leaf
>             else
>             {
>                 currentNode.unMarkAsLeaf();
>                 deletedSelf = false;
>             }
>         }
>         else
>         {
>             TrieNode childNode = currentNode.children[getIndex(key[level])];
>             bool childDeleted = deleteHelper(key, childNode, length, level + 1);
>             if (childDeleted)
>             {
>                 //Making children pointer also null: since child is deleted
>                 currentNode.children[getIndex(key[level])] = null;
>                 //If currentNode is leaf node that means currntNode is part of another key
>                 //and hence we can not delete this node and it's parent path nodes
>                 if (currentNode.isEndWord)
>                 {
>                     deletedSelf = false;
>                 }
>                 //If childNode is deleted but if currentNode has more children then currentNode must be part of another key.
>                 //So, we cannot delete currenNode
>                 else if (!hasNoChildren(currentNode))
>                 {
>                     deletedSelf = false;
>                 }
>                 //Else we can delete currentNode
>                 else
>                 {
>                     currentNode = null;
>                     deletedSelf = true;
>                 }
>             }
>             else
>             {
>                 deletedSelf = false;
>             }
>         }
>         return deletedSelf;
>     }
> 
>     //Function to delete given key from Trie
>     public void deleteNode(string key)
>     {
>         if ((root == null) || (key == string.Empty))
>         {
>             Console.WriteLine("Null key or Empty trie error");
>             return;
>         }
>         deleteHelper(key, root, key.Length, 0);
>     }
> 
>     public int totalWords(TrieNode parentRoot)
>     {
>         int result = 0;
> 
>         // Leaf denotes end of a word
>         if (parentRoot.isEndWord)
>             result++;
> 
>         for (int i = 0; i < 26; i++)
>             if (parentRoot.children[i] != null)
>                 result += totalWords(parentRoot.children[i]);
>         return result;
>     }
> 
>     public void getWords(TrieNode root, List<string> result, int level, ref string word)
>     {
>         //Leaf denotes end of a word
>         if (root.isEndWord)
>         {
>             //current word is stored till the 'level' in the word string
>             string temp = "";
>             for (int x = 0; x < level; x++)
>             {
>                 temp += word[x];
>             }
>             result.Add(temp);
>         }
>         for (int i = 0; i < 26; i++)
>         {
>             if (root.children[i] != null)
>             {
>                 if (level < word.Length)
>                 {
>                     StringBuilder sb = new StringBuilder(word);
>                     sb[level] = (char)(i + 'a');
>                     word = sb.ToString();
>                 }
>                 else
>                 {
>                     word += (char)(i + 'a');
>                 }
>                 getWords(root.children[i], result, level + 1, ref word);
>             }
>         }
>     }
>     public List<string> findWords(TrieNode root)
>     {
>         List<string> result = new List<string>();
>         string word = "";
>         getWords(root, result, 0, ref word);
>         return result;
>     }
> 
>     public List<string> sortArray(string[] arr, int arr_length)
>     {
>         List<string> result = new List<string>();
> 
>         //Creating Trie and Inserting words from array
>         Trie trie = new Trie();
>         for (int x = 0; x < arr_length; x++)
>             trie.insertNode(arr[x]);
> 
>         string str = string.Empty;
>         trie.getWords(trie.getRoot(), result, 0, ref str);
>         return result;
>     }
> 
>     public bool isFormationPossible(List<string> list, string word)
>     {
>         //Create Trie and insert vector elements in it
>         Trie trie = new Trie();
> 
>         for (int x = 0; x < list.Count; x++)
>         {
>             trie.insertNode(list[x]);
>         }
> 
>         TrieNode currentNode = trie.getRoot();
> 
>         for (int i = 0; i < word.Length; i++)
>         {
>             char index = (Char)trie.getIndex(word[i]);
>             // if the prefix of word does not exist, word would not either
>             if (currentNode.children[index] == null)
>             {
>                 return false;
>             }
>             // if the substring of the word exists as a word in trie, check whether rest of the word also exists, if it does return true
>             else if ((currentNode.children[index].isEndWord == true) && trie.searchNode(word.Substring(i + 1)))
>             {
>                 return true;
>             }
>             currentNode = currentNode.children[index];
>         }
>         return false;
>     }
> 
> }
> class TrieExample
> {
>     public void Insert()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         Trie t = new Trie();
> 
>         Console.WriteLine("Keys to insert:");
>         for (int i = 0; i < 9; i++)
>         {
>             Console.Write(keys[i] + ", ");
>         }
>         Console.WriteLine("");
> 
>         // Construct trie       
>         for (int i = 0; i < 9; i++)
>         {
>             t.insertNode(keys[i]);
>             Console.WriteLine("\"" + keys[i] + "\"" + "Inserted.");
>         }
> 
> 
>     }
> 
>     public void Search()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         string[] output = { "Not present in the trie", "Present in the trie" };
> 
>         Trie t = new Trie();
> 
>         Console.WriteLine("Keys to insert:");
>         for (int i = 0; i < 9; i++)
>         {
>             Console.Write(keys[i] + ", ");
>         }
>         Console.WriteLine("");
> 
>         // Construct trie       
>         for (int i = 0; i < 9; i++)
>         {
>             t.insertNode(keys[i]);
>         }
> 
>         //Search for different keys
>         if (t.searchNode("the") == true)
>             Console.WriteLine("the --- " + output[1]);
>         else
>             Console.WriteLine("the --- " + output[0]);
>         if (t.searchNode("these") == true)
>             Console.WriteLine("these --- " + output[1]);
>         else
>             Console.WriteLine("these --- " + output[0]);
>         if (t.searchNode("abc") == true)
>             Console.WriteLine("abc --- " + output[1]);
>         else
>             Console.WriteLine("abc --- " + output[0]);
>     }
> 
>     public void Delete()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         string[] output = { "Not present in the trie", "Present in the trie" };
> 
>         Trie t = new Trie();
> 
>         Console.WriteLine("Keys to insert:");
>         for (int i = 0; i < 9; i++)
>         {
>             Console.Write(keys[i] + ", ");
>         }
>         Console.WriteLine("");
> 
>         // Construct trie       
>         for (int i = 0; i < 9; i++)
>         {
>             t.insertNode(keys[i]);
>         }
> 
>         //Search for different keys
>         if (t.searchNode("the") == true)
>             Console.WriteLine("the --- " + output[1]);
>         else
>             Console.WriteLine("the --- " + output[0]);
>         if (t.searchNode("these") == true)
>             Console.WriteLine("these --- " + output[1]);
>         else
>             Console.WriteLine("these --- " + output[0]);
>         if (t.searchNode("abc") == true)
>             Console.WriteLine("abc --- " + output[1]);
>         else
>             Console.WriteLine("abc --- " + output[0]);
> 
>         t.deleteNode("abc");
>         Console.WriteLine("Deleted key \"abc\"");
>         if (t.searchNode("abc") == true)
>             Console.WriteLine("abc --- " + output[1]);
>         else
>             Console.WriteLine("abc --- " + output[0]);
>     }
> 
>     public void TotalNumberOfWord()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         Trie t = new Trie();
> 
>         // Construct trie       
>         for (int i = 0; i < 9; i++)
>         {
>             t.insertNode(keys[i]);
>         }
> 
>         Console.WriteLine(t.totalWords(t.getRoot()));
>     }
> 
>     public void FindAllWords()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         Trie t = new Trie();
> 
>         // Construct trie       
>         for (int i = 0; i < 9; i++)
>         {
>             t.insertNode(keys[i]);
>         }
> 
>         List<string> ans = t.findWords(t.getRoot());
> 
>         for (int i = 0; i < ans.Count; i++)
>         {
>             Console.WriteLine(ans[i]);
>         }
>     }
> 
>     public void SortArray()
>     {
>         string[] keys = { "the", "a", "there", "answer", "any", "by", "bye", "their", "abc" };
> 
>         Trie trie = new Trie();
>         List<string> ans = trie.sortArray(keys, 9);
> 
>         for (int i = 0; i < ans.Count; i++)
>         {
>             Console.WriteLine(ans[i]);
>         }
>     }
> 
>     public void WordFormation()
>     {
>         Trie trie = new Trie();
>         List<string> keys = new List<string> { "he", "hello", "loworld", "friend" };
>         if (trie.isFormationPossible(keys, "helloworld"))
>             Console.WriteLine("true");
>         else
>             Console.WriteLine("false");
> 
>         if (trie.isFormationPossible(keys, "hellofriend"))
>             Console.WriteLine("true");
>         else
>             Console.WriteLine("false");
>     }
> }
> ```