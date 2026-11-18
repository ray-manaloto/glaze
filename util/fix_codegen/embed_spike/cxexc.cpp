// constexpr exceptions (P3068): a consteval parser that throws on bad input; the error shows in the compiler diagnostic.
#include <stdexcept>
#include <string_view>
consteval int parse_tag(std::string_view s) {
  int v = 0;
  for (char c : s) { if (c < '0' || c > '9') throw std::invalid_argument("tag is not a number"); v = v * 10 + (c - '0'); }
  return v;
}
consteval int try_parse(std::string_view s) { try { return parse_tag(s); } catch (const std::invalid_argument&) { return -1; } }
static_assert(parse_tag("49") == 49);
static_assert(try_parse("4x") == -1);
#ifdef BAD
constexpr int bad = parse_tag("4x");   // expect a diagnostic naming the message
#endif
int main() {}
