// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Intrusive singly- and doubly-linked list templates for kernel data structures.

#ifndef common_lists_h
#define common_lists_h

namespace Common {

    template <typename T> class SingleLinkedList;

    template <typename T> class DoubleLinkedList;

    /// @brief Node in a singly-linked list: payload of type @a T and link to the next node.
    /// @tparam T Element type stored in the node.
    template <typename T> class SingleLinkedListElem {
    public:
        /// @brief Constructs a node holding @a e with no successor.
        /// @param e Value to store.
        constexpr SingleLinkedListElem(T e) : elem(e), next(nullptr) {}

        /// @return Stored element (by value).
        constexpr T getElem() const { return elem; }
        /// @return Pointer to the next node, or nullptr.
        constexpr SingleLinkedListElem<T>* getNext() const { return next; }

        /// @brief Splices this node between @a p (predecessor) and @a n (successor).
        /// @param p Previous node, or nullptr if this becomes the head successor.
        /// @param n Next node, or nullptr if this is the new tail.
        constexpr void insert(SingleLinkedListElem<T>* p, SingleLinkedListElem<T>* n) {
            if (p)
                p->next = this;
            this->next = n;
        }

    private:
        friend class SingleLinkedList<T>;
        T elem;
        SingleLinkedListElem<T>* next = nullptr;
    };

    /// @brief Node in a doubly-linked list: payload and prev/next links.
    /// @tparam T Element type stored in the node.
    template <typename T> class DoubleLinkedListElem {
    public:
        /// @brief Default-constructs payload and null links.
        constexpr DoubleLinkedListElem() : elem{}, prev(nullptr), next(nullptr) {}
        /// @brief Constructs a node holding @a e with null links.
        /// @param e Value to store.
        constexpr DoubleLinkedListElem(T e) : elem(e), prev(nullptr), next(nullptr) {}

        /// @return Stored element (by value).
        constexpr T getElem() const { return elem; }
        /// @return Pointer to the previous node, or nullptr.
        constexpr DoubleLinkedListElem<T>* getPrev() const { return prev; }
        /// @return Pointer to the next node, or nullptr.
        constexpr DoubleLinkedListElem<T>* getNext() const { return next; }

        /// @brief Splices this node between @a p and @a n, updating both directions.
        /// @param p Previous node, or nullptr.
        /// @param n Next node, or nullptr.
        constexpr void insert(DoubleLinkedListElem<T>* p, DoubleLinkedListElem<T>* n) {
            if (p)
                p->next = this;
            if (n)
                n->prev = this;
            this->prev = p;
            this->next = n;
        }

        /// @brief Removes this node from its list and clears its links (does not delete storage).
        constexpr void remove() {
            if (!prev && !next)
                return;

            if (prev)
                prev->next = next;
            if (next)
                next->prev = prev;

            prev = nullptr;
            next = nullptr;
        }

    private:
        friend class DoubleLinkedList<T>;
        T elem;
        DoubleLinkedListElem<T>* prev = nullptr;
        DoubleLinkedListElem<T>* next = nullptr;
    };

    /// @brief Singly-linked list with head and tail pointers.
    /// @tparam T Element type held inside `SingleLinkedListElem<T>`.
    ///
    /// Supports insert/remove at ends, insert after a node, take from head, and peek head.
    template <typename T> class SingleLinkedList {
    public:
        constexpr SingleLinkedList() : head(nullptr), tail(nullptr) {}

        /// @return Head node, or nullptr if empty.
        constexpr SingleLinkedListElem<T>* getHead() const { return head; }
        /// @return Tail node, or nullptr if empty.
        constexpr SingleLinkedListElem<T>* getTail() const { return tail; }

        /// @brief Inserts @a e at the front.
        /// @param e Node to link in (not already in a list).
        constexpr void insertAtHead(SingleLinkedListElem<T>* e) {
            e->insert(nullptr, head);
            head = e;
            if (!tail)
                tail = e;
        }

        /// @brief Inserts @a e at the back.
        /// @param e Node to link in.
        constexpr void insertAtTail(SingleLinkedListElem<T>* e) {
            e->insert(tail, nullptr);
            if (!head)
                head = e;
            tail = e;
        }

        /// @brief Inserts @a e immediately after @a p; if @a p is nullptr, same as insertAtHead.
        /// @param e Node to insert.
        /// @param p Predecessor, or nullptr for head insertion.
        constexpr void insertAfter(SingleLinkedListElem<T>* e, SingleLinkedListElem<T>* p) {
            if (!p) {
                insertAtHead(e);
                return;
            }
            e->insert(p, p->getNext());
            if (tail == p)
                tail = e;
        }

        /// @brief Removes @a e from the list if present (linear search from head).
        /// @param e Node to remove.
        constexpr void remove(SingleLinkedListElem<T>* e) {
            if (!e || !head) {
                return;
            }
            SingleLinkedListElem<T>* p = nullptr;
            SingleLinkedListElem<T>* t = head;
            while (t && t != e) {
                p = t;
                t = t->next;
            }
            if (!t)
                return;
            removeAfter(p);
        }

        /// @brief Removes the node after @a p; if @a p is nullptr, removes the head.
        /// @param p Predecessor, or nullptr to remove head.
        constexpr void removeAfter(SingleLinkedListElem<T>* p) {
            if (!p) {
                takeFromHead();
                return;
            }
            SingleLinkedListElem<T>* t = p->next;
            if (!t)
                return;

            p->next = t->next;

            if (t == tail)
                tail = p;
        }

        /// @brief Detaches and returns the head node; list may become empty.
        /// @return Former head, or nullptr if the list was empty.
        SingleLinkedListElem<T>* takeFromHead() {
            SingleLinkedListElem<T>* ret = head;
            if (head) {
                head = head->getNext();
                if (!head)
                    tail = nullptr;
                ret->next = nullptr;
            }
            return ret;
        }

        /// @brief Head element value without removing the node.
        /// @return `head->getElem()` if non-empty, otherwise default-constructed @a T.
        constexpr T peekHead() const { return head ? head->getElem() : T{}; }

    private:
        SingleLinkedListElem<T>* head = nullptr;
        SingleLinkedListElem<T>* tail = nullptr;
    };

    /// @brief Doubly-linked list with head and tail pointers.
    /// @tparam T Element type held inside `DoubleLinkedListElem<T>`.
    template <typename T> class DoubleLinkedList {
    public:
        constexpr DoubleLinkedList() : head(nullptr), tail(nullptr) {}

        /// @return Head node, or nullptr if empty.
        constexpr DoubleLinkedListElem<T>* getHead() const { return head; }
        /// @return Tail node, or nullptr if empty.
        constexpr DoubleLinkedListElem<T>* getTail() const { return tail; }

        /// @brief Inserts @a e at the front.
        /// @param e Node to link in.
        constexpr void insertAtHead(DoubleLinkedListElem<T>* e) {
            e->insert(nullptr, head);
            head = e;
            if (!tail)
                tail = e;
        }

        /// @brief Inserts @a e at the back.
        /// @param e Node to link in.
        constexpr void insertAtTail(DoubleLinkedListElem<T>* e) {
            e->insert(tail, nullptr);
            if (!head)
                head = e;
            tail = e;
        }

        /// @brief Inserts @a e after @a p; if @a p is nullptr, inserts at head.
        /// @param e Node to insert.
        /// @param p Predecessor, or nullptr.
        constexpr void insertAfter(DoubleLinkedListElem<T>* e, DoubleLinkedListElem<T>* p) {
            if (!p) {
                insertAtHead(e);
                return;
            }
            e->insert(p, p->getNext());
            if (tail == p)
                tail = e;
        }

        /// @brief Unlinks @a e from the list using its prev/next pointers.
        /// @param e Node to remove (may be nullptr).
        constexpr void remove(DoubleLinkedListElem<T>* e) {
            if (!e)
                return;

            if (e == head)
                head = e->next;
            if (e == tail)
                tail = e->prev;

            e->remove();
        }

        /// @brief Detaches and returns the head node.
        /// @return Former head, or nullptr if empty.
        DoubleLinkedListElem<T>* takeFromHead() {
            DoubleLinkedListElem<T>* ret = head;
            if (ret) {
                if (ret->next)
                    ret->next->prev = nullptr;
                else
                    tail = nullptr;
                head = ret->next;
                ret->prev = ret->next = nullptr;
            }
            return ret;
        }

        /// @brief Head element value without removing the node.
        /// @return `head->getElem()` if non-empty, otherwise default-constructed @a T.
        constexpr T peekHead() const { return head ? head->getElem() : T{}; }

    private:
        DoubleLinkedListElem<T>* head = nullptr;
        DoubleLinkedListElem<T>* tail = nullptr;
    };

} // namespace Common

#endif
