// 基底型が size_t より狭い eindex の npos の扱い。
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <gtest/gtest.h>

import maboroutu.slot_list;

namespace {

using maboroutu::inplace_slot_list;

enum class small_index : std::uint8_t {};
enum class mid_index : std::uint16_t {};
using list_small = inplace_slot_list<int, 4, small_index>;
using list_mid = inplace_slot_list<int, 4, mid_index>;

template <class E> constexpr auto npos_value() -> E {
   return static_cast<E>(std::numeric_limits<std::underlying_type_t<E>>::max());
}

template <class L, class E> void check_npos_round_trip() {
   L list;
   auto a = list.template push_back<E>(1);
   EXPECT_NE(a, npos_value<E>());
   // 末尾の要素を消した結果は npos を表す値になる。
   auto next = list.template erase<E>(a);
   EXPECT_EQ(next, npos_value<E>());

   // その値を npos として受け付ける: 末尾追加・エラーにならない。
   auto b = list.template push_back<E>(2);
   auto c = list.template insert<E>(npos_value<E>(), 3);
   EXPECT_NE(c, npos_value<E>());
   EXPECT_EQ(list[b], 2);
   EXPECT_EQ(list[c], 3);
   int expected = 2;
   for (auto it = list.template begin<E>(); it != list.template end<E>(); ++it) {
      EXPECT_EQ(*it, expected++);
   }
   EXPECT_EQ(expected, 4);

   // reorder: 末尾(npos)の直前へ移動 = 末尾へ。
   list.reorder(npos_value<E>(), b);
   EXPECT_EQ(*list.template begin<E>(), 3);
}

TEST(MaboroutuSlotListEIndex, NarrowUint8NposRoundTrip) {
   check_npos_round_trip<list_small, small_index>();
}

TEST(MaboroutuSlotListEIndex, NarrowUint16NposRoundTrip) {
   check_npos_round_trip<list_mid, mid_index>();
}

TEST(MaboroutuSlotListEIndex, FullListReturnsNposValue) {
   list_small list;
   for (int i = 0; i < 4; i++) {
      ASSERT_NE(list.push_back<small_index>(i), npos_value<small_index>());
   }
   EXPECT_EQ(list.push_back<small_index>(9), npos_value<small_index>());
   EXPECT_EQ(list.size<small_index>(), 4u);
}

TEST(MaboroutuSlotListEIndex, MaxSizeExcludesNpos) {
   list_small list;
   EXPECT_EQ(list.max_size<small_index>(), 4u);
}

} // namespace
