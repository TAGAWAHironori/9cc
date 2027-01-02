// test.shで、9ccが作ったコードから呼び出す関数。gccでコンパイルする

int ret3() { return 3; }

int plus(int x, int y) { return x + y; }

int minus(int x, int y) { return x - y; }

// 引数の順番が入れ替わると結果が変わるように、重みを付けて足す
int weighted6(int a, int b, int c, int d, int e, int f) {
    return a * 1 + b * 2 + c * 3 + d * 4 + e * 5 + f * 6;
}

// 呼び出し時にRSPが16の倍数だったら1を返す
int is_aligned() {
    return (long)__builtin_frame_address(0) % 16 == 0;
}

// gccのintの配列と同じ並び（4バイトずつ）になっていることを確かめる
int read2(int *p) { return p[0] * 10 + p[1]; }

// charの配列も、gccと同じ並び（1バイトずつ）になっていることを確かめる
int read2c(char *p) { return p[0] * 10 + p[1]; }

int write2(int *p) {
    p[0] = 1;
    p[1] = 2;
    return 0;
}

// boolを返す関数は、返り値のうち下位1バイトしか正しくない。残りにゴミを入れて返す
__asm__(".globl dirty_true\ndirty_true: mov $0x7fffff01, %eax\n ret\n");
__asm__(".globl dirty_false\ndirty_false: mov $0x7fffff00, %eax\n ret\n");
