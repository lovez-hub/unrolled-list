#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

template <typename T, std::size_t NodeMaxSize = 10,
          typename Allocator = std::allocator<T>>
class unrolled_list {
  static_assert(NodeMaxSize > 0);

  using Index = std::conditional_t<NodeMaxSize <= UINT8_MAX, std::uint8_t,
                std::conditional_t<NodeMaxSize <= UINT16_MAX, std::uint16_t,
                                   std::size_t>>;
  static constexpr Index none = NodeMaxSize;

  struct Link {
    Link *prev = this;
    Link *next = this;
    Index first = none;
    Index last = none;
  };

  union Slot {
    T value;
    Slot() noexcept {}
    ~Slot() {}
  };

  struct Node : Link {
    Slot slots[NodeMaxSize];
    Index before[NodeMaxSize];
    Index after[NodeMaxSize];
    Index free = 0;

    Node() noexcept {
      for (std::size_t i = 0; i < NodeMaxSize; ++i)
        after[i] = static_cast<Index>(i + 1);
    }

    T *at(Index i) noexcept { return std::addressof(slots[i].value); }

    void join(Index left, Index right) noexcept {
      if (left == none)
        this->first = right;
      else
        after[left] = right;
      if (right == none)
        this->last = left;
      else
        before[right] = left;
    }
  };

  using Traits = std::allocator_traits<Allocator>;
  using NodeAllocator = typename Traits::template rebind_alloc<Node>;
  using NodeTraits = std::allocator_traits<NodeAllocator>;

public:
  using value_type = T;
  using reference = T &;
  using const_reference = const T &;
  using pointer = typename Traits::pointer;
  using const_pointer = typename Traits::const_pointer;
  using difference_type = std::ptrdiff_t;
  using size_type = std::size_t;
  using allocator_type = Allocator;

  template <bool Constant>
  class basic_iterator {
    friend class unrolled_list;
    template <bool> friend class basic_iterator;

    Link *link = nullptr;
    Index slot = none;

    basic_iterator(Link *node, Index index) noexcept : link(node), slot(index) {}

  public:
    using difference_type = std::ptrdiff_t;
    using value_type = T;
    using pointer = std::conditional_t<Constant, const T *, T *>;
    using reference = std::conditional_t<Constant, const T &, T &>;
    using iterator_category = std::bidirectional_iterator_tag;

    basic_iterator() = default;

    template <bool Other> requires (Constant && !Other)
    basic_iterator(const basic_iterator<Other> &it) noexcept
        : link(it.link), slot(it.slot) {}

    reference operator*() const { return *operator->(); }

    pointer operator->() const {
      if (slot == none)
        throw std::out_of_range("Cannot dereference end iterator");
      return static_cast<Node *>(link)->at(slot);
    }

    basic_iterator &operator++() noexcept {
      if (slot == none) return *this;
      slot = static_cast<Node *>(link)->after[slot];
      if (slot == none) {
        link = link->next;
        slot = link->first;
      }
      return *this;
    }

    basic_iterator operator++(int) noexcept {
      auto old = *this;
      ++*this;
      return old;
    }

    basic_iterator &operator--() noexcept {
      if (!link) return *this;
      if (slot != none) slot = static_cast<Node *>(link)->before[slot];
      if (slot == none) {
        link = link->prev;
        slot = link->last;
      }
      return *this;
    }

    basic_iterator operator--(int) noexcept {
      auto old = *this;
      --*this;
      return old;
    }

    template <bool Other>
    bool operator==(const basic_iterator<Other> &other) const noexcept {
      return link == other.link && slot == other.slot;
    }
  };

  using iterator = basic_iterator<false>;
  using const_iterator = basic_iterator<true>;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  unrolled_list() = default;
  explicit unrolled_list(const Allocator &alloc) : alloc_(alloc) {}

  template <std::input_iterator InputIt>
  unrolled_list(InputIt first, InputIt last, const Allocator &alloc = Allocator())
      : unrolled_list(alloc) {
    for (; first != last; ++first) push_back(*first);
  }

  unrolled_list(size_type count, const T &value, const Allocator &alloc = Allocator())
      : unrolled_list(alloc) {
    for (size_type i = 0; i < count; ++i) push_back(value);
  }

  explicit unrolled_list(size_type count, const Allocator &alloc = Allocator())
      : unrolled_list(alloc) {
    for (size_type i = 0; i < count; ++i) emplace_at(end());
  }

  unrolled_list(std::initializer_list<T> init, const Allocator &alloc = Allocator())
      : unrolled_list(init.begin(), init.end(), alloc) {}

  unrolled_list(const unrolled_list &other)
      : unrolled_list(other, Traits::select_on_container_copy_construction(other.alloc_)) {}

  unrolled_list(const unrolled_list &other, const Allocator &alloc)
      : unrolled_list(other.begin(), other.end(), alloc) {}

  unrolled_list(unrolled_list &&other) noexcept(std::is_nothrow_move_constructible_v<Allocator>)
      : alloc_(std::move(other.alloc_)) {
    take_before(&root_, other);
  }

  unrolled_list(unrolled_list &&other, const Allocator &alloc)
      : unrolled_list(alloc) {
    if (alloc_ == other.alloc_) {
      take_before(&root_, other);
    } else {
      for (auto &value : other) push_back(std::move(value));
      other.clear();
    }
  }

  ~unrolled_list() { clear(); }

  unrolled_list &operator=(const unrolled_list &other) {
    if (this == &other) return *this;
    if constexpr (Traits::propagate_on_container_copy_assignment::value) {
      unrolled_list copy(other, other.alloc_);
      clear();
      alloc_ = other.alloc_;
      take_before(&root_, copy);
    } else {
      assign(other.begin(), other.end());
    }
    return *this;
  }

  unrolled_list &operator=(unrolled_list &&other) noexcept(
      Traits::propagate_on_container_move_assignment::value ||
      Traits::is_always_equal::value) {
    if (this == &other) return *this;
    if constexpr (Traits::propagate_on_container_move_assignment::value) {
      clear();
      alloc_ = std::move(other.alloc_);
      take_before(&root_, other);
    } else if (alloc_ == other.alloc_) {
      clear();
      take_before(&root_, other);
    } else {
      unrolled_list moved(std::move(other), alloc_);
      swap_links(moved);
    }
    return *this;
  }

  unrolled_list &operator=(std::initializer_list<T> init) {
    assign(init.begin(), init.end());
    return *this;
  }

  template <std::input_iterator InputIt>
  void assign(InputIt first, InputIt last) {
    unrolled_list replacement(first, last, alloc_);
    swap_links(replacement);
  }

  void assign(size_type count, const T &value) {
    unrolled_list replacement(count, value, alloc_);
    swap_links(replacement);
  }

  void assign(std::initializer_list<T> values) { assign(values.begin(), values.end()); }

  allocator_type get_allocator() const noexcept { return alloc_; }
  iterator begin() noexcept { return {root_.next, root_.next->first}; }
  const_iterator begin() const noexcept { return {root_.next, root_.next->first}; }
  const_iterator cbegin() const noexcept { return begin(); }
  iterator end() noexcept { return {&root_, none}; }
  const_iterator end() const noexcept { return {&root_, none}; }
  const_iterator cend() const noexcept { return end(); }
  reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
  const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
  const_reverse_iterator crbegin() const noexcept { return rbegin(); }
  reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
  const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
  const_reverse_iterator crend() const noexcept { return rend(); }

  bool empty() const noexcept { return size_ == 0; }
  size_type size() const noexcept { return size_; }
  size_type max_size() const noexcept {
    return std::min<size_type>(Traits::max_size(alloc_),
                               std::numeric_limits<difference_type>::max());
  }

  reference front() { return *begin(); }
  const_reference front() const { return *begin(); }
  reference back() { return *std::prev(end()); }
  const_reference back() const { return *std::prev(end()); }

  void push_front(const T &value) { emplace_at(begin(), value); }
  void push_front(T &&value) { emplace_at(begin(), std::move(value)); }
  void push_back(const T &value) { emplace_at(end(), value); }
  void push_back(T &&value) { emplace_at(end(), std::move(value)); }
  void pop_front() noexcept { if (!empty()) erase(begin()); }
  void pop_back() noexcept { if (!empty()) erase(std::prev(end())); }

  iterator insert(const_iterator pos, const T &value) {
    return emplace_at(pos, value);
  }

  iterator insert(const_iterator pos, T &&value) {
    return emplace_at(pos, std::move(value));
  }

  iterator insert(const_iterator pos, size_type count, const T &value) {
    unrolled_list added(count, value, alloc_);
    return splice(pos, added);
  }

  template <std::input_iterator InputIt>
  iterator insert(const_iterator pos, InputIt first, InputIt last) {
    unrolled_list added(first, last, alloc_);
    return splice(pos, added);
  }

  iterator insert(const_iterator pos, std::initializer_list<T> values) {
    return insert(pos, values.begin(), values.end());
  }

  iterator erase(const_iterator pos) noexcept {
    if (pos == end()) return end();
    auto *node = static_cast<Node *>(pos.link);
    iterator next(node, pos.slot);
    ++next;
    Traits::destroy(alloc_, node->at(pos.slot));
    node->join(node->before[pos.slot], node->after[pos.slot]);
    node->after[pos.slot] = node->free;
    node->free = pos.slot;
    --size_;
    if (node->first == none) {
      connect(node->prev, node->next);
      destroy_node(node);
    }
    return next;
  }

  iterator erase(const_iterator first, const_iterator last) noexcept {
    while (first != last) first = erase(first);
    return {last.link, last.slot};
  }

  void clear() noexcept {
    while (!empty()) pop_back();
  }

  void swap(unrolled_list &other) noexcept(
      Traits::propagate_on_container_swap::value || Traits::is_always_equal::value) {
    if (this == &other) return;
    if constexpr (Traits::propagate_on_container_swap::value) {
      using std::swap;
      swap(alloc_, other.alloc_);
    } else if constexpr (!Traits::is_always_equal::value) {
      if (alloc_ != other.alloc_)
        throw std::invalid_argument("Cannot swap unequal allocators");
    }
    swap_links(other);
  }

  friend void swap(unrolled_list &a, unrolled_list &b) noexcept(noexcept(a.swap(b))) {
    a.swap(b);
  }

  bool operator==(const unrolled_list &other) const {
    return size_ == other.size_ && std::equal(begin(), end(), other.begin());
  }

private:
  mutable Link root_;
  size_type size_ = 0;
  [[no_unique_address]] Allocator alloc_{};

  static void connect(Link *left, Link *right) noexcept {
    left->next = right;
    right->prev = left;
  }

  void take_before(Link *position, unrolled_list &other) noexcept {
    if (other.empty()) return;
    connect(position->prev, other.root_.next);
    connect(other.root_.prev, position);
    size_ += other.size_;
    connect(&other.root_, &other.root_);
    other.size_ = 0;
  }

  void restore_ends() noexcept {
    if (empty()) {
      connect(&root_, &root_);
    } else {
      root_.next->prev = &root_;
      root_.prev->next = &root_;
    }
  }

  void swap_links(unrolled_list &other) noexcept {
    using std::swap;
    swap(root_.prev, other.root_.prev);
    swap(root_.next, other.root_.next);
    swap(size_, other.size_);
    restore_ends();
    other.restore_ends();
  }

  Node *create_node() {
    NodeAllocator nodes(alloc_);
    auto *node = NodeTraits::allocate(nodes, 1);
    try {
      NodeTraits::construct(nodes, node);
    } catch (...) {
      NodeTraits::deallocate(nodes, node, 1);
      throw;
    }
    return node;
  }

  void destroy_node(Node *node) noexcept {
    NodeAllocator nodes(alloc_);
    NodeTraits::destroy(nodes, node);
    NodeTraits::deallocate(nodes, node, 1);
  }

  template <typename... Args>
  iterator construct(Node *node, Index right, Args &&...args) {
    const Index slot = node->free;
    const Index left = right == none ? node->last : node->before[right];
    Traits::construct(alloc_, node->at(slot), std::forward<Args>(args)...);
    node->free = node->after[slot];
    node->join(left, slot);
    node->join(slot, right);
    ++size_;
    return {node, slot};
  }

  template <typename... Args>
  iterator emplace_at(const_iterator pos, Args &&...args) {
    if (pos.link != &root_) {
      auto *current = static_cast<Node *>(pos.link);
      if (current->free != none)
        return construct(current, pos.slot, std::forward<Args>(args)...);
    }

    if (pos.slot != pos.link->first) {
      unrolled_list added(alloc_);
      added.emplace_at(added.end(), std::forward<Args>(args)...);
      return splice(pos, added);
    }

    if (pos.link->prev != &root_) {
      auto *prev = static_cast<Node *>(pos.link->prev);
      if (prev->free != none)
        return construct(prev, none, std::forward<Args>(args)...);
    }

    auto *node = create_node();
    try {
      auto result = construct(node, none, std::forward<Args>(args)...);
      connect(pos.link->prev, node);
      connect(node, pos.link);
      return result;
    } catch (...) {
      destroy_node(node);
      throw;
    }
  }

  iterator splice(const_iterator pos, unrolled_list &added) {
    if (added.empty()) return {pos.link, pos.slot};
    auto result = added.begin();
    Link *right = pos.link;
    if (pos.slot != right->first) {
      auto first = iterator(right, pos.slot);
      auto finish = iterator(right->next, right->next->first);
      unrolled_list suffix(alloc_);
      for (auto it = first; it != finish; ++it)
        suffix.push_back(std::move_if_noexcept(*it));
      erase(first, finish);
      added.take_before(&added.root_, suffix);
      right = finish.link;
    }
    take_before(right, added);
    return result;
  }
};
