#include <pch.h>
#include <gtest/gtest.h>
#include <string>
#include <utility>

#include "Array.h"

struct Tracked {
	static int alive;
	static int moves;
	static int copies;

	int value;

	explicit Tracked(int v) : value(v) { ++alive; }
	Tracked(const Tracked& other) : value(other.value) { ++alive; ++copies; }
	Tracked(Tracked&& other) noexcept : value(other.value) { ++alive; ++moves; }
	Tracked& operator=(const Tracked& other) { value = other.value; ++copies; return *this; }
	Tracked& operator=(Tracked&& other) noexcept { value = other.value; ++moves; return *this; }
	~Tracked() { --alive; }
};

int Tracked::alive = 0;
int Tracked::moves = 0;
int Tracked::copies = 0;

struct CopyOnly {
	int value;

	explicit CopyOnly(int v) : value(v) {}
	CopyOnly(const CopyOnly& other) : value(other.value) {}
	CopyOnly(CopyOnly&&) = delete;
	CopyOnly& operator=(const CopyOnly& other) { value = other.value; return *this; }
	CopyOnly& operator=(CopyOnly&&) = delete;
};

TEST(ArrayTest, InsertAndIndex) {
	Array<int> a;
	EXPECT_EQ(a.size(), 0);

	for (int i = 0; i < 20; ++i) {
		EXPECT_EQ(a.insert(i + 1), i);
	}
	EXPECT_EQ(a.size(), 20);
	for (int i = 0; i < 20; ++i) {
		EXPECT_EQ(a[i], i + 1);
	}
}

TEST(ArrayTest, InsertAtPosition) {
	Array<int> a(2);
	a.insert(10);
	a.insert(30);
	EXPECT_EQ(a.insert(1, 20), 1);
	EXPECT_EQ(a.insert(0, 5), 0);
	EXPECT_EQ(a.insert(4, 40), 4);

	int expected[] = { 5, 10, 20, 30, 40 };
	ASSERT_EQ(a.size(), 5);
	for (int i = 0; i < 5; ++i) {
		EXPECT_EQ(a[i], expected[i]);
	}
}

TEST(ArrayTest, Remove) {
	Array<int> a;
	for (int i = 0; i < 5; ++i) {
		a.insert(i);
	}

	a.remove(0);
	a.remove(2);
	a.remove(2);

	ASSERT_EQ(a.size(), 2);
	EXPECT_EQ(a[0], 1);
	EXPECT_EQ(a[1], 2);
}

TEST(ArrayTest, StringsAndReallocation) {
	Array<std::string> a(2);
	a.insert("one");
	a.insert("two");
	a.insert("three");
	a.insert(1, "inserted");
	a.remove(2);

	ASSERT_EQ(a.size(), 3);
	EXPECT_EQ(a[0], "one");
	EXPECT_EQ(a[1], "inserted");
	EXPECT_EQ(a[2], "three");
}

TEST(ArrayTest, CopyAndMoveSemantics) {
	Array<std::string> a;
	a.insert("alpha");
	a.insert("beta");

	Array<std::string> copy(a);
	copy[0] = "changed";
	EXPECT_EQ(a[0], "alpha");
	EXPECT_EQ(copy[0], "changed");

	Array<std::string> assigned;
	assigned = a;
	EXPECT_EQ(assigned.size(), 2);
	EXPECT_EQ(assigned[1], "beta");

	Array<std::string> moved(std::move(a));
	EXPECT_EQ(moved.size(), 2);
	EXPECT_EQ(moved[0], "alpha");
	EXPECT_EQ(a.size(), 0);

	Array<std::string> move_assigned;
	move_assigned = std::move(moved);
	EXPECT_EQ(move_assigned.size(), 2);
	EXPECT_EQ(move_assigned[1], "beta");
	EXPECT_EQ(moved.size(), 0);
}

TEST(ArrayTest, MoveAndDestructorTracking) {
	Tracked::alive = 0;
	Tracked::moves = 0;
	Tracked::copies = 0;

	{
		Array<Tracked> a(2);
		a.insert(Tracked(1));
		a.insert(Tracked(2));
		a.insert(Tracked(3));
		a.insert(0, Tracked(0));
		a.remove(1);

		EXPECT_GT(Tracked::moves, 0);
		EXPECT_EQ(a.size(), 3);
		EXPECT_EQ(Tracked::alive, 3);
	}

	EXPECT_EQ(Tracked::alive, 0);
}

TEST(ArrayTest, CopyOnlyType) {
	Array<CopyOnly> a(1);
	a.insert(CopyOnly(1));
	a.insert(CopyOnly(2));
	a.insert(0, CopyOnly(0));
	a.remove(1);

	ASSERT_EQ(a.size(), 2);
	EXPECT_EQ(a[0].value, 0);
	EXPECT_EQ(a[1].value, 2);
}

TEST(ArrayTest, Iterators) {
	Array<int> a;
	for (int i = 1; i <= 4; ++i) {
		a.insert(i);
	}

	for (auto it = a.iterator(); it.hasNext(); it.next()) {
		it.set(it.get() * 10);
	}

	int expected_fwd[] = { 10, 20, 30, 40 };
	int idx = 0;
	for (auto it = a.iterator(); it.hasNext(); it.next()) {
		EXPECT_EQ(it.get(), expected_fwd[idx++]);
	}
	EXPECT_EQ(idx, 4);

	const Array<int>& ca = a;
	int expected_rev[] = { 40, 30, 20, 10 };
	idx = 0;
	for (auto it = ca.reverseIterator(); it.hasNext(); it.next()) {
		EXPECT_EQ(it.get(), expected_rev[idx++]);
	}
	EXPECT_EQ(idx, 4);

	Array<int> empty;
	EXPECT_FALSE(empty.iterator().hasNext());
	EXPECT_FALSE(empty.reverseIterator().hasNext());
}