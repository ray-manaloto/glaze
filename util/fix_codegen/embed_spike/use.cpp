import dict;
static_assert(field_count == 6203);
int main() { Header h{}; h.msg_seq_num = 3; return h.msg_seq_num == 3 ? 0 : 1; }
