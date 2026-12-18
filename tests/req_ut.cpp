#include <algorithm>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <list>
#include <numeric>
#include <string>
#include <unrolled_list.h>

TEST(UnrolledListNodeTest, EmptyNodesRemoval) {
  unrolled_list<int, 3> ul;

  for (int i = 0; i < 9; ++i) {
    ul.push_back(i);
  }

  ASSERT_EQ(ul.size(), 9);

  while (!ul.empty()) {
    ul.pop_front();
  }

  ASSERT_TRUE(ul.empty());

  for (int i = 0; i < 5; ++i) {
    ul.push_back(i * 10);
  }

  ASSERT_EQ(ul.size(), 5);

  auto it = ul.begin();
  for (int i = 0; i < 5; ++i) {
    ASSERT_EQ(*it, i * 10);
    ++it;
  }
}

TEST(UnrolledListEdgeCaseTest, InsertInMiddle) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 8; ++i) {
    ul.push_back(i * 10);
  }

  auto middle = ul.begin();
  std::advance(middle, 4);

  auto inserted = ul.insert(middle, 35);

  ASSERT_EQ(*inserted, 35);
  ASSERT_EQ(ul.size(), 9);

  std::vector<int> expected = {0, 10, 20, 30, 35, 40, 50, 60, 70};
  auto it = ul.begin();
  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(*it, expected[i]);
    ++it;
  }
}

TEST(UnrolledListComplexTypeTest, StringStorage) {
  unrolled_list<std::string, 5> ul;

  std::vector<std::string> test_strings = {"Hello", "World", "This", "Is",
                                           "Lucky", "fas",   "dsas", "aba"};

  for (const auto &s : test_strings) {
    ul.push_back(s);
  }

  ASSERT_EQ(ul.size(), test_strings.size());

  auto it = ul.begin();
  for (const auto &s : test_strings) {
    ASSERT_EQ(*it, s);
    ++it;
  }

  auto modify_it = ul.begin();
  std::advance(modify_it, 3);
  *modify_it = "Modified";

  it = ul.begin();
  for (size_t i = 0; i < test_strings.size(); ++i) {
    if (i == 3) {
      ASSERT_EQ(*it, "Modified");
    } else {
      ASSERT_EQ(*it, test_strings[i]);
    }
    ++it;
  }
}

TEST(UnrolledListIteratorTest, IteratorStab) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 10; ++i) {
    ul.push_back(i);
  }

  auto it3 = ul.begin();
  std::advance(it3, 3);
  auto it7 = ul.begin();
  std::advance(it7, 7);

  int val3 = *it3;
  int val7 = *it7;

  ul.push_front(-1);

  ASSERT_EQ(*it3, val3);
  ASSERT_EQ(*it7, val7);

  ul.push_back(100);

  ASSERT_EQ(*it3, val3);
  ASSERT_EQ(*it7, val7);
}

TEST(UnrolledListSwapTest, SwapFunctional) {
  unrolled_list<int, 5> ul1;
  unrolled_list<int, 5> ul2;

  for (int i = 0; i < 10; ++i) {
    ul1.push_back(i);
  }

  for (int i = 20; i < 25; ++i) {
    ul2.push_back(i);
  }

  size_t size1 = ul1.size();
  size_t size2 = ul2.size();

  int first1 = ul1.front();
  int first2 = ul2.front();

  ul1.swap(ul2);

  ASSERT_EQ(ul1.size(), size2);
  ASSERT_EQ(ul2.size(), size1);

  ASSERT_EQ(ul1.front(), first2);
  ASSERT_EQ(ul2.front(), first1);

  auto it1 = ul1.begin();
  for (int i = 20; i < 25; ++i) {
    ASSERT_EQ(*it1, i);
    ++it1;
  }

  auto it2 = ul2.begin();
  for (int i = 0; i < 10; ++i) {
    ASSERT_EQ(*it2, i);
    ++it2;
  }
}

TEST(UnrolledListReverseIteratorTest, ReverseIteration) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 10; ++i) {
    ul.push_back(i);
  }

  std::vector<int> expected;
  for (int i = 9; i >= 0; --i) {
    expected.push_back(i);
  }

  auto it = ul.rbegin();
  for (auto val : expected) {
    ASSERT_EQ(*it, val);
    ++it;
  }
}

TEST(UnrolledListCopyTest, CopyConstructor) {
  unrolled_list<int, 3> original;

  for (int i = 0; i < 10; ++i) {
    original.push_back(i);
  }

  unrolled_list<int, 3> copy(original);

  ASSERT_EQ(copy.size(), original.size());

  auto it1 = original.begin();
  auto it2 = copy.begin();

  while (it1 != original.end()) {
    ASSERT_EQ(*it1, *it2);
    ++it1;
    ++it2;
  }

  copy.push_back(100);
  ASSERT_EQ(copy.size(), original.size() + 1);
  ASSERT_EQ(copy.back(), 100);
  ASSERT_EQ(original.back(), 9);
}

TEST(UnrolledListAssignmentTest, AssignmentOperator) {
  unrolled_list<int, 3> list1;
  unrolled_list<int, 3> list2;

  for (int i = 0; i < 5; ++i) {
    list1.push_back(i);
  }

  for (int i = 10; i < 15; ++i) {
    list2.push_back(i);
  }

  list2 = list1;

  ASSERT_EQ(list2.size(), list1.size());

  auto it1 = list1.begin();
  auto it2 = list2.begin();

  while (it1 != list1.end()) {
    ASSERT_EQ(*it1, *it2);
    ++it1;
    ++it2;
  }
}

TEST(UnrolledListInitializerListTest, InitializerListConstructor) {
  unrolled_list<int, 4> ul = {1, 2, 3, 4, 5};

  ASSERT_EQ(ul.size(), 5);

  std::vector<int> expected = {1, 2, 3, 4, 5};
  auto it = ul.begin();

  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(*it, expected[i]);
    ++it;
  }
}

TEST(UnrolledListInitializerListTest, AssignmentFromInitializerList) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 10; ++i) {
    ul.push_back(i);
  }

  ul = {5, 6, 7, 8};

  ASSERT_EQ(ul.size(), 4);

  std::vector<int> expected = {5, 6, 7, 8};
  auto it = ul.begin();

  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(*it, expected[i]);
    ++it;
  }
}

TEST(UnrolledListCountInsertTest, InsertMultipleElements) {
  unrolled_list<int, 3> ul;

  for (int i = 0; i < 5; ++i) {
    ul.push_back(i * 10);
  }

  auto pos = ul.begin();
  std::advance(pos, 2);

  auto it = ul.insert(pos, 3, 42);

  ASSERT_EQ(*it, 42);
  ASSERT_EQ(ul.size(), 8);

  std::vector<int> expected = {0, 10, 42, 42, 42, 20, 30, 40};
  auto ul_it = ul.begin();

  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(*ul_it, expected[i]);
    ++ul_it;
  }
}

TEST(UnrolledListNodeSplittingTest, ComplexSplit) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 4; ++i) {
    ul.push_back(i);
  }

  ul.push_back(4);
  ASSERT_EQ(ul.size(), 5);

  auto it = ul.begin();
  for (int i = 0; i < 5; ++i) {
    ASSERT_EQ(*it, i);
    ++it;
  }

  ul.insert(ul.begin(), 3, 100);
  ASSERT_EQ(ul.size(), 8);

  it = ul.begin();
  std::advance(it, 4);
  ul.insert(it, 3, 200);
  ASSERT_EQ(ul.size(), 11);

  std::vector<int> expected = {100, 100, 100, 0, 200, 200, 200, 1, 2, 3, 4};
  it = ul.begin();
  for (size_t i = 0; i < expected.size(); ++i) {
    ASSERT_EQ(*it, expected[i]);
    ++it;
  }
}

TEST(UnrolledListComparisonTest, EqualityOperator) {
  unrolled_list<int, 5> list1;
  unrolled_list<int, 5> list2;

  for (int i = 0; i < 10; ++i) {
    list1.push_back(i);
    list2.push_back(i);
  }

  ASSERT_TRUE(list1 == list2);
  ASSERT_FALSE(list1 != list2);

  list2.back() = 100;
  ASSERT_FALSE(list1 == list2);
  ASSERT_TRUE(list1 != list2);

  list2 = list1;
  ASSERT_TRUE(list1 == list2);

  list2.push_back(42);
  ASSERT_FALSE(list1 == list2);
}

TEST(UnrolledListConstIteratorTest, ConstIteratorUsage) {
  unrolled_list<int, 4> ul;

  for (int i = 0; i < 10; ++i) {
    ul.push_back(i);
  }

  const unrolled_list<int, 4> &const_ul = ul;

  auto it = const_ul.cbegin();
  for (int i = 0; i < 10; ++i) {
    ASSERT_EQ(*it, i);
    ++it;
  }
  ASSERT_EQ(it, const_ul.cend());

  auto rit = const_ul.crbegin();
  for (int i = 9; i >= 0; --i) {
    ASSERT_EQ(*rit, i);
    ++rit;
  }
  ASSERT_EQ(rit, const_ul.crend());
}
