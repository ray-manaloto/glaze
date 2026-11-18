// #embed the digest and parse every line at compile time: count records by kind and sum field ids.
#include <cstddef>
constexpr unsigned char d[] = {
#embed "digest.txt"
};
struct counts { std::size_t f = 0, s = 0, c = 0, m = 0, r = 0; unsigned long long idsum = 0; };
consteval counts scan() {
  counts k;
  std::size_t i = 0;
  while (i < sizeof d) {
    unsigned char kind = d[i];
    std::size_t j = i + 2; unsigned long long id = 0;
    while (j < sizeof d && d[j] >= '0' && d[j] <= '9') id = id * 10 + (d[j++] - '0');
    switch (kind) { case 'F': ++k.f; k.idsum += id; break; case 'S': ++k.s; break; case 'C': ++k.c; break; case 'M': ++k.m; break; case 'R': ++k.r; break; default: break; }
    while (j < sizeof d && d[j] != '\n') ++j;
    i = j + 1;
  }
  return k;
}
constexpr counts k = scan();
static_assert(k.f == 6203 && k.s == 694 && k.m == 181);
int main() { return static_cast<int>(k.r % 2); }
