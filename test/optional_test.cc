#include "doctest.h"

#include <string>
#include <type_traits>

#ifdef SINGLE_HEADER
#include "cista.h"
#else
#include "cista/serialization.h"
#endif

namespace data = cista::offset;

static_assert(std::is_trivially_copyable_v<cista::optional<int>>);
static_assert(!std::is_trivially_copyable_v<cista::optional<data::string>>);

TEST_CASE("optional copies and moves its value") {
  auto const a = cista::optional<int>{7};
  auto const b = a;
  CHECK(b.has_value());
  CHECK(*b == 7);

  auto s =
      cista::optional<data::string>{data::string{"a long string, not small"}};
  auto t = s;
  CHECK(*t == *s);
  auto u = std::move(s);
  CHECK(*u == "a long string, not small");
  t = std::nullopt;
  CHECK(!t.has_value());
}

TEST_CASE("optional serializes as before") {
  struct record {
    cista::optional<int> some;
    cista::optional<int> none;
    cista::optional<data::string> text;
  };
  auto const original = record{3, std::nullopt, data::string{"x"}};
  auto buf = cista::serialize(original);
  auto const read = cista::deserialize<record>(buf);
  CHECK(read->some.has_value());
  CHECK(*read->some == 3);
  CHECK(!read->none.has_value());
  CHECK(*read->text == "x");
}
