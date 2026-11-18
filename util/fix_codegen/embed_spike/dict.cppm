module;
#include <meta>
#include <cstdint>
#include <string_view>
#include <vector>
export module dict;
constexpr unsigned char xml_u[] = {
#embed "latest.xml"
};
consteval std::size_t count(std::string_view needle) {
  std::size_t n = 0;
  for (std::size_t i = 0; i + needle.size() <= sizeof xml_u; ++i) {
    std::size_t k = 0;
    while (k < needle.size() && xml_u[i + k] == static_cast<unsigned char>(needle[k])) ++k;
    if (k == needle.size()) ++n;
  }
  return n;
}
export constexpr std::size_t field_count = count("<fixr:field ");
export struct Header;
consteval {
  std::meta::define_aggregate(^^Header, {
    std::meta::data_member_spec(^^unsigned long long, {.name = "msg_seq_num"}),
#if defined(__clang__)
    std::meta::data_member_spec(^^bool, {.name = "poss_dup_flag", .width = 1}) });
#else
    std::meta::data_member_spec(^^bool, {.name = "poss_dup_flag", .bit_width = 1}) });
#endif
}
