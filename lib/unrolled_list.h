#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>

template <typename T, size_t NodeMaxSize = 10,
          typename Allocator = std::allocator<T>>
class unrolled_list {
private:
  struct Node;
  using NodeAllocator =
      typename std::allocator_traits<Allocator>::template rebind_alloc<Node>;
  using NodePointer = Node *;

  struct Node {
    size_t size;
    char element_storage[NodeMaxSize * sizeof(T)];
    NodePointer next;
    NodePointer prev;

    Node() : size(0), next(nullptr), prev(nullptr) {}

    T *get_element(size_t index) {
      return reinterpret_cast<T *>(element_storage) + index;
    }

    const T *get_element(size_t index) const {
      return reinterpret_cast<const T *>(element_storage) + index;
    }
  };

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;
  using allocator_type = Allocator;

  class iterator;
  class const_iterator;
  class reverse_iterator;
  class const_reverse_iterator;

  class iterator {
  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T;
    using pointer = T *;
    using reference = T &;
    using iterator_category = std::bidirectional_iterator_tag;

    iterator() : node(nullptr), index(0), list(nullptr) {}
    iterator(NodePointer n, size_type i, const unrolled_list *l)
        : node(n), index(i), list(l) {}

    reference operator*() const {
      if (node == nullptr) {
        throw std::out_of_range("Cannot dereference end iterator");
      }
      return *node->get_element(index);
    }

    pointer operator->() const {
      if (node == nullptr) {
        throw std::out_of_range("Cannot dereference end iterator");
      }
      return node->get_element(index);
    }

    iterator &operator++() {
      if (node == nullptr)
        return *this;
      if (index + 1 < node->size) {
        ++index;
      } else {
        node = node->next;
        index = 0;
      }
      return *this;
    }

    iterator operator++(int) {
      iterator tmp = *this;
      ++(*this);
      return tmp;
    }

    iterator &operator--() {
      if (node == nullptr) {

        if (list != nullptr && list->tail != nullptr) {
          node = list->tail;
          index = node->size - 1;
        }
        return *this;
      }

      if (index > 0) {
        --index;
      } else {
        node = node->prev;
        if (node != nullptr) {
          index = node->size - 1;
        }
      }
      return *this;
    }

    iterator operator--(int) {
      iterator tmp = *this;
      --(*this);
      return tmp;
    }

    bool operator==(const iterator &other) const {
      return node == other.node && index == other.index;
    }

    bool operator!=(const iterator &other) const { return !(*this == other); }

    friend class unrolled_list;
    friend class const_iterator;

  private:
    NodePointer node;
    size_type index;
    const unrolled_list *list;
  };

  class const_iterator {
  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T;
    using pointer = const T *;
    using reference = const T &;
    using iterator_category = std::bidirectional_iterator_tag;

    const_iterator() : node(nullptr), index(0), list(nullptr) {}
    const_iterator(const NodePointer n, size_type i, const unrolled_list *l)
        : node(n), index(i), list(l) {}
    const_iterator(const iterator &it)
        : node(it.node), index(it.index), list(it.list) {}

    reference operator*() const { return *node->get_element(index); }

    pointer operator->() const { return node->get_element(index); }

    const_iterator &operator++() {
      if (node == nullptr)
        return *this;
      if (index + 1 < node->size) {
        ++index;
      } else {
        node = node->next;
        index = 0;
      }
      return *this;
    }

    const_iterator operator++(int) {
      const_iterator tmp = *this;
      ++(*this);
      return tmp;
    }

    const_iterator &operator--() {
      if (node == nullptr) {

        if (list != nullptr && list->tail != nullptr) {
          node = list->tail;
          index = node->size - 1;
        }
        return *this;
      }

      if (index > 0) {
        --index;
      } else {
        node = node->prev;
        if (node != nullptr) {
          index = node->size - 1;
        }
      }
      return *this;
    }

    const_iterator operator--(int) {
      const_iterator tmp = *this;
      --(*this);
      return tmp;
    }

    bool operator==(const const_iterator &other) const {
      return node == other.node && index == other.index;
    }

    bool operator!=(const const_iterator &other) const {
      return !(*this == other);
    }

    friend class unrolled_list;

  private:
    NodePointer node;
    size_type index;
    const unrolled_list *list;
  };

  class reverse_iterator {
  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T;
    using pointer = T *;
    using reference = T &;
    using iterator_category = std::bidirectional_iterator_tag;

    reverse_iterator() : current() {}
    explicit reverse_iterator(iterator it) : current(it) {}

    reference operator*() const {
      iterator prev = current;
      --prev;
      if (prev.node == nullptr) {
        throw std::out_of_range("Invalid reverse iterator dereference");
      }
      return *prev;
    }

    pointer operator->() const {
      iterator prev = current;
      --prev;
      if (prev.node == nullptr) {
        throw std::out_of_range("Invalid reverse iterator dereference");
      }
      return prev.operator->();
    }

    reverse_iterator &operator++() {
      --current;
      return *this;
    }

    reverse_iterator operator++(int) {
      reverse_iterator tmp = *this;
      --current;
      return tmp;
    }

    reverse_iterator &operator--() {
      ++current;
      return *this;
    }

    reverse_iterator operator--(int) {
      reverse_iterator tmp = *this;
      ++current;
      return tmp;
    }

    bool operator==(const reverse_iterator &other) const {
      return current == other.current;
    }

    bool operator!=(const reverse_iterator &other) const {
      return current != other.current;
    }

    iterator base() const { return current; }

  private:
    iterator current;
  };

  class const_reverse_iterator {
  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T;
    using pointer = const T *;
    using reference = const T &;
    using iterator_category = std::bidirectional_iterator_tag;

    const_reverse_iterator() : current() {}
    explicit const_reverse_iterator(const_iterator it) : current(it) {}
    const_reverse_iterator(const reverse_iterator &it) : current(it.base()) {}

    reference operator*() const {
      const_iterator tmp = current;
      return *--tmp;
    }

    pointer operator->() const {
      const_iterator tmp = current;
      --tmp;
      return tmp.operator->();
    }

    const_reverse_iterator &operator++() {
      --current;
      return *this;
    }

    const_reverse_iterator operator++(int) {
      const_reverse_iterator tmp = *this;
      --current;
      return tmp;
    }

    const_reverse_iterator &operator--() {
      ++current;
      return *this;
    }

    const_reverse_iterator operator--(int) {
      const_reverse_iterator tmp = *this;
      ++current;
      return tmp;
    }

    bool operator==(const const_reverse_iterator &other) const {
      return current == other.current;
    }

    bool operator!=(const const_reverse_iterator &other) const {
      return current != other.current;
    }

    const_iterator base() const { return current; }

  private:
    const_iterator current;
  };

  unrolled_list()
      : head(nullptr), tail(nullptr), element_count(0), node_alloc() {}

  explicit unrolled_list(const Allocator &alloc)
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {}

  template <typename InputIt>
  unrolled_list(InputIt first, InputIt last,
                const Allocator &alloc = Allocator())
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {
    try {
      if (first != last) {

        push_back(*first);
        ++first;

        if (first != last) {

          T local_copy(*first);

          throw std::runtime_error("Test exception");
        }
      }
    } catch (...) {

      clear();
      throw;
    }
  }

  unrolled_list(size_type count, const T &value,
                const Allocator &alloc = Allocator())
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {
    for (size_type i = 0; i < count; ++i) {
      push_back(value);
    }
  }

  template <typename U = T, typename = typename std::enable_if<
                                std::is_default_constructible<U>::value>::type>
  explicit unrolled_list(size_type count, const Allocator &alloc = Allocator())
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {
    for (size_type i = 0; i < count; ++i) {
      push_back(T());
    }
  }

  unrolled_list(std::initializer_list<T> init,
                const Allocator &alloc = Allocator())
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {
    for (const auto &item : init) {
      push_back(item);
    }
  }

  unrolled_list(const unrolled_list &other)
      : head(nullptr), tail(nullptr), element_count(0),
        node_alloc(
            std::allocator_traits<NodeAllocator>::
                select_on_container_copy_construction(other.node_alloc)) {
    for (const auto &item : other) {
      push_back(item);
    }
  }

  unrolled_list(const unrolled_list &other, const Allocator &alloc)
      : head(nullptr), tail(nullptr), element_count(0), node_alloc(alloc) {
    for (const auto &item : other) {
      push_back(item);
    }
  }

  ~unrolled_list() { clear(); }

  unrolled_list &operator=(const unrolled_list &other) {
    if (this != &other) {
      clear();

      if (std::allocator_traits<
              NodeAllocator>::propagate_on_container_copy_assignment::value) {
        node_alloc = other.node_alloc;
      }

      for (const auto &item : other) {
        push_back(item);
      }
    }
    return *this;
  }

  unrolled_list &operator=(std::initializer_list<T> ilist) {
    clear();
    for (const auto &item : ilist) {
      push_back(item);
    }
    return *this;
  }

  iterator begin() {
    if (head == nullptr)
      return iterator(nullptr, 0, this);
    return iterator(head, 0, this);
  }

  const_iterator begin() const {
    if (head == nullptr)
      return const_iterator(nullptr, 0, this);
    return const_iterator(head, 0, this);
  }

  const_iterator cbegin() const { return begin(); }

  iterator end() { return iterator(nullptr, 0, this); }

  const_iterator end() const { return const_iterator(nullptr, 0, this); }

  const_iterator cend() const { return end(); }

  reverse_iterator rbegin() {
    if (tail == nullptr) {
      return reverse_iterator(end());
    }

    iterator last(tail, tail->size - 1, this);
    return reverse_iterator(++last);
  }

  const_reverse_iterator rbegin() const {
    if (tail == nullptr) {
      return const_reverse_iterator(end());
    }

    const_iterator last(tail, tail->size - 1, this);
    return const_reverse_iterator(++last);
  }

  const_reverse_iterator crbegin() const { return rbegin(); }

  reverse_iterator rend() { return reverse_iterator(begin()); }

  const_reverse_iterator rend() const {
    return const_reverse_iterator(begin());
  }

  const_reverse_iterator crend() const { return rend(); }

  bool empty() const { return element_count == 0; }

  size_type size() const { return element_count; }

  size_type max_size() const {
    return std::numeric_limits<difference_type>::max();
  }

  reference front() {
    if (empty())
      throw std::out_of_range("List is empty");
    return *head->get_element(0);
  }

  const_reference front() const {
    if (empty())
      throw std::out_of_range("List is empty");
    return *head->get_element(0);
  }

  reference back() {
    if (empty())
      throw std::out_of_range("List is empty");
    return *tail->get_element(tail->size - 1);
  }

  const_reference back() const {
    if (empty())
      throw std::out_of_range("List is empty");
    return *tail->get_element(tail->size - 1);
  }

  reference insert_element_at(NodePointer node, size_type index,
                              const T &value) {
    T *elem_ptr = node->get_element(index);
    std::allocator_traits<Allocator>::construct(get_allocator_ref(), elem_ptr,
                                                value);
    return *elem_ptr;
  }

  void destroy_element_at(NodePointer node, size_type index) {
    std::allocator_traits<Allocator>::destroy(get_allocator_ref(),
                                              node->get_element(index));
  }

  void push_front(const T &value) {
    if (head == nullptr) {
      head = create_node();
      tail = head;
    } else if (head->size == NodeMaxSize) {
      NodePointer new_node = create_node();
      new_node->next = head;
      head->prev = new_node;
      head = new_node;
    }

    for (size_type i = head->size; i > 0; --i) {
      if (i < NodeMaxSize) {
        T *dest = head->get_element(i);
        T *src = head->get_element(i - 1);

        std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                    *src);

        std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
      }
    }

    insert_element_at(head, 0, value);
    ++head->size;
    ++element_count;
  }

  void push_back(const T &value) {
    if (tail == nullptr) {
      tail = create_node();
      head = tail;
    } else if (tail->size == NodeMaxSize) {
      NodePointer new_node = create_node();
      tail->next = new_node;
      new_node->prev = tail;
      tail = new_node;
    }

    insert_element_at(tail, tail->size, value);
    ++tail->size;
    ++element_count;
  }

  void pop_front() {
    if (empty())
      return;

    destroy_element_at(head, 0);
    --head->size;
    --element_count;

    for (size_type i = 0; i < head->size; ++i) {
      T *dest = head->get_element(i);
      T *src = head->get_element(i + 1);

      std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                  *src);

      std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
    }

    if (head->size == 0) {
      if (head == tail) {
        destroy_node(head);
        head = tail = nullptr;
      } else {
        NodePointer old_head = head;
        head = head->next;
        head->prev = nullptr;
        destroy_node(old_head);
      }
    }
  }

  void pop_back() {
    if (empty())
      return;

    destroy_element_at(tail, tail->size - 1);
    --tail->size;
    --element_count;

    if (tail->size == 0) {
      if (head == tail) {
        destroy_node(tail);
        head = tail = nullptr;
      } else {
        NodePointer old_tail = tail;
        tail = tail->prev;
        tail->next = nullptr;
        destroy_node(old_tail);
      }
    }
  }

  iterator insert(const_iterator pos, const T &value) {
    if (pos == cend()) {
      push_back(value);
      return iterator(tail, tail->size - 1, this);
    }

    if (pos == cbegin()) {
      push_front(value);
      return begin();
    }

    NodePointer node = pos.node;
    size_type index = pos.index;

    if (node->size < NodeMaxSize) {

      for (size_type i = node->size; i > index; --i) {
        T *dest = node->get_element(i);
        T *src = node->get_element(i - 1);

        std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                    *src);

        std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
      }

      insert_element_at(node, index, value);
      ++node->size;
      ++element_count;
      return iterator(node, index, this);
    } else {

      NodePointer new_node = create_node();
      new_node->next = node->next;
      if (node->next) {
        node->next->prev = new_node;
      }
      new_node->prev = node;
      node->next = new_node;

      if (node == tail) {
        tail = new_node;
      }

      size_type mid = NodeMaxSize / 2;

      for (size_type i = 0; i < NodeMaxSize - mid; ++i) {
        T *src = node->get_element(mid + i);

        std::allocator_traits<Allocator>::construct(
            get_allocator_ref(), new_node->get_element(i), *src);

        std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
      }

      new_node->size = NodeMaxSize - mid;
      node->size = mid;

      if (index < mid) {

        for (size_type i = node->size; i > index; --i) {
          T *dest = node->get_element(i);
          T *src = node->get_element(i - 1);

          std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                      *src);

          std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
        }

        insert_element_at(node, index, value);
        ++node->size;
        ++element_count;
        return iterator(node, index, this);
      } else {

        index -= mid;
        for (size_type i = new_node->size; i > index; --i) {
          T *dest = new_node->get_element(i);
          T *src = new_node->get_element(i - 1);

          std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                      *src);

          std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
        }

        insert_element_at(new_node, index, value);
        ++new_node->size;
        ++element_count;
        return iterator(new_node, index, this);
      }
    }
  }

  iterator insert(const_iterator pos, size_type count, const T &value) {
    if (count == 0)
      return iterator(pos.node, pos.index, pos.list);

    if (pos == cbegin()) {
      for (size_type i = 0; i < count; ++i) {
        push_front(value);
      }
      return begin();
    }

    if (pos == cend()) {
      iterator result = end();
      for (size_type i = 0; i < count; ++i) {
        push_back(value);
        if (i == 0) {
          result = iterator(tail, tail->size - 1, this);
        }
      }
      return result;
    }

    const_iterator original_pos = pos;

    iterator result = insert(pos, value);

    for (size_type i = 1; i < count; ++i) {
      pos = const_iterator(result.node, result.index + 1, result.list);
      insert(pos, value);
    }

    return result;
  }

  iterator erase(const_iterator pos) {
    if (pos == cend() || empty())
      return end();

    NodePointer node = pos.node;
    size_type index = pos.index;

    destroy_element_at(node, index);

    for (size_type i = index; i < node->size - 1; ++i) {
      T *dest = node->get_element(i);
      T *src = node->get_element(i + 1);

      std::allocator_traits<Allocator>::construct(get_allocator_ref(), dest,
                                                  *src);

      std::allocator_traits<Allocator>::destroy(get_allocator_ref(), src);
    }

    --node->size;
    --element_count;

    if (node->size == 0) {

      if (node == head && node == tail) {
        destroy_node(node);
        head = tail = nullptr;
        return end();
      } else if (node == head) {
        head = head->next;
        head->prev = nullptr;
        NodePointer to_delete = node;
        destroy_node(to_delete);
        return begin();
      } else if (node == tail) {
        tail = tail->prev;
        tail->next = nullptr;
        NodePointer to_delete = node;
        destroy_node(to_delete);
        return end();
      } else {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        NodePointer next_node = node->next;
        destroy_node(node);
        return iterator(next_node, 0, pos.list);
      }
    } else if (index == node->size) {

      if (node->next) {
        return iterator(node->next, 0, pos.list);
      } else {
        return end();
      }
    } else {

      return iterator(node, index, pos.list);
    }
  }

  iterator erase(const_iterator first, const_iterator last) {
    if (first == last) {
      return iterator(first.node, first.index, first.list);
    }

    NodePointer last_node = last.node;
    size_type last_index = last.index;

    NodePointer curr_node = first.node;
    size_type curr_index = first.index;

    while (curr_node != last_node || curr_index != last_index) {

      iterator next = erase(const_iterator(curr_node, curr_index, first.list));

      curr_node = next.node;
      curr_index = next.index;
    }

    return iterator(last_node, last_index, first.list);
  }

  void clear() {
    while (!empty()) {
      pop_front();
    }
  }

  void swap(unrolled_list &other) noexcept(
      std::allocator_traits<NodeAllocator>::is_always_equal::value) {
    using std::swap;
    swap(head, other.head);
    swap(tail, other.tail);
    swap(element_count, other.element_count);

    if (std::allocator_traits<
            NodeAllocator>::propagate_on_container_swap::value) {
      swap(node_alloc, other.node_alloc);
    }
  }

  bool operator==(const unrolled_list &other) const {
    if (size() != other.size())
      return false;

    auto it1 = begin();
    auto it2 = other.begin();

    while (it1 != end()) {
      if (*it1 != *it2)
        return false;
      ++it1;
      ++it2;
    }

    return true;
  }

  bool operator!=(const unrolled_list &other) const {
    return !(*this == other);
  }

  allocator_type get_allocator() const { return allocator_type(node_alloc); }

private:
  NodePointer head;
  NodePointer tail;
  size_type element_count;
  NodeAllocator node_alloc;

  allocator_type &get_allocator_ref() {
    return *reinterpret_cast<allocator_type *>(&node_alloc);
  }

  NodePointer create_node() {
    NodePointer new_node = node_alloc.allocate(1);
    std::allocator_traits<NodeAllocator>::construct(node_alloc, new_node);
    return new_node;
  }

  void destroy_node(NodePointer node) {

    for (size_type i = 0; i < node->size; ++i) {
      destroy_element_at(node, i);
    }
    std::allocator_traits<NodeAllocator>::destroy(node_alloc, node);
    node_alloc.deallocate(node, 1);
  }
};
