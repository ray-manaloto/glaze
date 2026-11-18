#include <map>
#include <string_view>
consteval int f() { std::map<int, std::string_view> m; m[49] = "SenderCompID"; m[56] = "TargetCompID"; return (int)m.size(); }
static_assert(f() == 2);
int main() {}
