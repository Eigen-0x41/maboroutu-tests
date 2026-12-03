// maboroutu.slot_list_dynamic のテスト。
#include <cstddef>
#include <type_traits>

#include <gtest/gtest.h>

import maboroutu.slot_list_dynamic;

namespace {

using maboroutu::slot_list;

TEST(MaboroutuSlotListDynamic, GrowsBeyondAnyFixedCapacity) {
   slot_list<int> list;
   for (int i = 0; i < 1000; i++) {
      ASSERT_NE(list.push_back(i), static_cast<slot_list<int>::default_eindex>(
                                       slot_list<int>::npos));
   }
   EXPECT_EQ(list.size(), 1000u);
   int expected = 0;
   for (int value : list) {
      EXPECT_EQ(value, expected++);
   }
   EXPECT_EQ(expected, 1000);
}

TEST(MaboroutuSlotListDynamic, ReusesErasedSlots) {
   slot_list<int> list;
   auto a = list.push_back(1);
   list.push_back(2);
   list.erase(a);
   auto c = list.push_back(3);
   EXPECT_EQ(list[c], 3);
   EXPECT_EQ(list.size(), 2u);
}

TEST(MaboroutuSlotListDynamic, ClearOnEmptyAndUsed) {
   slot_list<int> list;
   list.clear();
   EXPECT_TRUE(list.empty());
   list.push_back(1);
   list.clear();
   EXPECT_TRUE(list.empty());
}

TEST(MaboroutuSlotListDynamic, ModuleReexportsBasicSlotList) {
   // `export import maboroutu.slot_list` により inplace 版も参照できる。
   maboroutu::inplace_slot_list<int, 2> fixed;
   fixed.push_back(1);
   EXPECT_EQ(fixed.size(), 1u);
}

} // namespace
