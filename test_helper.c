// test.shで、9ccが作ったコードから呼び出す関数。gccでコンパイルする

long ret3() { return 3; }

long plus(long x, long y) { return x + y; }

long minus(long x, long y) { return x - y; }

// 引数の順番が入れ替わると結果が変わるように、重みを付けて足す
long weighted6(long a, long b, long c, long d, long e, long f) {
    return a * 1 + b * 2 + c * 3 + d * 4 + e * 5 + f * 6;
}

// 呼び出し時にRSPが16の倍数だったら1を返す
long is_aligned() {
    return (long)__builtin_frame_address(0) % 16 == 0;
}
