// Spike 1: #embed the full Orchestra file and count <fixr:field elements at compile time.
#include <cstddef>
#include <string_view>
constexpr unsigned char xml_u[] = {
#embed "latest.xml"
};
// plain loop over bytes: no string_view::find, so fewer constexpr steps
consteval std::size_t count(std::string_view needle) {
  std::size_t n = 0;
  for (std::size_t i = 0; i + needle.size() <= sizeof xml_u; ++i) {
    std::size_t k = 0;
    while (k < needle.size() && xml_u[i + k] == static_cast<unsigned char>(needle[k])) ++k;
    if (k == needle.size()) ++n;
  }
  return n;
}
constexpr std::size_t fields = count("<fixr:field ");
constexpr std::size_t codesets = count("<fixr:codeSet ");
constexpr std::size_t messages = count("<fixr:message ");
static_assert(fields == 6203, "fields");
static_assert(codesets == 694, "codesets");
static_assert(messages == 181, "messages");
int main() { return 0; }
