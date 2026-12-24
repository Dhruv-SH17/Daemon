These questions test care more than cleverness. A few moves cover nearly all of them, and drawing three nodes on paper prevents most bugs.

**Recognise the moves:** "in place" means rewiring pointers. "Middle" or "cycle" means two speeds. For trees, ask what a node needs to know from its children, or from its ancestors.

## Linked lists

**Reversing:** save next, point back, move both along.

```cpp
struct Node { int value; Node* next; };

Node* reverse(Node* head) {
    Node* done = nullptr;
    while (head) {
        Node* next = head->next;  // save it before overwriting
        head->next = done;
        done = head;
        head = next;
    }
    return done;
}
```

**A dummy head** removes the special case for the first node. Here it removes every node with a given value:

```cpp
Node* remove_all(Node* head, int value) {  // someone else owns the nodes
    Node dummy{0, head};
    for (Node* p = &dummy; p->next;) {
        if (p->next->value == value) p->next = p->next->next;
        else p = p->next;
    }
    return dummy.next;
}
```

**Two speeds:** move one pointer a step at a time and another two steps. When the fast one reaches the end, the slow one is in the middle. If they meet, there's a cycle. Then restart one from the head and move both one step at a time: they meet where the cycle begins.

## Trees

A **binary search tree** keeps smaller keys on the left and larger ones on the right, at every level. Search costs O(depth): about log2(n) if it's balanced, and n if it isn't.

For recursion, decide **what a call returns for its subtree**, then combine the two sides.

```cpp
struct Tree { int key; Tree* left; Tree* right; };

// The height of a balanced tree, or -1 if some node's sides differ by more than 1.
int balanced_height(const Tree* t) {
    if (!t) return 0;
    const int l = balanced_height(t->left), r = balanced_height(t->right);
    if (l < 0 || r < 0 || std::abs(l - r) > 1) return -1;
    return 1 + std::max(l, r);
}
```

It returns two facts in one value, so it's O(n). Calling a separate `height` function at each node can cost O(n^2).

Information can also flow **down** as arguments. To check a search tree, pass each node the limits set by its ancestors. Comparing it only with its children isn't enough.

**Orders of visiting:** pre-order is node, left, right. In-order is left, node, right, and gives a search tree's keys in sorted order. Post-order visits children first, which suits deleting. **Level order** uses a queue:

```cpp
std::vector<std::vector<int>> levels(const Tree* root) {
    std::vector<std::vector<int>> out;
    std::queue<const Tree*> q;
    if (root) q.push(root);
    while (!q.empty()) {
        out.emplace_back();
        for (std::size_t n = q.size(); n > 0; --n) {  // exactly one level
            const Tree* t = q.front();
            q.pop();
            out.back().push_back(t->key);
            if (t->left) q.push(t->left);
            if (t->right) q.push(t->right);
        }
    }
    return out;
}
```

A **trie** is a tree with one character per edge, where each node stands for a prefix. Finding a word costs O(its length), however many words there are. [Symbol Search by Volume](/problems/symbol-search) builds one.

## Common mistakes

- **Overwriting `next` before saving it**, which loses the rest of the list.
- **Checking `fast->next->next` without checking `fast->next`.**
- **Using `INT_MIN` as "no limit"** when a key can have that value. Use a null pointer or `std::optional`.
- **Forgetting the depth of recursion.** A tree with n nodes in a line needs n calls, and can overflow the stack.

## In an interview

For a tree, say the contract first: "This returns the height, or -1 if the subtree isn't balanced." Give the cost as O(n) time and O(depth) stack, and add that the depth is O(n) in the worst case. For a list, draw the pointers before and after one step.
