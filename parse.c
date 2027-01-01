#include "9cc.h"

// 入力プログラム
char *user_input;

// 現在着目しているトークン
Token *token;

// 今読んでいる関数のローカル変数のリスト。先頭が最後に追加した変数
LVar *locals;

//
// Tokenizer
//

// エラーを報告するための関数
// printfと同じ引数を取る
void error(char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    exit(1);
}

// エラー箇所を報告する
void error_at(char *loc, char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    int pos = loc - user_input;
    fprintf(stderr, "%s\n", user_input);
    fprintf(stderr, "%*s", pos, " "); // pos個の空白を出力
    fprintf(stderr, "^ ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    exit(1);
}

// 次のトークンが期待している記号の時には、トークンを1つ読み進めて
// 真を返す。それ以外の場合には偽を返す。
bool consume(char *op) {
    if (token->kind != TK_RESERVED || 
        strlen(op) != token->len   ||
        memcmp(token->str, op, token->len))
        return false;
    token = token->next;
    return true;
}

// 次のトークンが期待している記号のときには、トークンを1つ読み進める。
// それ以外の場合にはエラーを報告する。
void expect(char *op) {
    if (token->kind != TK_RESERVED ||
        strlen(op) != token->len   ||
        memcmp(token->str, op, token->len))
        error_at(token->str, "\"%s\"ではありません", op);
    token = token->next;
}

// 次のトークンが指定した種類の場合、トークンを1つ読み進めて真を返す。
// それ以外の場合には偽を返す。
bool consume_kind(TokenKind kind) {
    if (token->kind != kind)
        return false;
    token = token->next;
    return true;
}

// 次のトークンが識別子の場合、トークンを1つ読み進めてそのトークンを返す。
// それ以外の場合にはNULLを返す。
Token *consume_ident() {
    if (token->kind != TK_IDENT)
        return NULL;
    Token *tok = token;
    token = token->next;
    return tok;
}

// 次のトークンがintのときには、トークンを1つ読み進める。
// それ以外の場合にはエラーを報告する。
void expect_int() {
    if (!consume_kind(TK_INT))
        error_at(token->str, "intがありません");
}

// 次のトークンが数値の場合、トークンを1つ読み進めてその数値を返す。
// それ以外の場合にはエラーを報告する。
int expect_number() {
    if(token->kind != TK_NUM)
        error_at(token->str, "数ではありません");
    int val = token->val;
    token = token->next;
    return val;
}

bool at_eof() {
    return token->kind == TK_EOF;
}

// 新しいトークンを作成してcurに繋げる
Token *new_token(TokenKind kind, Token *cur, char *str, int len) {
    Token *tok = calloc(1, sizeof(Token));
    tok->kind = kind;
    tok->str = str;
    tok->len = len;
    cur->next = tok;
    return tok;
}

bool startswith(char *p, char *q) {
    return memcmp(p, q, strlen(q)) == 0;
}

// 変数名の1文字目に使える文字か
bool is_ident1(char c) {
    return isalpha((unsigned char)c) || c == '_';
}

// 変数名の2文字目以降に使える文字か
bool is_ident2(char c) {
    return is_ident1(c) || isdigit((unsigned char)c);
}

// 単語の種類を返す。予約語でなければ変数名（TK_IDENT）とみなす
TokenKind word_kind(char *p, int len) {
    static struct {
        char *name;
        TokenKind kind;
    } keywords[] = {
        {"return", TK_RETURN},
        {"if", TK_IF},
        {"else", TK_ELSE},
        {"while", TK_WHILE},
        {"for", TK_FOR},
        {"int", TK_INT},
    };

    for (int i = 0; i < sizeof(keywords) / sizeof(*keywords); i++)
        if (strlen(keywords[i].name) == len && !memcmp(p, keywords[i].name, len))
            return keywords[i].kind;
    return TK_IDENT;
}

// 入力文字列pをトークナイズしてそれを返す
Token *tokenize() {
    char *p = user_input;
    Token head;
    head.next = NULL;
    Token *cur = &head;

    while(*p) {
        // 空白文字をスキップ
        if(isspace(*p)) {
            p++;
            continue;
        }

        // 二文字の演算子
        if (startswith(p, "==") || startswith(p, "!=") ||
            startswith(p, "<=") || startswith(p, ">=")) {
                cur = new_token(TK_RESERVED, cur, p, 2);
                p += 2;
                continue;
        }
        
        // 一文字の演算子
        if (strchr("+-*/()<>=;{},&", *p)) {
            cur = new_token(TK_RESERVED, cur, p, 1);
            p++;
            continue;
        }
        
        // 変数名または予約語。使える文字が続く限り読む
        if (is_ident1(*p)) {
            char *q = p;
            while (is_ident2(*p))
                p++;
            int len = p - q;
            cur = new_token(word_kind(q, len), cur, q, len);
            continue;
        }

        // 数字
        if (isdigit(*p)) {
            cur = new_token(TK_NUM, cur, p, 0);
            char *q = p;
            cur->val = strtol(p, &p, 10);
            cur->len = p - q;
            continue;
        }

        error_at(p, "トークナイズできません");
    }
    new_token(TK_EOF, cur, p, 0);
    return head.next;
}

//
// Parser
//

// ノード
Node *new_node(NodeKind kind) {
    Node *node = calloc(1, sizeof(Node));
    node->kind = kind;
    return node;
}

// 左辺と右辺を受け取る2項演算子
Node *new_binary(NodeKind kind, Node *lhs, Node *rhs) {
    Node *node = new_node(kind);
    node->lhs = lhs;
    node->rhs = rhs;
    return node;
}

// 数値を受け取る
Node *new_num(int val) {
    Node *node = new_node(ND_NUM);
    node->val = val;
    return node;
}

// 変数を名前で検索する。見つからなければNULLを返す
LVar *find_lvar(Token *tok) {
    for (LVar *var = locals; var; var = var->next)
        if (var->len == tok->len && !memcmp(tok->str, var->name, var->len))
            return var;
    return NULL;
}

// 新しい変数をリストの先頭に追加し、直前の変数の次の8バイトを割り当てる
LVar *new_lvar(Token *tok) {
    LVar *var = calloc(1, sizeof(LVar));
    var->next = locals;
    var->name = tok->str;
    var->len = tok->len;
    var->offset = (locals ? locals->offset : 0) + 8;
    locals = var;
    return var;
}

// 変数を表すノード
Node *new_lvar_node(LVar *var) {
    Node *node = new_node(ND_LVAR);
    node->offset = var->offset;
    return node;
}

// 引数をレジスタで渡せる個数の上限
#define MAX_ARGS 6

Function *function();
Node *params();
Node *block();
Node *declaration();
Node *stmt();
Node *expr();
Node *assign();
Node *equality();
Node *relational();
Node *add();
Node *mul();
Node *unary();
Node *primary();

// program = function*
Function *program() {
    Function *head = NULL;
    Function **tail = &head; // 次に読んだ関数をつなぐ場所
    while (!at_eof()) {
        *tail = function();
        tail = &(*tail)->next;
    }
    return head;
}

// function = "int" ident "(" params? ")" "{" block
Function *function() {
    expect_int();
    Token *tok = consume_ident();
    if (!tok)
        error_at(token->str, "関数名ではありません");

    Function *fn = calloc(1, sizeof(Function));
    fn->name = tok->str;
    fn->name_len = tok->len;
    locals = NULL; // 変数の対応表は関数ごとに作り直す

    expect("(");
    if (!consume(")")) {
        fn->params = params();
        expect(")");
    }
    expect("{");
    fn->body = block();

    // RSPを16の倍数に保つため、サイズを16の倍数に切り上げる
    fn->stack_size = locals ? (locals->offset + 15) / 16 * 16 : 0;
    return fn;
}

// 仮引数。最初から値が入っているローカル変数として扱う
// params = "int" ident ("," "int" ident)*
Node *params() {
    Node *head = NULL;
    Node **tail = &head; // 次に読んだ仮引数をつなぐ場所
    int nparams = 0;
    do {
        expect_int();
        Token *tok = consume_ident();
        if (!tok)
            error_at(token->str, "引数名ではありません");
        if (nparams++ == MAX_ARGS)
            error_at(tok->str, "引数は%d個までです", MAX_ARGS);
        if (find_lvar(tok))
            error_at(tok->str, "引数名が重複しています");
        *tail = new_lvar_node(new_lvar(tok));
        tail = &(*tail)->next;
    } while (consume(","));
    return head;
}

// "{"を読んだ後の、残りの部分を読む
// block = (declaration | stmt)* "}"
Node *block() {
    Node *node = new_node(ND_BLOCK);
    Node **tail = &node->body; // 次に読んだ文をつなぐ場所
    while (!consume("}")) {
        if (at_eof())
            error_at(token->str, "\"}\"がありません");
        *tail = consume_kind(TK_INT) ? declaration() : stmt();
        tail = &(*tail)->next;
    }
    return node;
}

// "int"を読んだ後の、残りの部分を読む
// declaration = "int" ident ";"
Node *declaration() {
    Token *tok = consume_ident();
    if (!tok)
        error_at(token->str, "変数名ではありません");
    if (find_lvar(tok))
        error_at(tok->str, "変数はすでに宣言されています");
    new_lvar(tok);
    expect(";");

    // 場所を割り当てるだけで、実行時にすることはない。空のブロックで表す
    return new_node(ND_BLOCK);
}

// stmt = "return" expr ";"
//      | "if" "(" expr ")" stmt ("else" stmt)?
//      | "while" "(" expr ")" stmt
//      | "for" "(" expr? ";" expr? ";" expr? ")" stmt
//      | "{" block
//      | expr ";"
Node *stmt() {
    Node *node;

    if (consume_kind(TK_IF)) {
        node = new_node(ND_IF);
        expect("(");
        node->cond = expr();
        expect(")");
        node->then = stmt();
        if (consume_kind(TK_ELSE))
            node->els = stmt();
        return node;
    }

    if (consume_kind(TK_WHILE)) {
        node = new_node(ND_WHILE);
        expect("(");
        node->cond = expr();
        expect(")");
        node->then = stmt();
        return node;
    }

    if (consume_kind(TK_FOR)) {
        node = new_node(ND_FOR);
        expect("(");
        // 3つの式はどれも省略できる
        if (!consume(";")) {
            node->init = expr();
            expect(";");
        }
        if (!consume(";")) {
            node->cond = expr();
            expect(";");
        }
        if (!consume(")")) {
            node->inc = expr();
            expect(")");
        }
        node->then = stmt();
        return node;
    }

    if (consume("{"))
        return block();

    if (consume_kind(TK_RETURN))
        node = new_binary(ND_RETURN, expr(), NULL);
    else
        node = expr();
    expect(";");
    return node;
}

// expr = assign
Node *expr() {
    return assign();
}

// assign = equality ("=" assign)?
Node *assign() {
    Node *node = equality();
    if (consume("="))
        node = new_binary(ND_ASSIGN, node, assign());
    return node;
}

// equality = relational ("==" relational | "!=" relational)*
Node *equality() {
    Node *node = relational();

    for (;;) {
        if (consume("==")) {
            node = new_binary(ND_EQ, node, relational());
        }
        else if (consume("!=")) {
            node = new_binary(ND_NE, node, relational());
        }
        else
            return node;
    }
}

// relational = add ("<" add | "<=" add | ">" add | ">=" add)*
Node *relational() {
    Node *node = add();

    for (;;) {
        if (consume("<"))
            node = new_binary(ND_LT, node, add());
        else if (consume("<="))
            node = new_binary(ND_LE, node, add());
        else if (consume(">"))
            node = new_binary(ND_LT, add(), node);
        else if (consume(">="))
            node = new_binary(ND_LE, add(), node);
        else
            return node;
    }
}

// add = mul ("+" mul | "-" mul)*
Node *add() {
    Node *node = mul();

    for(;;) {
        if (consume("+"))
            node = new_binary(ND_ADD, node, mul());
        else if (consume("-"))
            node = new_binary(ND_SUB, node, mul());
        else
            return node;
    }
}

// mul = unary ("*" unary | "/" unary) *
Node *mul() {
    Node *node = unary();

    for(;;) {
        if (consume("*"))
            node = new_binary(ND_MUL, node, unary());
        else if (consume("/"))
            node = new_binary(ND_DIV, node, unary());
        else
            return node;
    }
}

// unary = ("+" | "-" | "*" | "&") unary | primary
Node *unary() {
    if (consume("+"))
        return unary();
    if (consume("-"))
        return new_binary(ND_SUB, new_num(0), unary());
    if (consume("*"))
        return new_binary(ND_DEREF, unary(), NULL);
    if (consume("&"))
        return new_binary(ND_ADDR, unary(), NULL);
    return primary();
}

// 関数名と"("を読んだ後の、残りの部分を読む
// call = ident "(" (expr ("," expr)*)? ")"
Node *call(Token *name) {
    Node *node = new_node(ND_CALL);
    node->funcname = name->str;
    node->funcname_len = name->len;

    if (consume(")"))
        return node;

    Node **tail = &node->args; // 次に読んだ引数をつなぐ場所
    int nargs = 0;
    do {
        if (nargs++ == MAX_ARGS)
            error_at(token->str, "引数は%d個までです", MAX_ARGS);
        *tail = expr();
        tail = &(*tail)->next;
    } while (consume(","));
    expect(")");
    return node;
}

// primary = num | ident | call | "(" expr ")"
Node *primary() {
    // 次のトークンが"("なら、"(" expr ")"のはず
    if (consume("(")) {
        Node *node = expr();
        expect(")");
        return node;
    }

    // 識別子。直後に"("があれば関数呼び出し、なければ変数
    // 変数は、先に宣言されていなければならない
    Token *tok = consume_ident();
    if (tok) {
        if (consume("("))
            return call(tok);

        LVar *var = find_lvar(tok);
        if (!var)
            error_at(tok->str, "宣言されていない変数です");
        return new_lvar_node(var);
    }

    // そうでなければ数値のはず
    return new_num(expect_number());
}
