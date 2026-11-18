// Spike 2: define a struct (with a bit-field and an annotation) from names held in #embed data.
#include <meta>
#include <array>
#include <cstdint>
#include <string_view>
#include <vector>
constexpr char spec[] = {
#embed "mini.txt"
};
struct tag_t { std::uint16_t n; };
// mini.txt lines: name type tag [bits]
consteval std::vector<std::meta::info> members() {
  std::string_view s{spec, sizeof spec};
  std::vector<std::meta::info> out;
  while (!s.empty()) {
    auto eol = s.find('\n'); auto line = s.substr(0, eol);
    s = eol == std::string_view::npos ? std::string_view{} : s.substr(eol + 1);
    if (line.empty()) continue;
    auto a = line.find(' '), b = line.find(' ', a + 1), c = line.find(' ', b + 1);
    auto name = line.substr(0, a), ty = line.substr(a + 1, b - a - 1);
    auto tagsv = line.substr(b + 1, c == std::string_view::npos ? std::string_view::npos : c - b - 1);
    int tag = 0; for (char ch : tagsv) tag = tag * 10 + (ch - '0');
    std::meta::info t = ty == "u64" ? ^^unsigned long long : ty == "u32" ? ^^unsigned int
                      : ty == "char" ? ^^char : ty == "bool" ? ^^bool : ^^std::string_view;
    std::meta::data_member_options o{.name = std::string(name)};
#if defined(__GNUC__) && !defined(__clang__)
    o.annotations.push_back(std::meta::reflect_constant(tag_t{static_cast<std::uint16_t>(tag)}));
#endif
    if (c != std::string_view::npos) { int w = 0; for (char ch : line.substr(c + 1)) w = w * 10 + (ch - '0');
#if defined(__clang__)
      o.width = w;
#else
      o.bit_width = w;
#endif
    }
    out.push_back(std::meta::data_member_spec(t, o));
  }
  return out;
}
struct Header;
consteval { std::meta::define_aggregate(^^Header, members()); }
int main() {
  Header h{};
  h.msg_seq_num = 7; h.poss_dup_flag = true; h.sender_comp_id = "S";
  constexpr auto ctx = std::meta::access_context::current();
  constexpr auto m = std::define_static_array(std::meta::nonstatic_data_members_of(^^Header, ctx));
  static_assert(m.size() == 4);
  static_assert(std::meta::identifier_of(m[0]) == "msg_seq_num");
  static_assert(std::meta::is_bit_field(m[3]));
#if defined(__GNUC__) && !defined(__clang__)
  static_assert([:constant_of(std::meta::annotations_of(m[0])[0]):].n == 34);
#endif
  return h.msg_seq_num == 7 && h.poss_dup_flag ? 0 : 1;
}
