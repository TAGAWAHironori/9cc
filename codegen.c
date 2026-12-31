#include "9cc.h"

// 変数のアドレスをスタックに積む
void gen_lval(Node *node) {
    if (node->kind != ND_LVAR)
        error("代入の左辺値が変数ではありません");

    printf("    mov rax, rbp\n");
    printf("    sub rax, %d\n", node->offset);
    printf("    push rax\n");
}

// エピローグ: スタックをmainが呼ばれた時の状態に戻してから、呼び出し元に戻る
void gen_epilogue() {
    printf("    mov rsp, rbp\n");
    printf("    pop rbp\n");
    printf("    ret\n");
}

// 式のコードを生成する。実行すると、式の値がスタックに1つ積まれる
void gen(Node *node) {
    switch (node->kind) {
    case ND_NUM:
        printf("    push %d\n", node->val);
        return;
    case ND_LVAR:
        // アドレスを求め、そこに入っている値に置き換える
        gen_lval(node);
        printf("    pop rax\n");
        printf("    mov rax, [rax]\n");
        printf("    push rax\n");
        return;
    case ND_ASSIGN:
        gen_lval(node->lhs);
        gen(node->rhs);
        printf("    pop rdi\n"); // 右辺の値
        printf("    pop rax\n"); // 左辺の変数のアドレス
        printf("    mov [rax], rdi\n");
        printf("    push rdi\n"); // 代入式の値は右辺の値
        return;
    default:
        break;
    }

    gen(node->lhs);
    gen(node->rhs);

    printf("    pop rdi\n");
    printf("    pop rax\n");

    switch (node->kind) {
    case ND_ADD:
        printf("    add rax, rdi\n");
        break;
    case ND_SUB:
        printf("    sub rax, rdi\n");
        break;
    case ND_MUL:
        printf("    imul rax, rdi\n");
        break;
    case ND_DIV:
        printf("    cqo\n");
        printf("    idiv rdi\n");
        // idiv は符号あり除算を行う
        break;
    case ND_EQ:
        printf("    cmp rax, rdi\n");
        printf("    sete al\n");
        printf("    movzb rax, al\n");
        break;
    case ND_NE:
        printf("    cmp rax, rdi\n");
        printf("    setne al\n");
        printf("    movzb rax, al\n");
        break;
    case ND_LT:
        printf("    cmp rax, rdi\n");
        printf("    setl al\n");
        printf("    movzb rax, al\n");
        break;
    case ND_LE:
        printf("    cmp rax, rdi\n");
        printf("    setle al\n");
        printf("    movzb rax, al\n");
        break;
    default:
        error("コード生成できないノードです");
    }

    printf("    push rax\n");
}

// 文のコードを生成する。実行の前後でスタックの高さは変わらない
void gen_stmt(Node *node) {
    static int label_count = 0; // ラベル名が重ならないように付ける番号

    switch (node->kind) {
    case ND_RETURN:
        gen(node->lhs);
        printf("    pop rax\n"); // 返り値はRAXに入れる
        gen_epilogue();
        return;
    case ND_IF: {
        int id = label_count++;
        gen(node->cond);
        printf("    pop rax\n");
        printf("    cmp rax, 0\n");
        printf("    je .Lelse%d\n", id); // 条件が偽ならelseへ
        gen_stmt(node->then);
        printf("    jmp .Lend%d\n", id); // elseを飛ばす
        printf(".Lelse%d:\n", id);
        if (node->els)
            gen_stmt(node->els);
        printf(".Lend%d:\n", id);
        return;
    }
    case ND_WHILE: {
        int id = label_count++;
        printf(".Lbegin%d:\n", id);
        gen(node->cond);
        printf("    pop rax\n");
        printf("    cmp rax, 0\n");
        printf("    je .Lend%d\n", id); // 条件が偽ならループを抜ける
        gen_stmt(node->then);
        printf("    jmp .Lbegin%d\n", id); // 条件の判定に戻る
        printf(".Lend%d:\n", id);
        return;
    }
    case ND_FOR: {
        int id = label_count++;
        if (node->init)
            gen_stmt(node->init);
        printf(".Lbegin%d:\n", id);
        if (node->cond) { // 条件が省略されたら無限ループ
            gen(node->cond);
            printf("    pop rax\n");
            printf("    cmp rax, 0\n");
            printf("    je .Lend%d\n", id);
        }
        gen_stmt(node->then);
        if (node->inc)
            gen_stmt(node->inc);
        printf("    jmp .Lbegin%d\n", id);
        printf(".Lend%d:\n", id);
        return;
    }
    case ND_BLOCK:
        // 中の文を順に生成する
        for (Node *n = node->body; n; n = n->next)
            gen_stmt(n);
        return;
    default:
        // 式だけの文。値がスタックに1つ残るので取り出しておく
        gen(node);
        printf("    pop rax\n");
        return;
    }
}

// プログラム全体のアセンブリを出力する
void codegen() {
    // アセンブリの前半部分を出力
    printf(".intel_syntax noprefix\n");
    printf(".globl main\n");
    printf("main:\n");

    // プロローグ: 使われている変数の分だけ領域を確保する
    // RSPを16の倍数に保つため、サイズを16の倍数に切り上げる
    int stack_size = locals ? (locals->offset + 15) / 16 * 16 : 0;
    printf("    push rbp\n");
    printf("    mov rbp, rsp\n");
    printf("    sub rsp, %d\n", stack_size);

    // 先頭の文から順にコード生成
    for (int i = 0; code[i]; i++)
        gen_stmt(code[i]);

    // returnがなければ、最後の文の値がRAXに残っており、それが返り値になる
    gen_epilogue();
}
