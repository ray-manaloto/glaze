// template for (P1306) + define_static_array (P3491) over a reflected struct
#include <meta>
#include <cstdint>
struct H { unsigned long long seq; unsigned int len; bool dup; };
consteval std::size_t count_members() {
  std::size_t n = 0;
  template for (constexpr auto m : std::define_static_array(std::meta::nonstatic_data_members_of(^^H, std::meta::access_context::unchecked()))) { (void)m; ++n; }
  return n;
}
static_assert(count_members() == 3);
int main() {}
