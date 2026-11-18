#include <cstdio>
int main() {
#define F(x) std::printf("%-28s %d\n", #x, (int)__has_feature(x));
  F(reflection) F(expansion_statements) F(annotation_attributes) F(attribute_reflection) F(parameter_reflection) F(consteval_blocks) F(cxx_constexpr_exceptions)
#if __has_include(<meta>)
  std::printf("<meta> header: yes\n");
#else
  std::printf("<meta> header: no\n");
#endif
#if __has_embed("mini.txt")
  std::printf("__has_embed: yes\n");
#endif
}
