// GeneralsX @feature OmO 22/11/2026 INIException copy semantics (doctest).
// GameEngine used to catch INIException by value while the class had no copy
// constructor, so the copy and the original both delete[]'d the message: a double
// free, raised by Scudo as an abort, at the moment an INI parse error was being
// reported. The class now deep-copies and GameEngine catches by reference. This
// target locks the copy semantics. Build it with -fsanitize=address to make a double
// free fail the test instead of passing by allocator luck. Only doctest + the header
// are needed, same as archive_filter_test.
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "Common/INIException.h"

TEST_CASE("a copy owns its own message")
{
	INIException original("field X is bad");
	INIException copy(original);
	REQUIRE(copy.mFailureMessage != nullptr);
	CHECK(copy.mFailureMessage != original.mFailureMessage);
	CHECK(std::strcmp(copy.mFailureMessage, "field X is bad") == 0);

	// A change to one must not show through the other.
	copy.mFailureMessage[0] = 'F';
	CHECK(std::strcmp(original.mFailureMessage, "field X is bad") == 0);
}

TEST_CASE("assignment replaces the destination message and survives self-assignment")
{
	INIException a("first");
	INIException b("second");
	b = a;
	REQUIRE(b.mFailureMessage != nullptr);
	CHECK(std::strcmp(b.mFailureMessage, "first") == 0);
	CHECK(b.mFailureMessage != a.mFailureMessage);

	b = b; // self-assignment keeps the message
	REQUIRE(b.mFailureMessage != nullptr);
	CHECK(std::strcmp(b.mFailureMessage, "first") == 0);
}

TEST_CASE("a copy of a message-less exception stays message-less")
{
	INIException empty(nullptr);
	INIException copy(empty);
	CHECK(copy.mFailureMessage == nullptr);

	INIException assigned("x");
	assigned = empty;
	CHECK(assigned.mFailureMessage == nullptr);
}

TEST_CASE("catching by value no longer double-frees (the original bug)")
{
	bool caught = false;
	try {
		throw INIException("boom");
	}
	catch (INIException e) { // by value on purpose: this is the shape that used to double-free
		caught = true;
		REQUIRE(e.mFailureMessage != nullptr);
		CHECK(std::strcmp(e.mFailureMessage, "boom") == 0);
	}
	CHECK(caught);
}
