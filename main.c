#include "9cc.h"

#include <errno.h>

// 開いたファイルを最後まで読み、1つの文字列にして返す。必ず改行で終わるようにする
char *read_all(FILE *fp) {
    int cap = 1024; // bufの大きさ。足りなくなったら2倍にする
    int len = 0;
    char *buf = malloc(cap);
    for (;;) {
        len += fread(buf + len, 1, cap - len - 2, fp); // 改行と終わりの0の分を空けておく
        if (len < cap - 2)
            break;
        cap *= 2;
        buf = realloc(buf, cap);
    }
    if (ferror(fp))
        error("%sを読み込めません: %s", filename, strerror(errno));

    if (len == 0 || buf[len - 1] != '\n')
        buf[len++] = '\n';
    buf[len] = '\0';
    return buf;
}

// ファイルの内容を返す。ファイル名が"-"なら標準入力から読む
char *read_file(char *path) {
    if (strcmp(path, "-") == 0) {
        filename = "<stdin>";
        return read_all(stdin);
    }

    filename = path;
    FILE *fp = fopen(path, "r");
    if (!fp)
        error("%sを開けません: %s", path, strerror(errno));
    char *buf = read_all(fp);
    fclose(fp);
    return buf;
}

int main(int argc, char **argv) {
    if (argc != 2)
        error("使い方: %s ファイル名", argv[0]);

    // トークナイズしてパースする
    user_input = read_file(argv[1]);
    token = tokenize();
    Function *prog = program();

    // ASTからアセンブリを出力する
    codegen(prog);
    return 0;
}
