#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

import maboroutu.slot_list;
import maboroutu.inode;

namespace {

using maboroutu::basic_slot_list;
using maboroutu::inplace_slot_list;

enum class list_b : std::size_t {};

using list_a = inplace_slot_list<int, 8>;
using list_ab = inplace_slot_list<int, 8, list_b>;
using list_4 = inplace_slot_list<int, 4>;

struct make_deque {
   template <class T> using type = std::deque<T>;
};
using deque_list = basic_slot_list<int, make_deque, maboroutu::make_inode<int>>;

template <class L> auto npos_of() -> typename L::default_eindex {
   return static_cast<typename L::default_eindex>(L::npos);
}

// 前方走査の結果を vector へ集める。
template <class E, class L> auto collect(L &list) {
   std::vector<int> ret;
   for (auto it = list.template begin<E>(); it != list.template end<E>();
        ++it) {
      ret.push_back(*it);
   }
   return ret;
}
template <class L> auto collect(L &list) {
   return collect<typename L::default_eindex>(list);
}
template <class E, class L> auto collect_reverse(L &list) {
   std::vector<int> ret;
   for (auto it = list.template rbegin<E>(); it != list.template rend<E>();
        ++it) {
      ret.push_back(*it);
   }
   return ret;
}
template <class L> auto collect_reverse(L &list) {
   return collect_reverse<typename L::default_eindex>(list);
}

using ints = std::vector<int>;

} // namespace

// ---------------------------------------------------------------------------
// 基本状態
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, fresh_list_is_empty) {
   list_a list;
   EXPECT_EQ(list.size(), 0u);
   EXPECT_EQ(list.all_size(), 0u);
   EXPECT_TRUE(list.empty());
   EXPECT_TRUE(list.begin() == list.end());
   EXPECT_TRUE(list.rbegin() == list.rend());
}

TEST(MaboroutuSlotList, fresh_deque_list_is_empty) {
   deque_list list;
   EXPECT_TRUE(list.empty());
   EXPECT_TRUE(list.begin() == list.end());
}

TEST(MaboroutuSlotList, max_size) {
   list_a list;
   EXPECT_EQ(list.max_size(), 8u);
   deque_list dq;
   EXPECT_EQ(dq.max_size(), std::numeric_limits<std::size_t>::max() - 1);
}

// ---------------------------------------------------------------------------
// 追加・削除
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, push_back_keeps_order) {
   list_a list;
   list.push_back(1);
   list.push_back(2);
   list.push_back(3);
   EXPECT_EQ(collect(list), (ints{1, 2, 3}));
   EXPECT_EQ(collect_reverse(list), (ints{3, 2, 1}));
   EXPECT_EQ(list.size(), 3u);
   EXPECT_EQ(list.all_size(), 3u);
}

TEST(MaboroutuSlotList, push_front_reverses_order) {
   list_a list;
   list.push_front(1);
   list.push_front(2);
   list.push_front(3);
   EXPECT_EQ(collect(list), (ints{3, 2, 1}));
   EXPECT_EQ(collect_reverse(list), (ints{1, 2, 3}));
}

TEST(MaboroutuSlotList, mixed_push) {
   list_a list;
   list.push_back(2);
   list.push_front(1);
   list.push_back(3);
   list.push_front(0);
   EXPECT_EQ(collect(list), (ints{0, 1, 2, 3}));
}

TEST(MaboroutuSlotList, push_returns_eindex_usable_with_subscript) {
   list_a list;
   auto a = list.push_back(10);
   auto b = list.push_back(20);
   auto c = list.push_front(5);
   EXPECT_NE(a, npos_of<list_a>());
   EXPECT_EQ(list[a], 10);
   EXPECT_EQ(list[b], 20);
   EXPECT_EQ(list[c], 5);
   list[b] = 21;
   EXPECT_EQ(collect(list), (ints{5, 10, 21}));
}

TEST(MaboroutuSlotList, emplace_back_and_front) {
   inplace_slot_list<std::string, 4> list;
   list.emplace_back(3, 'x');
   list.emplace_front("head");
   auto it = list.begin();
   EXPECT_EQ(*it, "head");
   ++it;
   EXPECT_EQ(*it, "xxx");
   EXPECT_EQ(it->size(), 3u);
}

TEST(MaboroutuSlotList, pop_front_and_back) {
   list_a list;
   for (int i = 1; i <= 4; i++) {
      list.push_back(i);
   }
   list.pop_front();
   EXPECT_EQ(collect(list), (ints{2, 3, 4}));
   list.pop_back();
   EXPECT_EQ(collect(list), (ints{2, 3}));
   list.pop_back();
   list.pop_front();
   EXPECT_TRUE(list.empty());
   EXPECT_EQ(list.all_size(), 0u);
   EXPECT_TRUE(list.begin() == list.end());
}

TEST(MaboroutuSlotList, insert_before_position) {
   list_a list;
   auto a = list.push_back(1);
   auto c = list.push_back(3);
   auto b = list.insert(c, 2);
   EXPECT_EQ(list[b], 2);
   EXPECT_EQ(collect(list), (ints{1, 2, 3}));
   list.insert(a, 0); // 先頭への挿入
   EXPECT_EQ(collect(list), (ints{0, 1, 2, 3}));
   list.insert(npos_of<list_a>(), 4); // npos は末尾追加
   EXPECT_EQ(collect(list), (ints{0, 1, 2, 3, 4}));
   EXPECT_EQ(collect_reverse(list), (ints{4, 3, 2, 1, 0}));
}

TEST(MaboroutuSlotList, emplace_before_position) {
   inplace_slot_list<std::string, 4> list;
   auto a = list.emplace_back("a");
   list.emplace(a, 2, 'z');
   EXPECT_EQ(*list.begin(), "zz");
}

TEST(MaboroutuSlotList, erase_returns_next_index) {
   list_a list;
   auto a = list.push_back(1);
   auto b = list.push_back(2);
   auto c = list.push_back(3);

   EXPECT_EQ(list.erase(b), c);
   EXPECT_EQ(collect(list), (ints{1, 3}));
   EXPECT_EQ(list.erase(a), c);
   EXPECT_EQ(collect(list), (ints{3}));
   EXPECT_EQ(list.erase(c), npos_of<list_a>());
   EXPECT_TRUE(list.empty());
   EXPECT_TRUE(list.begin() == list.end());
}

TEST(MaboroutuSlotList, erase_keeps_reverse_links_consistent) {
   list_a list;
   list.push_back(1);
   auto b = list.push_back(2);
   list.push_back(3);
   list.erase(b);
   EXPECT_EQ(collect_reverse(list), (ints{3, 1}));
}

// ---------------------------------------------------------------------------
// 容量(固定長コンテナ)
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, slots_are_reused_after_erase) {
   list_4 list;
   std::vector<list_4::default_eindex> ids;
   for (int i = 0; i < 4; i++) {
      ids.push_back(list.push_back(i));
   }
   list.erase(ids[1]);
   list.erase(ids[2]);
   EXPECT_NE(list.push_back(10), npos_of<list_4>());
   EXPECT_NE(list.push_back(11), npos_of<list_4>());
   EXPECT_EQ(collect(list), (ints{0, 3, 10, 11}));
}

TEST(MaboroutuSlotList, full_list_returns_npos_and_stays_unchanged) {
   inplace_slot_list<int, 3> list;
   using E = inplace_slot_list<int, 3>::default_eindex;
   list.push_back(1);
   list.push_back(2);
   auto last = list.push_back(3);

   EXPECT_EQ(list.push_back(4), static_cast<E>(list.npos));
   EXPECT_EQ(list.push_front(4), static_cast<E>(list.npos));
   EXPECT_EQ(list.emplace_back(4), static_cast<E>(list.npos));
   EXPECT_EQ(list.insert(last, 4), static_cast<E>(list.npos));
   EXPECT_EQ(collect(list), (ints{1, 2, 3}));
   EXPECT_EQ(list.size(), 3u);

   list.pop_front();
   EXPECT_NE(list.push_back(4), static_cast<E>(list.npos));
   EXPECT_EQ(collect(list), (ints{2, 3, 4}));
}

TEST(MaboroutuSlotList, deque_backed_list_grows) {
   deque_list list;
   for (int i = 0; i < 100; i++) {
      ASSERT_NE(list.push_back(i), npos_of<deque_list>());
   }
   EXPECT_EQ(list.size(), 100u);
   int expected = 0;
   for (int value : list) {
      EXPECT_EQ(value, expected++);
   }
   EXPECT_EQ(expected, 100);

   // 解放したスロットの再利用後も順序が保たれる。
   for (int i = 0; i < 50; i++) {
      list.pop_front();
   }
   for (int i = 100; i < 150; i++) {
      ASSERT_NE(list.push_back(i), npos_of<deque_list>());
   }
   EXPECT_EQ(list.size(), 100u);
   EXPECT_EQ(collect(list).front(), 50);
   EXPECT_EQ(collect(list).back(), 149);
}

// ---------------------------------------------------------------------------
// 複数リスト・reorder・clear
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, multiple_lists_are_independent) {
   list_ab list;
   using A = list_ab::default_eindex;
   list.push_back<A>(1);
   list.push_back<list_b>(100);
   list.push_back<A>(2);
   list.push_front<list_b>(99);

   EXPECT_EQ(collect<A>(list), (ints{1, 2}));
   EXPECT_EQ(collect<list_b>(list), (ints{99, 100}));
   EXPECT_EQ(list.size<A>(), 2u);
   EXPECT_EQ(list.size<list_b>(), 2u);
   EXPECT_EQ(list.all_size(), 4u);
   EXPECT_FALSE(list.empty<A>());

   list.pop_front<list_b>();
   EXPECT_EQ(collect<list_b>(list), (ints{100}));
   EXPECT_EQ(collect<A>(list), (ints{1, 2}));
}

TEST(MaboroutuSlotList, empty_secondary_list_is_empty_initially) {
   list_ab list;
   EXPECT_TRUE(list.begin<list_b>() == list.end<list_b>());
   EXPECT_TRUE(list.empty<list_b>());
}

TEST(MaboroutuSlotList, reorder_within_list) {
   list_a list;
   auto a = list.push_back(1);
   list.push_back(2);
   auto c = list.push_back(3);
   // 末尾(3)を先頭(1)の前へ。
   auto moved = list.reorder(a, c);
   EXPECT_EQ(list[moved], 3);
   EXPECT_EQ(collect(list), (ints{3, 1, 2}));
   EXPECT_EQ(collect_reverse(list), (ints{2, 1, 3}));
   EXPECT_EQ(list.size(), 3u);
}

TEST(MaboroutuSlotList, reorder_to_end_with_npos) {
   list_a list;
   auto a = list.push_back(1);
   list.push_back(2);
   list.push_back(3);
   list.reorder(npos_of<list_a>(), a);
   EXPECT_EQ(collect(list), (ints{2, 3, 1}));
}

TEST(MaboroutuSlotList, reorder_between_lists) {
   list_ab list;
   using A = list_ab::default_eindex;
   auto a1 = list.push_back<A>(1);
   list.push_back<A>(2);
   auto b1 = list.push_back<list_b>(100);

   auto moved = list.reorder(b1, a1); // a1 を list_b の b1 の前へ
   EXPECT_EQ(list[moved], 1);
   EXPECT_EQ(collect<A>(list), (ints{2}));
   EXPECT_EQ(collect<list_b>(list), (ints{1, 100}));
   EXPECT_EQ(list.size<A>(), 1u);
   EXPECT_EQ(list.size<list_b>(), 2u);
   EXPECT_EQ(list.all_size(), 3u);
}

TEST(MaboroutuSlotList, reorder_between_lists_then_erase) {
   list_ab list;
   using A = list_ab::default_eindex;
   auto a1 = list.push_back<A>(1);
   auto moved = list.reorder(static_cast<list_b>(list.npos), a1);
   EXPECT_TRUE(list.empty<A>());
   EXPECT_EQ(list.erase(moved), static_cast<list_b>(list.npos));
   EXPECT_EQ(list.all_size(), 0u);
}

TEST(MaboroutuSlotList, clear_empties_all_lists_and_allows_reuse) {
   list_ab list;
   using A = list_ab::default_eindex;
   for (int i = 0; i < 4; i++) {
      list.push_back<A>(i);
      list.push_back<list_b>(i);
   }
   ASSERT_EQ(list.all_size(), 8u);
   list.clear();
   EXPECT_EQ(list.all_size(), 0u);
   EXPECT_TRUE(list.empty<A>());
   EXPECT_TRUE(list.empty<list_b>());
   EXPECT_TRUE(list.begin<A>() == list.end<A>());

   for (int i = 0; i < 8; i++) {
      ASSERT_NE(list.push_back<A>(i), static_cast<A>(list.npos));
   }
   EXPECT_EQ(collect<A>(list), (ints{0, 1, 2, 3, 4, 5, 6, 7}));
}

TEST(MaboroutuSlotList, clear_on_deque_list) {
   deque_list list;
   for (int i = 0; i < 10; i++) {
      list.push_back(i);
   }
   list.clear();
   EXPECT_TRUE(list.empty());
   list.push_back(7);
   EXPECT_EQ(collect(list), (ints{7}));
}

TEST(MaboroutuSlotList, clear_on_never_used_deque_list) {
   deque_list list;
   list.clear(); // コンテナが空でも安全であること
   EXPECT_TRUE(list.empty());
}

// ---------------------------------------------------------------------------
// イテレータ
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, iterator_concepts) {
   using it = decltype(std::declval<list_a &>().begin());
   using cit = decltype(std::declval<list_a const &>().begin());
   static_assert(std::bidirectional_iterator<it>);
   static_assert(std::bidirectional_iterator<cit>);
   static_assert(std::is_convertible_v<it, cit>);
   static_assert(!std::is_convertible_v<cit, it>);
   static_assert(std::bidirectional_iterator<
                 decltype(std::declval<list_a &>().rbegin())>);
   SUCCEED();
}

TEST(MaboroutuSlotList, decrement_from_end_reaches_last) {
   list_a list;
   list.push_back(1);
   list.push_back(2);
   list.push_back(3);
   auto it = list.end();
   --it;
   EXPECT_EQ(*it, 3);
   --it;
   EXPECT_EQ(*it, 2);
   EXPECT_EQ(*it--, 2);
   EXPECT_TRUE(it == list.begin());
   EXPECT_EQ(*it, 1);
}

TEST(MaboroutuSlotList, const_iteration) {
   list_a list;
   list.push_back(1);
   list.push_back(2);
   list_a const &clist = list;
   ints values;
   for (int value : clist) {
      values.push_back(value);
   }
   EXPECT_EQ(values, (ints{1, 2}));
   EXPECT_TRUE(list.begin() == clist.cbegin()); // iterator -> const_iterator
}

TEST(MaboroutuSlotList, iterator_write_through) {
   inplace_slot_list<std::string, 4> list;
   list.emplace_back("a");
   for (auto &s : list) {
      s += "!";
   }
   EXPECT_EQ(*list.begin(), "a!");
}

TEST(MaboroutuSlotList, std_algorithms_work) {
   list_a list;
   for (int i : {5, 1, 4}) {
      list.push_back(i);
   }
   EXPECT_EQ(std::count_if(list.begin(), list.end(),
                           [](int v) { return v > 1; }),
             2);
   EXPECT_EQ(*std::find(list.begin(), list.end(), 4), 4);
}

// ---------------------------------------------------------------------------
// 値の寿命・例外安全・コピー
// ---------------------------------------------------------------------------
namespace {
struct tracked {
   static inline int live = 0;
   static inline bool throw_on_construct = false;
   int v;
   explicit tracked(int value) : v(value) {
      if (throw_on_construct) {
         throw std::runtime_error("construct");
      }
      live++;
   }
   tracked(tracked const &o) : v(o.v) { live++; }
   tracked(tracked &&o) noexcept : v(o.v) { live++; }
   auto operator=(tracked const &) -> tracked & = default;
   ~tracked() { live--; }
};
} // namespace

TEST(MaboroutuSlotList, values_are_destroyed_exactly_once) {
   tracked::live = 0;
   {
      inplace_slot_list<tracked, 4> list;
      auto a = list.emplace_back(1);
      list.emplace_back(2);
      list.emplace_front(3);
      EXPECT_EQ(tracked::live, 3);
      list.erase(a);
      EXPECT_EQ(tracked::live, 2);
      list.pop_back();
      EXPECT_EQ(tracked::live, 1);
      list.emplace_back(4);
      list.clear();
      EXPECT_EQ(tracked::live, 0);
      list.emplace_back(5);
      EXPECT_EQ(tracked::live, 1);
   }
   EXPECT_EQ(tracked::live, 0);
}

TEST(MaboroutuSlotList, throwing_construction_leaves_list_unchanged) {
   tracked::live = 0;
   inplace_slot_list<tracked, 3> list;
   list.emplace_back(1);

   tracked::throw_on_construct = true;
   EXPECT_THROW(list.emplace_back(2), std::runtime_error);
   EXPECT_THROW(list.emplace_front(2), std::runtime_error);
   tracked::throw_on_construct = false;

   EXPECT_EQ(list.size(), 1u);
   EXPECT_EQ(list.all_size(), 1u);
   EXPECT_EQ(tracked::live, 1);
   // スロットが失われていないこと(容量いっぱいまで使える)。
   EXPECT_NE(list.emplace_back(2), static_cast<decltype(list)::default_eindex>(
                                       decltype(list)::npos));
   EXPECT_NE(list.emplace_back(3), static_cast<decltype(list)::default_eindex>(
                                       decltype(list)::npos));
   EXPECT_EQ(list.size(), 3u);
}

TEST(MaboroutuSlotList, move_only_value) {
   inplace_slot_list<std::unique_ptr<int>, 4> list;
   list.emplace_back(std::make_unique<int>(1));
   list.emplace_front(std::make_unique<int>(0));
   EXPECT_EQ(**list.begin(), 0);
   list.pop_front();
   EXPECT_EQ(**list.begin(), 1);
}

TEST(MaboroutuSlotList, copy_is_independent) {
   list_a list;
   list.push_back(1);
   list.push_back(2);
   list_a copy = list;
   copy.push_back(3);
   copy.pop_front();
   EXPECT_EQ(collect(list), (ints{1, 2}));
   EXPECT_EQ(collect(copy), (ints{2, 3}));
   list = copy;
   EXPECT_EQ(collect(list), (ints{2, 3}));
   // コピー後も iterator が自身のリストを走査すること
   list.push_back(9);
   EXPECT_EQ(collect(copy), (ints{2, 3}));
}

TEST(MaboroutuSlotList, move_construct) {
   inplace_slot_list<std::string, 4> list;
   list.emplace_back("a");
   list.emplace_back("b");
   auto moved = std::move(list);
   EXPECT_EQ(moved.size(), 2u);
   EXPECT_EQ(*moved.begin(), "a");
}

// ---------------------------------------------------------------------------
// ランダム操作 vs. 参照モデル(std::vector)
// ---------------------------------------------------------------------------
TEST(MaboroutuSlotList, random_operations_match_reference_model) {
   constexpr std::size_t capacity = 16;
   using L = inplace_slot_list<int, capacity>;
   using E = L::default_eindex;
   L list;
   // モデル: 前方順の (eindex, value)
   std::vector<std::pair<E, int>> model;

   std::uint64_t state = 0x9E3779B97F4A7C15ull;
   auto next_random = [&state](std::size_t bound) {
      state = state * 6364136223846793005ull + 1442695040888963407ull;
      return static_cast<std::size_t>((state >> 33) % bound);
   };

   int counter = 0;
   for (int step = 0; step < 20000; step++) {
      std::size_t const op = next_random(7);
      if (op == 0 && model.size() < capacity) {
         auto id = list.push_back(++counter);
         ASSERT_NE(id, npos_of<L>());
         model.emplace_back(id, counter);
      } else if (op == 1 && model.size() < capacity) {
         auto id = list.push_front(++counter);
         ASSERT_NE(id, npos_of<L>());
         model.insert(model.begin(), {id, counter});
      } else if (op == 2 && !model.empty()) {
         list.pop_front();
         model.erase(model.begin());
      } else if (op == 3 && !model.empty()) {
         list.pop_back();
         model.pop_back();
      } else if (op == 4 && !model.empty() && model.size() < capacity) {
         std::size_t at = next_random(model.size());
         auto id = list.insert(model[at].first, ++counter);
         ASSERT_NE(id, npos_of<L>());
         model.insert(model.begin() + static_cast<std::ptrdiff_t>(at),
                      {id, counter});
      } else if (op == 5 && !model.empty()) {
         std::size_t at = next_random(model.size());
         auto next = list.erase(model[at].first);
         model.erase(model.begin() + static_cast<std::ptrdiff_t>(at));
         E expected_next = (at < model.size()) ? model[at].first : npos_of<L>();
         ASSERT_EQ(next, expected_next);
      } else if (op == 6 && model.size() >= 2) {
         // from を to の直前へ移動
         std::size_t from = next_random(model.size());
         std::size_t to = next_random(model.size());
         if (from == to) {
            continue;
         }
         auto entry = model[from];
         auto to_id = model[to].first;
         model.erase(model.begin() + static_cast<std::ptrdiff_t>(from));
         auto pos = std::find_if(model.begin(), model.end(), [&](auto &e) {
            return e.first == to_id;
         });
         model.insert(pos, entry);
         list.reorder(to_id, entry.first);
      }

      ints expected;
      for (auto &e : model) {
         expected.push_back(e.second);
      }
      ASSERT_EQ(collect(list), expected) << "step " << step;
      ASSERT_EQ(list.size(), model.size());
      ASSERT_EQ(list.all_size(), model.size());
      std::ranges::reverse(expected);
      ASSERT_EQ(collect_reverse(list), expected) << "step " << step;
      for (auto &e : model) {
         ASSERT_EQ(list[e.first], e.second);
      }
   }
}
