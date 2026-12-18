#include <gtest/gtest.h>
#include <unrolled_list.h>

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <memory_resource>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>

TEST(UnrolledListBoundary, SinglePassInput) {
  std::istringstream input("2 3 5 7");
  using Input = std::istream_iterator<int>;
  unrolled_list<int, 2> list{Input(input), Input()};
  EXPECT_EQ(std::vector<int>(list.begin(), list.end()),
            (std::vector{2, 3, 5, 7}));
}

TEST(UnrolledListBoundary, PreservesFollowingElementsOnRangeErase) {
  unrolled_list<int, 4> list{1, 2, 3, 4, 5, 6};
  auto it = list.erase(std::next(list.begin()), std::next(list.begin(), 3));
  ASSERT_NE(it, list.end());
  EXPECT_EQ(*it, 4);
  EXPECT_EQ(std::vector<int>(list.begin(), list.end()),
            (std::vector{1, 4, 5, 6}));
  EXPECT_EQ(list.erase(list.begin(), list.end()), list.end());
  EXPECT_TRUE(list.empty());
}

TEST(UnrolledListBoundary, OveralignedElements) {
  struct alignas(128) Item {
    int value;
  };
  unrolled_list<Item, 3> list;
  for (int i = 0; i < 10; ++i) {
    list.push_back(Item{i});
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(&list.back()) % alignof(Item), 0);
    EXPECT_EQ(list.back().value, i);
  }
}

struct Tracked {
  inline static int live = 0;
  inline static int copies = -1;
  int value;

  explicit Tracked(int n) : value(n) { ++live; }
  Tracked(const Tracked& other) : value(other.value) {
    if (copies == 0) throw std::runtime_error("copy failed");
    if (copies > 0) --copies;
    ++live;
  }
  ~Tracked() { --live; }
};

TEST(UnrolledListBoundary, FailedInsertionPreservesAllElements) {
  {
    unrolled_list<Tracked, 3> list;
    for (int i = 1; i <= 3; ++i) list.push_back(Tracked(i));
    Tracked::copies = 1;
    EXPECT_THROW(list.insert(std::next(list.begin()), 3, list.back()),
                 std::runtime_error);
    Tracked::copies = -1;
    ASSERT_EQ(list.size(), 3);
    int expected = 1;
    for (const auto& item : list) EXPECT_EQ(item.value, expected++);
    EXPECT_EQ(Tracked::live, 3);
    Tracked::copies = 0;
    EXPECT_THROW(list.push_back(list.front()), std::runtime_error);
    EXPECT_EQ(list.back().value, 3);
    list.pop_front();
    list.clear();
    Tracked::copies = -1;
  }
  EXPECT_EQ(Tracked::live, 0);
}

TEST(UnrolledListBoundary, ConstructorUnwindsAllNodes) {
  Tracked value(1);
  Tracked::copies = 4;
  using List = unrolled_list<Tracked, 2>;
  EXPECT_THROW(List(10u, value), std::runtime_error);
  Tracked::copies = -1;
  EXPECT_EQ(Tracked::live, 1);
}

template <std::size_t Capacity>
void compareWithVector() {
  std::mt19937 rng(1701 + Capacity);
  unrolled_list<int, Capacity> list;
  std::vector<int> reference;
  for (int step = 0; step < 2000; ++step) {
    SCOPED_TRACE(step);
    auto pos = rng() % (reference.size() + 1);
    auto item = std::next(list.begin(), pos);
    int value = static_cast<int>(rng() % 8);
    switch (rng() % 7) {
    case 0:
      list.push_back(value);
      reference.push_back(value);
      break;
    case 1:
      list.push_front(value);
      reference.insert(reference.begin(), value);
      break;
    case 2:
      if (!reference.empty()) {
        list.pop_front();
        reference.erase(reference.begin());
      }
      break;
    case 3:
      if (!reference.empty()) {
        list.pop_back();
        reference.pop_back();
      }
      break;
    case 4: {
      auto count = rng() % 6;
      auto result = list.insert(item, count, value);
      reference.insert(reference.begin() + pos, count, value);
      ASSERT_EQ(result, std::next(list.begin(), pos));
      break;
    }
    case 5: {
      auto stop = pos + rng() % (reference.size() - pos + 1);
      auto result = list.erase(item, std::next(list.begin(), stop));
      reference.erase(reference.begin() + pos, reference.begin() + stop);
      ASSERT_EQ(result, std::next(list.begin(), pos));
      break;
    }
    default:
      if (!reference.empty()) {
        value = reference.back();
        auto result = list.insert(item, list.back());
        reference.insert(reference.begin() + pos, value);
        ASSERT_EQ(result, std::next(list.begin(), pos));
      }
    }
    ASSERT_EQ(list.size(), reference.size());
    ASSERT_TRUE(std::equal(list.cbegin(), list.cend(),
                           reference.cbegin(), reference.cend()));
    ASSERT_TRUE(std::equal(list.crbegin(), list.crend(),
                           reference.crbegin(), reference.crend()));
  }
}

TEST(UnrolledListBoundary, MatchesVectorAcrossBlockSizes) {
  compareWithVector<1>();
  compareWithVector<2>();
  compareWithVector<3>();
  compareWithVector<8>();
}

TEST(UnrolledListBoundary, NumericCountAndMoveOnlyValues) {
  unrolled_list<int, 1> repeated(4, 9);
  EXPECT_EQ(repeated.size(), 4);
  EXPECT_EQ(repeated.back(), 9);
  unrolled_list<std::unique_ptr<int>, 2> list;
  list.push_front(std::make_unique<int>(1));
  list.push_back(std::make_unique<int>(3));
  auto middle = list.insert(std::next(list.begin()), std::make_unique<int>(2));
  EXPECT_EQ(**middle, 2);
  EXPECT_EQ(*list.front(), 1);
  EXPECT_EQ(*list.back(), 3);
}

TEST(UnrolledListBoundary, IteratorSurvivesEndpointChangesAndSwap) {
  using List = unrolled_list<int, 4>;
  static_assert(std::bidirectional_iterator<List::iterator>);
  static_assert(std::bidirectional_iterator<List::const_iterator>);
  List list{1, 2};
  List empty;
  auto it = list.begin();
  list.push_front(0);
  list.push_back(3);
  EXPECT_EQ(*it, 1);
  swap(list, empty);
  EXPECT_EQ(it, std::next(empty.cbegin()));
  EXPECT_EQ(std::next(it, 3), empty.cend());
  EXPECT_EQ(std::prev(empty.end(), 4), empty.begin());
  EXPECT_TRUE(list.empty());
}

TEST(UnrolledListBoundary, StatefulAllocatorFollowsItsOwnNodes) {
  using Alloc = std::pmr::polymorphic_allocator<int>;
  using List = unrolled_list<int, 2, Alloc>;
  std::pmr::monotonic_buffer_resource first;
  std::pmr::monotonic_buffer_resource second;
  List a({1, 2, 3}, Alloc(&first));
  List b({4, 5}, Alloc(&second));
  b = a;
  EXPECT_EQ(b.get_allocator().resource(), &second);
  EXPECT_EQ(b, a);
  b = std::move(a);
  EXPECT_TRUE(a.empty());
  EXPECT_EQ(b.get_allocator().resource(), &second);
  auto it = b.insert(std::next(b.begin()), {7, 8});
  EXPECT_EQ(*it, 7);
  EXPECT_EQ(std::vector<int>(b.begin(), b.end()), (std::vector{1, 7, 8, 2, 3}));
  List c(std::move(b));
  EXPECT_TRUE(b.empty());
  EXPECT_EQ(c.get_allocator().resource(), &second);
  EXPECT_EQ(c.size(), 5);
}

TEST(UnrolledListBoundary, SplitRollsBackWhenCopyingSuffixFails) {
  unrolled_list<Tracked, 3> list;
  for (int i = 0; i < 3; ++i) list.push_back(Tracked(i));
  Tracked::copies = 2;
  EXPECT_THROW(list.insert(std::next(list.begin()), list.back()),
               std::runtime_error);
  Tracked::copies = -1;
  ASSERT_EQ(list.size(), 3);
  EXPECT_EQ(Tracked::live, 3);
  int expected = 0;
  for (const auto& value : list) EXPECT_EQ(value.value, expected++);
}
