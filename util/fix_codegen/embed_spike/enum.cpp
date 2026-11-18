#include <meta>
enum class Side : char;
consteval {
  std::meta::define_enum(^^Side, {
    std::meta::enumerator_spec({.name = "Buy", .value = std::meta::reflect_constant('1')}),
    std::meta::enumerator_spec({.name = "Sell", .value = std::meta::reflect_constant('2')}),
  });
}
static_assert(static_cast<char>(Side::Sell) == '2');
int main() {}
