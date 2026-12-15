#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H
// ============================================================================
//  RouteX - hand-written data structures (NO STL / Qt containers used here)
//    1. SinglyLinkedList<T>   -> Vehicle registry
//    2. DoublyLinkedList<T>   -> Road network records
//    3. CircularLinkedList<T> -> Traffic-signal phase cycle
//    4. Stack<T>              -> Route history / undo
//    5. Queue<T>              -> Vehicles waiting at signal, BFS queue
//    6. TreeNode (n-ary tree) -> City > Zone > Area > Intersection
// ============================================================================
#include <functional>
#include <QString>

// ---------------------------------------------------------------------------
// 1. SINGLY LINKED LIST  (each node has only a `next` pointer)
// ---------------------------------------------------------------------------
template <typename T>
class SinglyLinkedList {
public:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };

    SinglyLinkedList() : head(nullptr), count(0) {}
    ~SinglyLinkedList() { clear(); }
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    void pushFront(const T& d) {
        Node* n = new Node(d);
        n->next = head;
        head = n;
        ++count;
    }
    void pushBack(const T& d) {
        Node* n = new Node(d);
        if (!head) head = n;
        else {
            Node* p = head;
            while (p->next) p = p->next;
            p->next = n;
        }
        ++count;
    }
    // remove first node satisfying pred; returns false if none
    bool removeIf(const std::function<bool(const T&)>& pred) {
        Node* prev = nullptr;
        Node* cur  = head;
        while (cur) {
            if (pred(cur->data)) {
                if (prev) prev->next = cur->next;
                else      head = cur->next;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;
    }
    Node* findIf(const std::function<bool(const T&)>& pred) const {
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) return p;
        return nullptr;
    }
    void clear() {
        while (head) { Node* t = head; head = head->next; delete t; }
        count = 0;
    }
    Node* headNode() const { return head; }
    int   size() const     { return count; }
    bool  isEmpty() const  { return head == nullptr; }

private:
    Node* head;
    int   count;
};

// ---------------------------------------------------------------------------
// 2. DOUBLY LINKED LIST  (each node has `prev` and `next`)
// ---------------------------------------------------------------------------
template <typename T>
class DoublyLinkedList {
public:
    struct Node {
        T     data;
        Node* prev;
        Node* next;
        explicit Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };

    DoublyLinkedList() : head(nullptr), tail(nullptr), count(0) {}
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void pushFront(const T& d) {
        Node* n = new Node(d);
        n->next = head;
        if (head) head->prev = n; else tail = n;
        head = n;
        ++count;
    }
    void pushBack(const T& d) {
        Node* n = new Node(d);
        n->prev = tail;
        if (tail) tail->next = n; else head = n;
        tail = n;
        ++count;
    }
    // unlink + delete a node we already hold a pointer to (O(1))
    void removeNode(Node* n) {
        if (!n) return;
        if (n->prev) n->prev->next = n->next; else head = n->next;
        if (n->next) n->next->prev = n->prev; else tail = n->prev;
        delete n;
        --count;
    }
    bool removeIf(const std::function<bool(const T&)>& pred) {
        Node* n = findIf(pred);
        if (!n) return false;
        removeNode(n);
        return true;
    }
    Node* findIf(const std::function<bool(const T&)>& pred) const {
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) return p;
        return nullptr;
    }
    void clear() {
        while (head) { Node* t = head; head = head->next; delete t; }
        tail = nullptr;
        count = 0;
    }
    Node* headNode() const { return head; }
    Node* tailNode() const { return tail; }   // used for backward traversal
    int   size() const     { return count; }
    bool  isEmpty() const  { return head == nullptr; }

private:
    Node* head;
    Node* tail;
    int   count;
};

// ---------------------------------------------------------------------------
// 3. CIRCULAR LINKED LIST (singly-linked, last node points back to first)
//    Keeps a `tail` pointer (tail->next == head) and a `cur` pointer that
//    "rotates" around the ring - exactly how a signal cycles its phases.
// ---------------------------------------------------------------------------
template <typename T>
class CircularLinkedList {
public:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };

    CircularLinkedList() : tail(nullptr), cur(nullptr), count(0) {}
    ~CircularLinkedList() { clear(); }
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    void append(const T& d) {
        Node* n = new Node(d);
        if (!tail) {            // first node points to itself
            n->next = n;
            tail = n;
            cur  = n;
        } else {
            n->next    = tail->next;   // new node -> head
            tail->next = n;            // old tail -> new node
            tail       = n;            // new node becomes tail
        }
        ++count;
    }
    bool removeIf(const std::function<bool(const T&)>& pred) {
        if (!tail) return false;
        Node* prev = tail;
        Node* p    = tail->next;       // head
        for (int i = 0; i < count; ++i) {
            if (pred(p->data)) {
                if (count == 1) {
                    delete p;
                    tail = cur = nullptr;
                    count = 0;
                    return true;
                }
                if (cur == p) cur = p->next;
                prev->next = p->next;
                if (p == tail) tail = prev;
                delete p;
                --count;
                return true;
            }
            prev = p;
            p    = p->next;
        }
        return false;
    }
    Node* findIf(const std::function<bool(const T&)>& pred) const {
        if (!tail) return nullptr;
        Node* p = tail->next;
        for (int i = 0; i < count; ++i, p = p->next)
            if (pred(p->data)) return p;
        return nullptr;
    }
    // move the rotating pointer one step forward (wraps automatically)
    void advance()            { if (cur) cur = cur->next; }
    Node* current() const     { return cur; }
    void setCurrent(Node* n)  { cur = n; }
    Node* headNode() const    { return tail ? tail->next : nullptr; }
    void clear() {
        if (!tail) return;
        Node* p = tail->next;
        tail->next = nullptr;          // break the ring, then delete linearly
        while (p) { Node* t = p; p = p->next; delete t; }
        tail = cur = nullptr;
        count = 0;
    }
    int  size() const    { return count; }
    bool isEmpty() const { return tail == nullptr; }

private:
    Node* tail;
    Node* cur;
    int   count;
};

// ---------------------------------------------------------------------------
// 4. STACK (linked, LIFO)
// ---------------------------------------------------------------------------
template <typename T>
class Stack {
public:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Stack() : topNode(nullptr), count(0) {}
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& d) { Node* n = new Node(d); n->next = topNode; topNode = n; ++count; }
    bool pop(T& out) {
        if (!topNode) return false;
        Node* t = topNode;
        out = t->data;
        topNode = t->next;
        delete t;
        --count;
        return true;
    }
    bool peek(T& out) const { if (!topNode) return false; out = topNode->data; return true; }
    Node* topPtr() const    { return topNode; }       // for display (top -> bottom)
    void clear() { while (topNode) { Node* t = topNode; topNode = t->next; delete t; } count = 0; }
    int  size() const    { return count; }
    bool isEmpty() const { return topNode == nullptr; }
private:
    Node* topNode;
    int   count;
};

// ---------------------------------------------------------------------------
// 5. QUEUE (linked, FIFO)
// ---------------------------------------------------------------------------
template <typename T>
class Queue {
public:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Queue() : front(nullptr), rear(nullptr), count(0) {}
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& d) {
        Node* n = new Node(d);
        if (rear) rear->next = n; else front = n;
        rear = n;
        ++count;
    }
    bool dequeue(T& out) {
        if (!front) return false;
        Node* t = front;
        out = t->data;
        front = t->next;
        if (!front) rear = nullptr;
        delete t;
        --count;
        return true;
    }
    bool peek(T& out) const { if (!front) return false; out = front->data; return true; }
    // remove an arbitrary element (e.g. vehicle deleted from registry)
    bool removeIf(const std::function<bool(const T&)>& pred) {
        Node* prev = nullptr;
        Node* cur  = front;
        while (cur) {
            if (pred(cur->data)) {
                if (prev) prev->next = cur->next; else front = cur->next;
                if (cur == rear) rear = prev;
                delete cur;
                --count;
                return true;
            }
            prev = cur;
            cur  = cur->next;
        }
        return false;
    }
    bool contains(const std::function<bool(const T&)>& pred) const {
        for (Node* p = front; p; p = p->next) if (pred(p->data)) return true;
        return false;
    }
    Node* frontPtr() const { return front; }
    void clear() { while (front) { Node* t = front; front = t->next; delete t; } rear = nullptr; count = 0; }
    int  size() const    { return count; }
    bool isEmpty() const { return front == nullptr; }
private:
    Node* front;
    Node* rear;
    int   count;
};

// ---------------------------------------------------------------------------
// 6. GENERAL TREE (first-child / next-sibling representation)
// ---------------------------------------------------------------------------
struct TreeNode {
    QString   name;
    QString   level;        // "City", "Zone", "Area", "Intersection"
    int       vertexId;     // graph vertex index for intersections, -1 otherwise
    TreeNode* parent;
    TreeNode* firstChild;
    TreeNode* nextSibling;
    TreeNode(const QString& n, const QString& l, int v = -1)
        : name(n), level(l), vertexId(v), parent(nullptr),
          firstChild(nullptr), nextSibling(nullptr) {}
};

class LocationTree {
public:
    LocationTree() : root(nullptr) {}
    ~LocationTree() { destroy(root); }
    LocationTree(const LocationTree&) = delete;
    LocationTree& operator=(const LocationTree&) = delete;

    TreeNode* setRoot(const QString& name) {
        destroy(root);
        root = new TreeNode(name, "City");
        return root;
    }
    TreeNode* addChild(TreeNode* parent, const QString& name, const QString& level, int vertexId = -1) {
        if (!parent) return nullptr;
        TreeNode* n = new TreeNode(name, level, vertexId);
        n->parent = parent;
        if (!parent->firstChild) parent->firstChild = n;
        else {
            TreeNode* s = parent->firstChild;
            while (s->nextSibling) s = s->nextSibling;
            s->nextSibling = n;
        }
        return n;
    }
    // depth-first search by (case-insensitive) substring match
    TreeNode* findByName(const QString& text) const { return dfs(root, text); }
    TreeNode* getRoot() const { return root; }

private:
    TreeNode* root;
    static TreeNode* dfs(TreeNode* n, const QString& text) {
        if (!n) return nullptr;
        if (n->name.contains(text, Qt::CaseInsensitive)) return n;
        for (TreeNode* c = n->firstChild; c; c = c->nextSibling)
            if (TreeNode* r = dfs(c, text)) return r;
        return nullptr;
    }
    static void destroy(TreeNode* n) {
        if (!n) return;
        TreeNode* c = n->firstChild;
        while (c) { TreeNode* nx = c->nextSibling; destroy(c); c = nx; }
        delete n;
    }
};

#endif // DATASTRUCTURES_H
