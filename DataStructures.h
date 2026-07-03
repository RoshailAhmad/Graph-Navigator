#ifndef DATASTRUCTURES_H
#define DATASTRUCTURES_H

#include <iostream>
#include <cassert>
#include <cstddef>
using namespace std;

/* ============================================================
                        LINKED LIST
   ============================================================ */
   struct PortNode;   // Forward declaration

template <typename T>
class LinkedList {
public:

    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };

    Node* head;
    Node* tail;
    size_t list_size;   // ONLY ONE size variable

    LinkedList() : head(nullptr), tail(nullptr), list_size(0) {}

    ~LinkedList() { clear(); }
LinkedList(const LinkedList& other) {
    head = tail = nullptr;
    Node* cur = other.head;
    while (cur) {
        push_back(cur->data);
        cur = cur->next;
    }
}
// ---------------------------
// ITERATOR SUPPORT
// ---------------------------
Node* begin() { return head; }
Node* end() { return nullptr; }

    // ---------------------------
    // PUSH BACK
    // ---------------------------
    void push_back(const T& value) {
        Node* n = new Node(value);
        if (!head)
            head = tail = n;
        else {
            tail->next = n;
            tail = n;
        }
        list_size++;
    }

    bool insert_before(Node* target, const T& value) {
    if (!head || head == target) {
        // inserting before head → new head
        Node* newNode = new Node(value);
        newNode->next = head;
        head = newNode;
        return true;
    }

    Node* prev = head;
    while (prev->next && prev->next != target)
        prev = prev->next;

    if (!prev->next) return false;

    Node* newNode = new Node(value);
    newNode->next = target;
    prev->next = newNode;
    return true;
}

bool remove(Node* target) {
    if (!head) return false;

    if (head == target) {
        Node* temp = head;
        head = head->next;
        delete temp;
        return true;
    }

    Node* prev = head;
    while (prev->next && prev->next != target)
        prev = prev->next;

    if (!prev->next) return false;

    Node* temp = prev->next;
    prev->next = temp->next;
    delete temp;
    return true;
}


    // ---------------------------
    // PUSH FRONT
    // ---------------------------
    void push_front(const T& val) {
        Node* node = new Node(val);

        node->next = head;
        head = node;
        if (!tail) tail = node;

        list_size++;   // FIXED
    }

    // ---------------------------
    // GET BY INDEX (returns pointer to T)
    // ---------------------------
    T* getByIndex(int idx) {
        if (idx < 0 || idx >= (int)list_size)
            return nullptr;

        Node* cur = head;
        for (int i = 0; i < idx; i++)
            cur = cur->next;

        return &cur->data;
    }

    // ---------------------------
    // SPECIAL for PortNode* (returns PORTNODE POINTER)
    // ---------------------------
    T* getPortByIndex(int idx) {
        return getByIndex(idx);   // SAME FUNCTION
    }

    // ---------------------------
    // POP BACK
    // ---------------------------
    void pop_back() {
        if (!head) return;

        if (head == tail) {
            delete head;
            head = tail = nullptr;
            list_size = 0;
            return;
        }

        Node* cur = head;

        while (cur->next != tail)
            cur = cur->next;

        delete tail;
        tail = cur;
        tail->next = nullptr;
        list_size--;
    }

    // ---------------------------
    // INSERT AFTER NODE
    // ---------------------------
    Node* insert_after(Node* node, const T& value) {
        if (!node) {
            push_front(value);
            return head;
        }

        Node* n = new Node(value);
        n->next = node->next;
        node->next = n;

        if (tail == node) tail = n;

        list_size++;
        return n;
    }

    // ---------------------------
    // REMOVE_IF
    // ---------------------------
    template<typename F>
    bool remove_if(F predicate) {
        Node *prev = nullptr, *cur = head;

        while (cur) {
            if (predicate(cur->data)) {
                if (prev) prev->next = cur->next;
                else head = cur->next;

                if (cur == tail) tail = prev;

                delete cur;
                list_size--;
                return true;
            }

            prev = cur;
            cur = cur->next;
        }

        return false;
    }

    // ---------------------------
    // CLEAR
    // ---------------------------
    void clear() {
        Node* cur = head;
        while (cur) {
            Node* tmp = cur;
            cur = cur->next;
            delete tmp;
        }
        head = tail = nullptr;
        list_size = 0;
    }

    // ---------------------------
    // BASIC UTILITIES
    // ---------------------------
    bool empty() const { return list_size == 0; }

    size_t size() const { return list_size; }

    Node* get_head() const { return head; }
};



/* ============================================================
                           QUEUE
   ============================================================ */
template<typename T>
class queue {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node *frontPtr, *rearPtr;
    size_t count;

public:
    queue() : frontPtr(nullptr), rearPtr(nullptr), count(0) {}
    ~queue() { clear(); }

    bool empty() const { return count == 0; }
    size_t size() const { return count; }

    void enqueue(const T& value) {
        Node* n = new Node(value);
        if (!rearPtr) frontPtr = rearPtr = n;
        else { rearPtr->next = n; rearPtr = n; }
        count++;
    }

    T dequeue() {
        assert(!empty() && "Queue underflow");
        Node* n = frontPtr;
        T v = n->data;
        frontPtr = frontPtr->next;
        if (!frontPtr) rearPtr = nullptr;
        delete n;
        count--;
        return v;
    }

     void push(const T& value) { enqueue(value); }
    void pop() { dequeue(); }

    T& front() {
        assert(!empty());
        return frontPtr->data;
    }

    void clear() {
        Node* cur = frontPtr;
        while (cur) {
            Node* tmp = cur;
            cur = cur->next;
            delete tmp;
        }
        frontPtr = rearPtr = nullptr;
        count = 0;
    }
};


/* ============================================================
                             STACK
   ============================================================ */
template<typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* topPtr;
    size_t count;

public:
    Stack() : topPtr(nullptr), count(0) {}
    ~Stack() { clear(); }

    bool empty() const { return count == 0; }
    size_t size() const { return count; }

    void push(const T& value) {
        Node* n = new Node(value);
        n->next = topPtr;
        topPtr = n;
        count++;
    }

    T pop() {
        assert(!empty() && "Stack underflow");
        Node* n = topPtr;
        T v = n->data;
        topPtr = topPtr->next;
        delete n;
        count--;
        return v;
    }

    T& top() {
        assert(!empty());
        return topPtr->data;
    }

    void clear() {
        Node* cur = topPtr;
        while (cur) {
            Node* tmp = cur;
            cur = cur->next;
            delete tmp;
        }
        topPtr = nullptr;
        count = 0;
    }
};


/* ============================================================
                       MIN-HEAP (PRIORITY QUEUE)
   ============================================================ */
template<typename T>
class MinHeap {
private:
    T* arr;          // dynamic array
    int capacity;
    int heapSize;

    void swap(T& a, T& b) {
        T t = a;
        a = b;
        b = t;
    }

    void resize() {
        int newCap = capacity * 2;
        T* newArr = new T[newCap];
        for (int i = 0; i < heapSize; i++) newArr[i] = arr[i];
        delete[] arr;
        arr = newArr;
        capacity = newCap;
    }

    void heapifyUp(int index) {
        while (index != 0 && arr[parent(index)] > arr[index]) {
            swap(arr[index], arr[parent(index)]);
            index = parent(index);
        }
    }

    void heapifyDown(int index) {
        while (true) {
            int l = left(index);
            int r = right(index);
            int smallest = index;

            if (l < heapSize && arr[l] < arr[smallest]) smallest = l;
            if (r < heapSize && arr[r] < arr[smallest]) smallest = r;

            if (smallest == index) break;

            swap(arr[index], arr[smallest]);
            index = smallest;
        }
    }

    int parent(int i) const { return (i - 1) / 2; }
    int left(int i) const { return 2 * i + 1; }
    int right(int i) const { return 2 * i + 2; }

public:
    MinHeap(int cap = 50) {
        capacity = cap;
        heapSize = 0;
        arr = new T[capacity];
    }

    ~MinHeap() { delete[] arr; }

    bool empty() const { return heapSize == 0; }
    int size() const { return heapSize; }

    T& top() {
        assert(!empty() && "Heap is empty");
        return arr[0];
    }

    void push(const T& value) {
        if (heapSize == capacity) resize();
        arr[heapSize] = value;
        heapifyUp(heapSize);
        heapSize++;
    }

    T pop() {
        assert(!empty() && "Heap underflow");
        T root = arr[0];
        arr[0] = arr[heapSize - 1];
        heapSize--;
        heapifyDown(0);
        return root;
    }
};

#endif
