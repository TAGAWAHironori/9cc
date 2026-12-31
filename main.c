#include "9cc.h"

int main(int argc, char **argv) {
    if (argc != 2)
        error("%s:引数の個数が正しくありません\n", argv[0]);

    // トークナイズしてパースする
    user_input = argv[1];
    token = tokenize();
    program();

    // ASTからアセンブリを出力する
    codegen();
    return 0;
}
