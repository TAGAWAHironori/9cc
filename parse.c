#include "9cc.h"

// 入力ファイル名
char *filename;

// 入力プログラム
char *user_input;

// 現在着目しているトークン
Token *token;

// 今読んでいる関数のローカル変数のリスト。先頭が最後に追加した変数
LVar *locals;

// グローバル変数のリスト。先頭が最後に追加した変数
GVar *globals;

// 文字列のリスト。先頭が最後に追加した文字列
Str *strings;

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

// エラー箇所を、ファイル名と行番号、その行の内容と一緒に報告する
//
// hello.c:2:     x = 3;
//                ^ 宣言されていない変数です
void error_at(char *loc, char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);

    // 入力の終わりなら、最後の行の行末を指す
    if (*loc == '\0' && loc > user_input)
        loc--;

    // locを含む行の、始まりと終わりを探す
    char *line = loc;
    while (line > user_input && line[-1] != '\n')
        line--;
    char *end = loc;
    while (*end && *end != '\n')
        end++;

    int line_num = 1;
    for (char *p = user_input; p < line; p++)
        if (*p == '\n')
            line_num++;

    int indent = fprintf(stderr, "%s:%d: ", filename, line_num);
    fprintf(stderr, "%.*s\n", (int)(end - line), line);

    // locの真下まで空白を出力する
    fprintf(stderr, "%*s", indent, "");
    for (char *p = line; p < loc; p++) {
        unsigned char c = *p;
        if (c == '\t')
            fprintf(stderr, "\t");
        else if (c >= 0xe0) // 日本語などの文字の1バイト目。画面では2文字分の幅になる
            fprintf(stderr, "  ");
        else if (c < 0x80 || c >= 0xc0) // 2バイト目以降は数えない
            fprintf(stderr, " ");
    }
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

// 型の始まりになるトークンか
bool is_type(Token *tok) {
    return tok->kind == TK_INT || tok->kind == TK_CHAR;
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
    return strncmp(p, q, strlen(q)) == 0;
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
        {"char", TK_CHAR},
        {"sizeof", TK_SIZEOF},
    };

    for (int i = 0; i < sizeof(keywords) / sizeof(*keywords); i++)
        if (strlen(keywords[i].name) == len && !memcmp(p, keywords[i].name, len))
            return keywords[i].kind;
    return TK_IDENT;
}

// "\\"の次の文字cが表す文字を返す。locはエラーを報告する場所
char escape_char(char c, char *loc) {
    switch (c) {
    case 'n':
        return '\n';
    case 't':
        return '\t';
    case '0':
        return '\0';
    case '\\':
    case '"':
        return c;
    }
    error_at(loc, "対応していないエスケープ文字です");
    return 0;
}

// 文字列を読んでトークンを作る。pは始まりの"を指している
Token *read_string(Token *cur, char *p) {
    char *start = p++;
    char *buf = calloc(1, strlen(p) + 1); // 中身が残りの入力より長くなることはない
    int len = 0;
    while (*p != '"') {
        if (*p == '\0' || *p == '\n')
            error_at(start, "文字列が閉じられていません");
        if (*p == '\\') {
            buf[len++] = escape_char(p[1], p);
            p += 2;
        } else {
            buf[len++] = *p++;
        }
    }
    p++; // 終わりの"

    Token *tok = new_token(TK_STR, cur, start, p - start);
    tok->contents = buf;
    tok->contents_len = len;
    return tok;
}

// 入力文字列pをトークナイズしてそれを返す
Token *tokenize() {
    char *p = user_input;
    Token head;
    head.next = NULL;
    Token *cur = &head;

    while(*p) {
        // 空白文字をスキップ
        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        }

        // 行コメントをスキップ。行末まで読み飛ばす
        if (startswith(p, "//")) {
            while (*p && *p != '\n')
                p++;
            continue;
        }

        // ブロックコメントをスキップ。最初に見つかった"*/"で終わる
        if (startswith(p, "/*")) {
            char *end = strstr(p + 2, "*/");
            if (!end)
                error_at(p, "コメントが閉じられていません");
            p = end + 2;
            continue;
        }

        // 二文字の演算子
        if (startswith(p, "==") || startswith(p, "!=") ||
            startswith(p, "<=") || startswith(p, ">=") ||
            startswith(p, "+=") || startswith(p, "-=") ||
            startswith(p, "*=") || startswith(p, "/=") ||
            startswith(p, "++") || startswith(p, "--") ||
            startswith(p, "&&") || startswith(p, "||")) {
                cur = new_token(TK_RESERVED, cur, p, 2);
                p += 2;
                continue;
        }
        
        // 一文字の演算子
        if (strchr("+-*/()<>=;{},&[]!", *p)) {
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

        // 文字列
        if (*p == '"') {
            cur = read_string(cur, p);
            p += cur->len;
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

Type *new_type_int() {
    Type *type = calloc(1, sizeof(Type));
    type->kind = TY_INT;
    return type;
}

Type *new_type_char() {
    Type *type = calloc(1, sizeof(Type));
    type->kind = TY_CHAR;
    return type;
}

// ptr_toを指すポインタの型
Type *new_type_ptr(Type *ptr_to) {
    Type *type = calloc(1, sizeof(Type));
    type->kind = TY_PTR;
    type->ptr_to = ptr_to;
    return type;
}

// 要素がelemの、個数sizeの配列の型
Type *new_type_array(Type *elem, int size) {
    Type *type = calloc(1, sizeof(Type));
    type->kind = TY_ARRAY;
    type->ptr_to = elem;
    type->array_size = size;
    return type;
}

// ポインタとして計算できる型か。配列は、先頭の要素へのポインタとして扱う
bool is_pointer(Type *type) {
    return type->ptr_to != NULL;
}

// 左辺と右辺を受け取る2項演算子。値の型はintとする
Node *new_binary(NodeKind kind, Node *lhs, Node *rhs) {
    Node *node = new_node(kind);
    node->type = new_type_int();
    node->lhs = lhs;
    node->rhs = rhs;
    return node;
}

// 数値を受け取る
Node *new_num(int val) {
    Node *node = new_node(ND_NUM);
    node->type = new_type_int();
    node->val = val;
    return node;
}

// 型の大きさ（バイト数）
int size_of(Type *type) {
    switch (type->kind) {
    case TY_CHAR:
        return 1;
    case TY_INT:
        return 4;
    case TY_ARRAY:
        return type->array_size * size_of(type->ptr_to);
    default: // TY_PTR
        return 8;
    }
}

// 変数を置くアドレスは、この値の倍数にする。配列なら要素1つ分に合わせる
int align_of(Type *type) {
    return type->kind == TY_ARRAY ? align_of(type->ptr_to) : size_of(type);
}

// nを、align以上の最も近いalignの倍数に切り上げる
int align_to(int n, int align) {
    return (n + align - 1) / align * align;
}

// ポインタに足し引きする整数を、「要素の個数」から「バイト数」に直す
Node *scale(Node *num, Type *ptr) {
    return new_binary(ND_MUL, num, new_num(size_of(ptr->ptr_to)));
}

// 足し算。ポインタ + n は、n個先の要素のアドレスになる
Node *new_add(Node *lhs, Node *rhs, char *loc) {
    bool lptr = is_pointer(lhs->type);
    bool rptr = is_pointer(rhs->type);
    if (lptr && rptr)
        error_at(loc, "ポインタどうしは足せません");

    Type *ty = rptr ? rhs->type : lhs->type;
    if (lptr)
        rhs = scale(rhs, ty);
    if (rptr)
        lhs = scale(lhs, ty);
    Node *node = new_binary(ND_ADD, lhs, rhs);
    if (lptr || rptr)
        node->type = new_type_ptr(ty->ptr_to); // 配列 + n も、値はポインタになる
    return node;
}

// 引き算。ポインタ - n は、n個前の要素のアドレスになる。
// ポインタ - ポインタ は、間にある要素の個数になる
Node *new_sub(Node *lhs, Node *rhs, char *loc) {
    bool lptr = is_pointer(lhs->type);
    bool rptr = is_pointer(rhs->type);
    if (!lptr && rptr)
        error_at(loc, "整数からポインタは引けません");

    if (lptr && rptr) {
        Node *bytes = new_binary(ND_SUB, lhs, rhs);
        return new_binary(ND_DIV, bytes, new_num(size_of(lhs->type->ptr_to)));
    }

    Type *ty = lhs->type;
    if (lptr)
        rhs = scale(rhs, ty);
    Node *node = new_binary(ND_SUB, lhs, rhs);
    if (lptr)
        node->type = new_type_ptr(ty->ptr_to);
    return node;
}

// ポインタの指す先。ptrの型はポインタか配列でなければならない
Node *new_deref(Node *ptr) {
    Node *node = new_binary(ND_DEREF, ptr, NULL);
    node->type = ptr->type->ptr_to; // ポインタを1段はがす
    return node;
}

// nodeの置き場所のアドレス
Node *new_addr(Node *node) {
    Node *addr = new_binary(ND_ADDR, node, NULL);
    addr->type = new_type_ptr(node->type); // ポインタで1段包む
    return addr;
}

// 代入。式の値の型は、左辺の型と同じ
Node *new_assign(Node *lhs, Node *rhs) {
    Node *node = new_binary(ND_ASSIGN, lhs, rhs);
    node->type = lhs->type;
    return node;
}

// 変数を名前で検索する。見つからなければNULLを返す
LVar *find_lvar(Token *tok) {
    for (LVar *var = locals; var; var = var->next)
        if (var->len == tok->len && !memcmp(tok->str, var->name, var->len))
            return var;
    return NULL;
}

// 新しい変数をリストの先頭に追加し、直前の変数の次の場所を割り当てる
LVar *new_lvar(Token *tok, Type *type) {
    LVar *var = calloc(1, sizeof(LVar));
    var->next = locals;
    var->name = tok->str;
    var->len = tok->len;
    var->type = type;
    // intは4の倍数、ポインタは8の倍数のアドレスに置く。charはどこでもよい
    int end = (locals ? locals->offset : 0) + size_of(type);
    var->offset = align_to(end, align_of(type));
    locals = var;
    return var;
}

// グローバル変数を名前で検索する。見つからなければNULLを返す
GVar *find_gvar(Token *tok) {
    for (GVar *var = globals; var; var = var->next)
        if (var->len == tok->len && !memcmp(tok->str, var->name, var->len))
            return var;
    return NULL;
}

// グローバル変数を表すノード
Node *new_gvar_node(GVar *var) {
    Node *node = new_node(ND_GVAR);
    node->type = var->type;
    node->name = var->name;
    node->name_len = var->len;
    return node;
}

// 文字列を表すノード。中身をリストに追加し、charの配列として扱う
Node *new_str_node(Token *tok) {
    Str *str = calloc(1, sizeof(Str));
    str->next = strings;
    str->id = strings ? strings->id + 1 : 0;
    str->contents = tok->contents;
    str->len = tok->contents_len;
    strings = str;

    Node *node = new_node(ND_STR);
    node->type = new_type_array(new_type_char(), str->len + 1); // 最後の0の分も数える
    node->str_id = str->id;
    return node;
}

// ローカル変数を表すノード
Node *new_lvar_node(LVar *var) {
    Node *node = new_node(ND_LVAR);
    node->type = var->type;
    node->offset = var->offset;
    return node;
}

// 計算の途中の値を入れておくための、名前のない変数を作る
LVar *new_tmp(Type *type) {
    Token no_name = {0}; // 長さ0の名前なので、プログラムから使われることはない
    return new_lvar(&no_name, type);
}

// 2つの式を順に計算する。値は後ろの式の値
Node *new_comma(Node *first, Node *second) {
    Node *node = new_binary(ND_COMMA, first, second);
    node->type = second->type;
    return node;
}

// 演算子の記号に合わせて、2項演算のノードを作る
Node *new_arith(char op, Node *lhs, Node *rhs, char *loc) {
    switch (op) {
    case '+':
        return new_add(lhs, rhs, loc);
    case '-':
        return new_sub(lhs, rhs, loc);
    case '*':
        return new_binary(ND_MUL, lhs, rhs);
    default:
        return new_binary(ND_DIV, lhs, rhs);
    }
}

// a op= b を、tmp = &a, *tmp = *tmp op b に置き換える
// a[i++] += 1 のような式で、左辺を2回計算しないようにするため
Node *new_op_assign(char op, Node *lhs, Node *rhs, char *loc) {
    if (lhs->type->kind == TY_ARRAY)
        error_at(loc, "配列そのものには代入できません");
    LVar *tmp = new_tmp(new_type_ptr(lhs->type));
    Node *addr = new_assign(new_lvar_node(tmp), new_addr(lhs));
    Node *value = new_arith(op, new_deref(new_lvar_node(tmp)), rhs, loc);
    return new_comma(addr, new_assign(new_deref(new_lvar_node(tmp)), value));
}

// a++ を、tmp = &a, old = *tmp, *tmp = old + 1, old に置き換える
// 式の値は、増やす前の値になる。opが'-'ならa--
Node *new_post_inc(char op, Node *lhs, char *loc) {
    if (lhs->type->kind == TY_ARRAY)
        error_at(loc, "配列そのものには代入できません");
    LVar *tmp = new_tmp(new_type_ptr(lhs->type));
    LVar *old = new_tmp(lhs->type);
    Node *addr = new_assign(new_lvar_node(tmp), new_addr(lhs));
    Node *save = new_assign(new_lvar_node(old), new_deref(new_lvar_node(tmp)));
    Node *value = new_arith(op, new_lvar_node(old), new_num(1), loc);
    Node *update = new_assign(new_deref(new_lvar_node(tmp)), value);
    return new_comma(addr, new_comma(save, new_comma(update, new_lvar_node(old))));
}

// 引数をレジスタで渡せる個数の上限
#define MAX_ARGS 6

Function *function(Token *tok);
void global_var(Type *ty, Token *tok);
Node *params();
Type *type();
Type *array_suffix(Type *ty);
void check_array_size(Type *ty, Token *name);
Node *block();
Node *declaration();
Node *stmt();
Node *expr();
Node *assign();
Node *logor();
Node *logand();
Node *equality();
Node *relational();
Node *add();
Node *mul();
Node *unary();
Node *postfix();
Node *primary();

// 関数もグローバル変数も「型 名前」で始まるので、その次が"("かどうかで見分ける
// program = (type ident (function | global_var))*
Function *program() {
    Function *head = NULL;
    Function **tail = &head; // 次に読んだ関数をつなぐ場所
    while (!at_eof()) {
        char *loc = token->str;
        Type *ty = type();
        Token *tok = consume_ident();
        if (!tok)
            error_at(token->str, "関数名か変数名ではありません");
        if (!consume("(")) {
            global_var(ty, tok);
            continue;
        }
        if (ty->kind != TY_INT)
            error_at(loc, "int以外を返す関数はまだ使えません");
        *tail = function(tok);
        tail = &(*tail)->next;
    }
    return head;
}

// 型と変数名を読んだ後の、残りの部分を読む
// global_var = array_suffix ";"
void global_var(Type *ty, Token *tok) {
    if (find_gvar(tok))
        error_at(tok->str, "変数はすでに宣言されています");
    GVar *var = calloc(1, sizeof(GVar));
    var->next = globals;
    var->name = tok->str;
    var->len = tok->len;
    var->type = array_suffix(ty);
    check_array_size(var->type, tok);
    globals = var;
    expect(";");
}

// 型と関数名と"("を読んだ後の、残りの部分を読む
// function = params? ")" "{" block
Function *function(Token *tok) {
    Function *fn = calloc(1, sizeof(Function));
    fn->name = tok->str;
    fn->name_len = tok->len;
    locals = NULL; // 変数の対応表は関数ごとに作り直す

    if (!consume(")")) {
        fn->params = params();
        expect(")");
    }
    expect("{");
    fn->body = block();

    // RSPを16の倍数に保つため、サイズを16の倍数に切り上げる
    fn->stack_size = locals ? align_to(locals->offset, 16) : 0;
    return fn;
}

// 仮引数。最初から値が入っているローカル変数として扱う
// params = type ident ("," type ident)*
Node *params() {
    Node *head = NULL;
    Node **tail = &head; // 次に読んだ仮引数をつなぐ場所
    int nparams = 0;
    do {
        Type *ty = type();
        Token *tok = consume_ident();
        if (!tok)
            error_at(token->str, "引数名ではありません");
        if (nparams++ == MAX_ARGS)
            error_at(tok->str, "引数は%d個までです", MAX_ARGS);
        if (find_lvar(tok))
            error_at(tok->str, "引数名が重複しています");
        *tail = new_lvar_node(new_lvar(tok, ty));
        tail = &(*tail)->next;
    } while (consume(","));
    return head;
}

// "*"が1つ付くたびに、ポインタの型で1段包む
// type = ("int" | "char") "*"*
Type *type() {
    Type *ty;
    if (consume_kind(TK_INT))
        ty = new_type_int();
    else if (consume_kind(TK_CHAR))
        ty = new_type_char();
    else
        error_at(token->str, "型がありません");
    while (consume("*"))
        ty = new_type_ptr(ty);
    return ty;
}

// "{"を読んだ後の、残りの部分を読む
// block = (declaration | stmt)* "}"
Node *block() {
    Node *node = new_node(ND_BLOCK);
    Node **tail = &node->body; // 次に読んだ文をつなぐ場所
    while (!consume("}")) {
        if (at_eof())
            error_at(token->str, "\"}\"がありません");
        *tail = is_type(token) ? declaration() : stmt();
        tail = &(*tail)->next;
    }
    return node;
}

// 変数名の後ろに"["があれば、配列の型にする。個数が省略されていれば0にしておく
// array_suffix = ("[" num? "]")?
Type *array_suffix(Type *ty) {
    if (!consume("["))
        return ty;
    if (consume("]"))
        return new_type_array(ty, 0);
    char *loc = token->str;
    int size = expect_number();
    if (size < 1)
        error_at(loc, "配列の要素は1個以上必要です");
    expect("]");
    return new_type_array(ty, size);
}

// 配列の個数が決まっていなければエラーにする
void check_array_size(Type *ty, Token *name) {
    if (ty->kind == TY_ARRAY && ty->array_size == 0)
        error_at(name->str, "配列の個数が分かりません");
}

// 配列の初期値を読み、nextでつないだリストにして返す
// array_init = str | "{" (expr ("," expr)* ","?)? "}"
Node *array_init(Type *ty) {
    Node *head = NULL;
    Node **tail = &head; // 次に読んだ値をつなぐ場所

    // charの配列は文字列で初期化できる。1文字ずつの値に分ける
    if (ty->ptr_to->kind == TY_CHAR && token->kind == TK_STR) {
        // 文字数と要素の個数が同じときだけは、最後の0を入れない（Cの決まり）
        int len = token->contents_len;
        int count = ty->array_size == len && len > 0 ? len : len + 1;
        for (int i = 0; i < count; i++) {
            *tail = new_num(token->contents[i]);
            tail = &(*tail)->next;
        }
        token = token->next;
        return head;
    }

    expect("{");
    while (!consume("}")) {
        *tail = expr();
        tail = &(*tail)->next;
        if (!consume(",")) {
            expect("}");
            break;
        }
    }
    return head;
}

// 配列varの各要素に、valuesの値を順に代入する文のリストを作る
// 値が足りない分の要素には0を入れる
Node *assign_array(LVar *var, Node *values, char *loc) {
    Node *head = NULL;
    Node **tail = &head;
    for (int i = 0; i < var->type->array_size; i++) {
        Node *value = values ? values : new_num(0);
        if (values)
            values = values->next;
        value->next = NULL;

        Node *elem = new_deref(new_add(new_lvar_node(var), new_num(i), loc));
        *tail = new_assign(elem, value);
        tail = &(*tail)->next;
    }
    return head;
}

// declaration = type ident array_suffix ("=" (array_init | expr))? ";"
Node *declaration() {
    Type *ty = type();
    Token *tok = consume_ident();
    if (!tok)
        error_at(token->str, "変数名ではありません");
    if (find_lvar(tok))
        error_at(tok->str, "変数はすでに宣言されています");
    ty = array_suffix(ty);

    // 場所を割り当てるだけなら、実行時にすることはない。空のブロックで表す
    Node *node = new_node(ND_BLOCK);

    // 初期化は、宣言の直後に代入を書いたものとして扱う
    if (consume("=")) {
        if (ty->kind == TY_ARRAY) {
            char *loc = token->str;
            Node *values = array_init(ty);
            int count = 0;
            for (Node *v = values; v; v = v->next)
                count++;
            if (ty->array_size == 0)
                ty->array_size = count; // 個数の省略。初期値の個数に合わせる
            if (count > ty->array_size)
                error_at(loc, "初期値が配列の要素より多くあります");
            check_array_size(ty, tok);
            node->body = assign_array(new_lvar(tok, ty), values, loc);
        } else {
            LVar *var = new_lvar(tok, ty);
            node->body = new_assign(new_lvar_node(var), expr());
        }
    } else {
        check_array_size(ty, tok);
        new_lvar(tok, ty);
    }
    expect(";");
    return node;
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

// assign = logor (("=" | "+=" | "-=" | "*=" | "/=") assign)?
Node *assign() {
    char *loc = token->str;
    Node *node = logor();
    if (consume("=")) {
        if (node->type->kind == TY_ARRAY)
            error_at(loc, "配列そのものには代入できません");
        return new_assign(node, assign());
    }
    if (consume("+="))
        return new_op_assign('+', node, assign(), loc);
    if (consume("-="))
        return new_op_assign('-', node, assign(), loc);
    if (consume("*="))
        return new_op_assign('*', node, assign(), loc);
    if (consume("/="))
        return new_op_assign('/', node, assign(), loc);
    return node;
}

// logor = logand ("||" logand)*
Node *logor() {
    Node *node = logand();
    while (consume("||"))
        node = new_binary(ND_OR, node, logand());
    return node;
}

// logand = equality ("&&" equality)*
Node *logand() {
    Node *node = equality();
    while (consume("&&"))
        node = new_binary(ND_AND, node, equality());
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
        char *loc = token->str; // エラーの場所として演算子の位置を覚えておく
        if (consume("+"))
            node = new_add(node, mul(), loc);
        else if (consume("-"))
            node = new_sub(node, mul(), loc);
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

// "sizeof"を読んだ後の、残りの部分を読む
// 型の大きさはコンパイル時に決まるので、ただの数値になる。式は実行されない
// size = "sizeof" ("(" type ")" | unary)
Node *size() {
    if (token->next && is_type(token->next) && consume("(")) {
        Type *ty = type();
        expect(")");
        return new_num(size_of(ty));
    }
    return new_num(size_of(unary()->type));
}

// unary = ("+" | "-" | "*" | "&" | "!" | "++" | "--") unary | size | postfix
Node *unary() {
    if (consume_kind(TK_SIZEOF))
        return size();
    if (consume("+"))
        return unary();
    char *loc = token->str;
    if (consume("-"))
        return new_sub(new_num(0), unary(), loc);
    if (consume("*")) {
        loc = token->str;
        Node *ptr = unary();
        if (!is_pointer(ptr->type))
            error_at(loc, "ポインタではないものに*は付けられません");
        return new_deref(ptr);
    }
    if (consume("&"))
        return new_addr(unary());
    // !a は a == 0 と同じ
    if (consume("!"))
        return new_binary(ND_EQ, unary(), new_num(0));
    // ++a は a += 1 と同じ
    if (consume("++"))
        return new_op_assign('+', unary(), new_num(1), loc);
    if (consume("--"))
        return new_op_assign('-', unary(), new_num(1), loc);
    return postfix();
}

// a[i]は*(a+i)の別の書き方なので、その形の木に置き換える
// postfix = primary ("[" expr "]" | "++" | "--")*
Node *postfix() {
    Node *node = primary();
    for (;;) {
        char *loc = token->str;
        if (consume("++")) {
            node = new_post_inc('+', node, loc);
            continue;
        }
        if (consume("--")) {
            node = new_post_inc('-', node, loc);
            continue;
        }
        if (!consume("["))
            return node;
        node = new_add(node, expr(), loc);
        if (!is_pointer(node->type))
            error_at(loc, "配列でもポインタでもないものに[ ]は付けられません");
        node = new_deref(node);
        expect("]");
    }
}

// 関数名と"("を読んだ後の、残りの部分を読む
// call = ident "(" (expr ("," expr)*)? ")"
Node *call(Token *name) {
    Node *node = new_node(ND_CALL);
    node->type = new_type_int(); // 関数が返す値は、今はintだけ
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

// primary = num | str | ident | call | "(" expr ")"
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

        // 同じ名前があれば、ローカル変数を優先する
        LVar *lvar = find_lvar(tok);
        if (lvar)
            return new_lvar_node(lvar);
        GVar *gvar = find_gvar(tok);
        if (gvar)
            return new_gvar_node(gvar);
        error_at(tok->str, "宣言されていない変数です");
    }

    if (token->kind == TK_STR) {
        Node *node = new_str_node(token);
        token = token->next;
        return node;
    }

    // そうでなければ数値のはず
    return new_num(expect_number());
}
