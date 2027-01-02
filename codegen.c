#include "9cc.h"

void gen(Node *node);

// 値の置き場所（アドレス）をスタックに積む。変数と*pだけが置き場所を持つ
void gen_lval(Node *node) {
    // *pの置き場所は、pに入っているアドレスそのもの
    if (node->kind == ND_DEREF) {
        gen(node->lhs);
        return;
    }

    // グローバル変数の置き場所は、変数名のラベルで表す
    if (node->kind == ND_GVAR) {
        printf("    lea rax, %.*s[rip]\n", node->name_len, node->name);
        printf("    push rax\n");
        return;
    }

    if (node->kind == ND_STR) {
        printf("    lea rax, .Lstr%d[rip]\n", node->str_id);
        printf("    push rax\n");
        return;
    }

    if (node->kind != ND_LVAR)
        error("代入の左辺や&の対象は、変数か*pの形でなければなりません");

    printf("    mov rax, rbp\n");
    printf("    sub rax, %d\n", node->offset);
    printf("    push rax\n");
}

// RAXが指すアドレスから、型の大きさの分だけ読んでRAXに入れる
void gen_load(Type *type) {
    // 8バイトより小さい値は、符号を保って8バイトに広げる
    // （boolに負の値はないので、0で広げる）
    if (type->kind == TY_BOOL)
        printf("    movzx rax, byte ptr [rax]\n");
    else if (size_of(type) == 1)
        printf("    movsx rax, byte ptr [rax]\n");
    else if (size_of(type) == 4)
        printf("    movsxd rax, dword ptr [rax]\n");
    else
        printf("    mov rax, [rax]\n");
}

// RAXの下位にある値を、型の大きさに合わせて8バイトに広げる
void gen_extend(Type *type) {
    if (type->kind == TY_BOOL)
        printf("    movzx rax, al\n"); // boolに負の値はないので、0で広げる
    else if (size_of(type) == 1)
        printf("    movsx rax, al\n");
    else if (size_of(type) == 4)
        printf("    movsxd rax, eax\n");
}

// エピローグ: スタックを関数が呼ばれた時の状態に戻してから、呼び出し元に戻る
void gen_epilogue() {
    printf("    mov rsp, rbp\n");
    printf("    pop rbp\n");
    printf("    ret\n");
}

// 引数を渡すレジスタ。x86-64のLinuxの呼び出し規約で決まっている
static char *arg_regs[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
static char *arg_regs4[] = {"edi", "esi", "edx", "ecx", "r8d", "r9d"}; // 下位4バイトの名前
static char *arg_regs1[] = {"dil", "sil", "dl", "cl", "r8b", "r9b"}; // 下位1バイトの名前

// i番目の引数のレジスタの、型の大きさに合った名前を返す
char *arg_reg(int i, Type *type) {
    switch (size_of(type)) {
    case 1:
        return arg_regs1[i];
    case 4:
        return arg_regs4[i];
    default:
        return arg_regs[i];
    }
}

// 関数呼び出しのコードを生成する。返り値がスタックに積まれる
void gen_call(Node *node) {
    static int label_count = 0;
    int id = label_count++;

    // 先に全ての引数を計算してスタックに積む
    // （計算中にRDIなどを使うので、1つずつレジスタに入れると壊れてしまう）
    int nargs = 0;
    for (Node *arg = node->args; arg; arg = arg->next) {
        gen(arg);
        nargs++;
    }

    // 最後の引数が一番上にあるので、後ろから順にレジスタへ移す
    for (int i = nargs - 1; i >= 0; i--)
        printf("    pop %s\n", arg_regs[i]);

    // callの時点でRSPは16の倍数でなければならない
    // 計算途中の値が積まれているとずれるので、その場合だけ8バイト調整する
    // ALは可変長引数の関数のための決まりで、0にしておく
    printf("    mov rax, rsp\n");
    printf("    and rax, 15\n");
    printf("    jnz .Lcall%d\n", id);
    printf("    mov eax, 0\n");
    printf("    call %.*s\n", node->funcname_len, node->funcname);
    printf("    jmp .Lcallend%d\n", id);
    printf(".Lcall%d:\n", id);
    printf("    sub rsp, 8\n");
    printf("    mov eax, 0\n");
    printf("    call %.*s\n", node->funcname_len, node->funcname);
    printf("    add rsp, 8\n");
    printf(".Lcallend%d:\n", id);
    // 返り値はRAXに入っているが、正しいのは返り値の型の大きさの分だけ
    gen_extend(node->type);
    printf("    push rax\n");
}

// &&と||のコードを生成する。結果は0か1になる
// 左辺だけで結果が決まるときは、右辺を計算せずに飛ばす
void gen_logical(Node *node) {
    static int label_count = 0;
    int id = label_count++;
    // &&は偽（0）が、||は真（0以外）が見つかった時点で結果が決まる
    char *jump = node->kind == ND_AND ? "je" : "jne";
    int decided = node->kind == ND_AND ? 0 : 1;

    gen(node->lhs);
    printf("    pop rax\n");
    printf("    cmp rax, 0\n");
    printf("    %s .Ldecided%d\n", jump, id);
    gen(node->rhs);
    printf("    pop rax\n");
    printf("    cmp rax, 0\n");
    printf("    %s .Ldecided%d\n", jump, id);
    printf("    push %d\n", !decided);
    printf("    jmp .Llogend%d\n", id);
    printf(".Ldecided%d:\n", id);
    printf("    push %d\n", decided);
    printf(".Llogend%d:\n", id);
}

// 式のコードを生成する。実行すると、式の値がスタックに1つ積まれる
void gen(Node *node) {
    switch (node->kind) {
    case ND_NUM:
        printf("    push %d\n", node->val);
        return;
    case ND_ADDR:
        gen_lval(node->lhs); // アドレスをそのまま値として使う
        return;
    case ND_LVAR:
    case ND_GVAR:
    case ND_STR:
    case ND_DEREF:
        // アドレスを求め、そこに入っている値に置き換える
        gen_lval(node);
        if (node->type->kind == TY_ARRAY)
            return; // 配列は、先頭の要素のアドレスをそのまま値として使う
        printf("    pop rax\n");
        gen_load(node->type);
        printf("    push rax\n");
        return;
    case ND_CALL:
        gen_call(node);
        return;
    case ND_AND:
    case ND_OR:
        gen_logical(node);
        return;
    case ND_CAST:
        gen(node->lhs);
        printf("    pop rax\n");
        if (node->type->kind == TY_BOOL) {
            printf("    cmp rax, 0\n"); // 0以外はすべて1にする
            printf("    setne al\n");
        }
        gen_extend(node->type); // 型に入りきらない桁は、ここで捨てられる
        printf("    push rax\n");
        return;
    case ND_COMMA:
        gen(node->lhs);
        printf("    pop rax\n"); // 値は使わない
        gen(node->rhs);
        return;
    case ND_ASSIGN:
        gen_lval(node->lhs);
        gen(node->rhs);
        printf("    pop rdi\n"); // 右辺の値
        printf("    pop rax\n"); // 左辺の変数のアドレス
        // 型の大きさの分だけ書く。多く書くと隣の変数を壊してしまう
        printf("    mov [rax], %s\n", arg_reg(0, node->type));
        // 代入式の値は、書き込んだ後の変数の値（入りきらない桁は切り捨てられている）
        gen_load(node->type);
        printf("    push rax\n");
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
        if (node->lhs) {
            gen(node->lhs);
            printf("    pop rax\n"); // 返り値はRAXに入れる
        }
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

// 関数1つ分のアセンブリを出力する
void gen_function(Function *fn) {
    printf(".globl %.*s\n", fn->name_len, fn->name);
    printf("%.*s:\n", fn->name_len, fn->name);

    // プロローグ: 使われている変数の分だけ領域を確保する
    printf("    push rbp\n");
    printf("    mov rbp, rsp\n");
    printf("    sub rsp, %d\n", fn->stack_size);

    // レジスタで渡された引数を、変数の場所に書き込む
    int i = 0;
    for (Node *param = fn->params; param; param = param->next)
        printf("    mov [rbp-%d], %s\n", param->offset, arg_reg(i++, param->type));

    gen_stmt(fn->body);

    // returnがなければ、最後の文の値がRAXに残っており、それが返り値になる
    gen_epilogue();
}

// グローバル変数の場所を用意する
// .bssに置いた変数は、プログラムの開始時に0になっている
void gen_globals() {
    printf(".bss\n");
    for (GVar *var = globals; var; var = var->next) {
        printf(".globl %.*s\n", var->len, var->name);
        printf(".balign %d\n", align_of(var->type));
        printf("%.*s:\n", var->len, var->name);
        printf("    .zero %d\n", size_of(var->type));
    }
}

// 文字列の中身を、1バイトずつ数値で出力する
// .rodataは読み取り専用の領域。最後に、終わりの印として0を置く
void gen_strings() {
    printf(".section .rodata\n");
    for (Str *str = strings; str; str = str->next) {
        printf(".Lstr%d:\n", str->id);
        for (int i = 0; i < str->len; i++)
            printf("    .byte %d\n", (unsigned char)str->contents[i]);
        printf("    .byte 0\n");
    }
}

// プログラム全体のアセンブリを出力する
void codegen(Function *prog) {
    printf(".intel_syntax noprefix\n");
    gen_globals();
    gen_strings();
    printf(".text\n"); // ここから先は機械語の命令
    for (Function *fn = prog; fn; fn = fn->next)
        gen_function(fn);
}
