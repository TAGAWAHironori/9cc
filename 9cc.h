#pragma once

#include <ctype.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//
// parse.c
//

// トークンの種類
typedef enum {
    TK_RESERVED, // 記号
    TK_IDENT, // 識別子（変数名）
    TK_RETURN, // return
    TK_IF, // if
    TK_ELSE, // else
    TK_WHILE, // while
    TK_FOR, // for
    TK_INT, // int
    TK_CHAR, // char
    TK_VOID, // void
    TK_BOOL, // bool
    TK_SIZEOF, // sizeof
    TK_NUM, // 整数トークン
    TK_STR, // 文字列
    TK_EOF, // 入力の終わりを示すトークン
} TokenKind;

typedef struct Token Token;

struct Token {
    TokenKind kind; // トークンの型
    Token *next;    // 次の入力トークン
    int val;        // kindがTK_NUMの場合、その数値
    char *str;      // トークン文字列
    int len;        // トークンの長さ
    char *contents; // kindがTK_STRの場合、文字列の中身（\nなどは変換済み）
    int contents_len; // 中身のバイト数。最後の0は含まない
};

typedef enum {
    ND_ADD, // +
    ND_SUB, // -
    ND_MUL, // *
    ND_DIV, // /
    ND_EQ,  // ==
    ND_NE,  // !=
    ND_LT,  // <
    ND_LE,  // <=
    ND_AND, // &&
    ND_OR,  // ||
    ND_ASSIGN, // = （代入）
    ND_CAST, // lhsの値を、typeの型に変換する
    ND_COMMA, // lhsを計算して捨て、rhsを計算する。値はrhsの値
    ND_LVAR, // ローカル変数
    ND_GVAR, // グローバル変数
    ND_STR, // 文字列
    ND_ADDR, // &a（アドレスを取る）。lhsが対象
    ND_DEREF, // *p（アドレスの中身）。lhsがアドレスの式
    ND_CALL, // 関数呼び出し
    ND_RETURN, // return文。lhsが返す値の式。値を返さなければNULL
    ND_IF, // if文
    ND_WHILE, // while文
    ND_FOR, // for文
    ND_BLOCK, // { ... }
    ND_NUM, // 整数
} NodeKind;

// 型。「intへのポインタへのポインタ」なら PTR -> PTR -> INT とつながる
typedef struct Type Type;
struct Type {
    enum { TY_INT, TY_CHAR, TY_VOID, TY_BOOL, TY_PTR, TY_ARRAY } kind;
    Type *ptr_to; // TY_PTRなら指している先の型、TY_ARRAYなら要素の型。それ以外ならNULL
    int array_size; // kindがTY_ARRAYの場合のみ使う。要素の個数
};

// AST node type
typedef struct Node Node;
struct Node {
    NodeKind kind; // ノードの型
    Node *lhs; // 左辺
    Node *rhs; // 右辺
    Type *type; // 式の値の型。文ならNULL

    // kindがND_IF、ND_WHILE、ND_FORの場合のみ使う（elsはND_IFのみ）
    Node *cond; // 条件式
    Node *then; // 条件が真のときの文
    Node *els;  // 条件が偽のときの文。elseがなければNULL

    // kindがND_FORの場合のみ使う。省略されていればNULL（condも省略できる）
    Node *init; // 最初に1回だけ実行する式
    Node *inc;  // 繰り返すたびに最後に実行する式

    // ブロックの中の文は、bodyから始まりnextでつながる連結リストにする
    Node *body; // kindがND_BLOCKの場合のみ使う。最初の文。空ならNULL
    Node *next; // ブロックの中の次の文、または次の引数。最後ならNULL

    // kindがND_CALLの場合のみ使う
    char *funcname; // 関数名の先頭（入力文字列の中を指す）
    int funcname_len;
    Node *args; // 最初の引数。nextでつながる。なければNULL

    int val; // kindがND_NUMの場合のみ使う
    int offset; // kindがND_LVARの場合のみ使う。RBPからの距離

    // kindがND_GVARの場合のみ使う
    char *name; // 変数名の先頭（入力文字列の中を指す）
    int name_len;

    int str_id; // kindがND_STRの場合のみ使う。ラベルの番号
};

// ローカル変数。名前とスタック上の場所の対応を連結リストで覚えておく
typedef struct LVar LVar;
struct LVar {
    LVar *next; // 次の変数。なければNULL
    char *name; // 変数名の先頭（入力文字列の中を指す）
    int len;    // 変数名の長さ
    Type *type; // 変数の型
    int offset; // RBPからの距離
};

// グローバル変数。スタックではなく、名前（ラベル）で場所を表す
typedef struct GVar GVar;
struct GVar {
    GVar *next; // 次の変数。なければNULL
    char *name; // 変数名の先頭（入力文字列の中を指す）
    int len;    // 変数名の長さ
    Type *type; // 変数の型
};

// プログラムに出てきた文字列。名前がないので、番号でラベルを付ける
typedef struct Str Str;
struct Str {
    Str *next; // 次の文字列。なければNULL
    int id;    // ラベルの番号
    char *contents;
    int len;   // 中身のバイト数。最後の0は含まない
};

// 関数
typedef struct Function Function;
struct Function {
    Function *next; // 次の関数。最後ならNULL
    char *name;     // 関数名の先頭（入力文字列の中を指す）
    int name_len;
    Node *params;   // 最初の仮引数（ND_LVAR）。nextでつながる。なければNULL
    Node *body;     // 関数の本体（ND_BLOCK）
    int stack_size; // ローカル変数の領域の大きさ
};

extern char *filename;   // 入力ファイル名
extern char *user_input; // 入力プログラム
extern Token *token;     // 現在着目しているトークン
extern GVar *globals;    // グローバル変数のリスト
extern Str *strings;     // 文字列のリスト

void error(char *fmt, ...);
void error_at(char *loc, char *fmt, ...);
Token *tokenize();
Function *program();
int size_of(Type *type);
int align_of(Type *type);

//
// codegen.c
//

void codegen(Function *prog);
