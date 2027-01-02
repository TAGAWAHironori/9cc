#!/bin/bash
assert() {
    expected="$1"
    input="$2"

    ./9cc - <<< "$input" > tmp.s
    cc -o tmp tmp.s tmp_helper.o
    ./tmp
    actual="$?"

    if [ "$actual" = "$expected" ]; then
        echo "$input => $actual"
    else
        echo "$input => $expected expected, but got $actual"
        exit 1
    fi 
}

# 画面に出力される内容を確かめる
assert_output() {
    expected="$1"
    input="$2"

    ./9cc - <<< "$input" > tmp.s
    cc -o tmp tmp.s tmp_helper.o
    actual="$(./tmp)"

    if [ "$actual" = "$expected" ]; then
        echo "$input => output OK"
    else
        echo "$input => \"$expected\" expected, but got \"$actual\""
        exit 1
    fi
}

# コンパイルエラーになり、メッセージに指定した文が含まれることを確かめる
assert_error() {
    expected="$1"
    input="$2"

    if message=$(./9cc - <<< "$input" 2>&1 >/dev/null); then
        echo "$input => error expected, but compiled"
        exit 1
    fi
    if [[ "$message" != *"$expected"* ]]; then
        echo "$input => \"$expected\" expected, but got: $message"
        exit 1
    fi
    echo "$input => error: $expected"
}

# 関数呼び出しのテストで使う関数
cc -c -o tmp_helper.o test_helper.c || exit 1

assert 0 'int main() { 0; }'
assert 42 'int main() { 42; }'
assert 21 'int main() { 5+20-4; }'
assert 41 'int main() {  12 + 34 - 5 ; }'
assert 47 'int main() { 5+6*7; }'
assert 15 'int main() { 5*(9-6); }'
assert 4 'int main() { (3+5)/2; }'
assert 10 'int main() { -10+20; }'
assert 10 'int main() { - -10; }'
assert 10 'int main() { - - +10; }'

assert 0 'int main() { 0==1; }'
assert 1 'int main() { 42==42; }'
assert 1 'int main() { 0!=1; }'
assert 0 'int main() { 42!=42; }'

assert 1 'int main() { 0<1; }'
assert 0 'int main() { 1<1; }'
assert 0 'int main() { 2<1; }'
assert 1 'int main() { 0<=1; }'
assert 1 'int main() { 1<=1; }'
assert 0 'int main() { 2<=1; }'

assert 0 'int main() { 0>1; }'
assert 0 'int main() { 1>1; }'
assert 1 'int main() { 2>1; }'
assert 0 'int main() { 0>=1; }'
assert 1 'int main() { 1>=1; }'
assert 1 'int main() { 2>=1; }'

assert 3 'int main() { 1; 2; 3; }'
assert 3 'int main() { int a; a=3; }'
assert 5 'int main() { int a; a=3; a+2; }'
assert 14 'int main() { int a; int b; a=3; b=5*6-8; a+b/2; }'
assert 8 'int main() { int a; int z; a=3; z=5; a+z; }'
assert 6 'int main() { int a; int b; a=b=3; a+b; }'
assert 7 'int main() { int a; a=1; a=a+6; a; }'
assert 1 'int main() { int a; a=3; a==3; }'

assert 3 'int main() { int foo; int bar; foo=1; bar=2; foo+bar; }'
assert 12 'int main() { int foo; int foobar; foo=1; foobar=2; foo*10+foobar; }'
assert 21 'int main() { int foobar; int foo; foobar=1; foo=2; foo*10+foobar; }'
assert 5 'int main() { int a1; int _b; a1=2; _b=3; a1+_b; }'
assert 7 'int main() { int Foo; int foo; Foo=3; foo=4; Foo+foo; }'
assert 6 'int main() { int foo; int bar; foo=1; bar=2; foo=foo+3; foo+bar; }'

assert 5 'int main() { return 5; return 6; }'
assert 14 'int main() { int a; int b; a=3; b=5*6-8; return a+b/2; }'
assert 3 'int main() { int a; a=3; return a; a=10; }'
assert 7 'int main() { int returnx; returnx=7; return returnx; }'

assert 2 'int main() { int a; int b; a=1; b=0; if (a) b=2; return b; }'
assert 0 'int main() { int a; int b; a=0; b=0; if (a) b=2; return b; }'
assert 1 'int main() { int a; int b; a=5; if (a) b=1; else b=2; return b; }'
assert 2 'int main() { int a; int b; a=0; if (a) b=1; else b=2; return b; }'
assert 3 'int main() { if (1<2) return 3; return 4; }'
assert 4 'int main() { if (1>2) return 3; return 4; }'
assert 2 'int main() { int a; a=2; if (a==1) return 1; else if (a==2) return 2; else return 3; }'
assert 3 'int main() { int a; a=9; if (a==1) return 1; else if (a==2) return 2; else return 3; }'
assert 5 'int main() { int a; a=5; if (1) if (0) a=6; else a=a; return a; }'
assert 7 'int main() { int a; a=5; if (1) if (0) a=6; else a=7; return a; }'
assert 5 'int main() { int a; a=5; if (0) if (0) a=6; else a=7; return a; }'
assert 9 'int main() { int iff; int else1; iff=4; else1=5; return iff+else1; }'

assert 0 'int main() { int a; a=5; while (a) a=a-1; return a; }'
assert 10 'int main() { int a; a=0; while (a<10) a=a+1; return a; }'
assert 3 'int main() { int a; a=3; while (0) a=9; return a; }'
assert 7 'int main() { int a; a=0; while (1) if (a==7) return a; else a=a+1; }'
assert 6 'int main() { int a; int b; a=0; b=0; while (a<3) if (b<2) b=b+1; else a=a+(b=1); return a*2; }'
assert 12 'int main() { int a; a=0; while (a<5) a=a+1; while (a<12) a=a+1; return a; }'
assert 5 'int main() { int a; a=0; while (a<5) while (a<5) a=a+1; return a; }'
assert 160 'int main() { int a; a=0; while (a<100000) a=a+1; return a; }'
assert 4 'int main() { int while1; while1=4; return while1; }'

assert 10 'int main() { int s; int i; s=0; for (i=1; i<5; i=i+1) s=s+i; return s; }'
assert 5 'int main() { int i; for (i=0; i<5; i=i+1) 1; return i; }'
assert 3 'int main() { int i; i=3; for (; i<2; i=i+1) i=9; return i; }'
assert 6 'int main() { int i; i=0; for (; i<6;) i=i+1; return i; }'
assert 8 'int main() { int i; i=0; for (;;) if (i==8) return i; else i=i+1; }'
assert 12 'int main() { int s; int i; int j; s=0; for (i=0; i<3; i=i+1) for (j=0; j<4; j=j+1) s=s+1; return s; }'
assert 7 'int main() { int for1; for1=7; return for1; }'

assert 3 'int main() { { 1; 2; 3; } }'
assert 6 'int main() { int a; int b; int c; { a=1; b=2; c=3; } return a+b+c; }'
assert 10 'int main() { int a; int b; a=0; b=0; while (a<5) { a=a+1; b=b+2; } return b; }'
assert 45 'int main() { int s; int i; int t; s=0; for (i=0; i<10; i=i+1) { t=i; s=s+t; } return s; }'
assert 3 'int main() { int a; int b; int c; a=1; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c; }'
assert 11 'int main() { int a; int b; int c; a=0; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c; }'
assert 5 'int main() { {{{ return 5; }}} }'
assert 4 'int main() { int a; a=4; {} while (0) {} return a; }'
assert 3 'int main() { int a; a=0; while (1) { a=a+1; if (a==3) { return a; } } }'

assert 3 'int main() { ret3(); }'
assert 8 'int main() { return plus(3, 5); }'
assert 2 'int main() { return minus(5, 3); }'
assert 6 'int main() { return plus(1, 2+3); }'
assert 91 'int main() { return weighted6(1, 2, 3, 4, 5, 6); }'
assert 10 'int main() { return plus(plus(1, 2), plus(3, 4)); }'
assert 7 'int main() { int a; int b; a=3; b=4; return plus(a, b); }'
assert 5 'int main() { int ret3; ret3=2; return ret3()+ret3; }'
assert 1 'int main() { return is_aligned(); }'
assert 1 'int main() { int a; a=1; return is_aligned(); }'
assert 2 'int main() { return 1+is_aligned(); }'
assert 3 'int main() { return 1+(1+is_aligned()); }'
assert 4 'int main() { return plus(3, is_aligned()); }'
assert 10 'int main() { int s; int i; s=0; for (i=0; i<5; i=i+1) { s=plus(s, i); } return s; }'

assert 5 'int five() { return 5; } int main() { return five(); }'
assert 5 'int main() { return five(); } int five() { return 5; }'
assert 7 'int sum(int x, int y) { return x+y; } int main() { return sum(3, 4); }'
assert 2 'int diff(int x, int y) { return x-y; } int main() { return diff(5, 3); }'
assert 91 'int w(int a, int b, int c, int d, int e, int f) { return a+b*2+c*3+d*4+e*5+f*6; } int main() { return w(1,2,3,4,5,6); }'
assert 2 'int foo() { int a; a=1; return a; } int main() { int b; int a; b=5; a=2; foo(); return a; }'
assert 1 'int foo(int a) { a=9; return a; } int main() { int a; a=1; foo(a); return a; }'
assert 120 'int fact(int n) { if (n==0) return 1; return n*fact(n-1); } int main() { return fact(5); }'
assert 55 'int fib(int n) { if (n<2) return n; return fib(n-1)+fib(n-2); } int main() { return fib(10); }'
assert 1 'int even(int n) { if (n==0) return 1; return odd(n-1); } int odd(int n) { if (n==0) return 0; return even(n-1); } int main() { return even(10); }'
assert 2 'int foo(int a) { return 1+is_aligned(); } int main() { return foo(1); }'

assert 3 'int main() { int a; int *p; a=3; p=&a; return *p; }'
assert 3 'int main() { int a; a=3; return *&a; }'
assert 7 'int main() { int a; int *p; a=3; p=&a; *p=7; return a; }'
assert 8 'int main() { int a; int *p; a=3; p=&a; *p=*p+5; return a; }'
assert 9 'int main() { int a; int *p; int **q; a=3; p=&a; q=&p; **q=9; return a; }'
assert 1 'int main() { int a; int *p; a=3; p=&a; return &*p==&a; }'
assert 3 'int main() { int x; int y; int *z; x=3; y=5; z=&y+1; return *z; }'
assert 6 'int main() { int a; int *p; a=2; p=&a; return 3**p; }'
assert 5 'int set(int *p) { *p=5; return 0; } int main() { int a; a=1; set(&a); return a; }'
assert 12 'int swap(int *p, int *q) { int t; t=*p; *p=*q; *q=t; return 0; } int main() { int a; int b; a=2; b=1; swap(&a, &b); return a*10+b; }'

assert 3 'int main() { int a; a=1; int b; b=2; return a+b; }'
assert 4 'int main() { int a; a=0; while (a<4) { int b; b=1; a=a+b; } return a; }'
assert 7 'int main() { int int1; int1=7; return int1; }'
assert 6 'int foo(int a) { int b; b=a*2; return b; } int main() { int a; a=3; return foo(a); }'

assert 4 'int main() { int a; int *p; int **q; int ***r; a=1; p=&a; q=&p; r=&q; ***r=4; return a; }'
assert 3 'int main() { int a; int *p; int *q; a=3; q=p=&a; return *q; }'
assert 6 'int main() { int a; int *p; a=3; return *(p=&a)*2; }'
assert 5 'int get(int **q) { return **q; } int main() { int a; int *p; a=5; p=&a; return get(&p); }'

assert 3 'int main() { int x; int y; x=3; y=5; return *(1+&y); }'
assert 5 'int main() { int x; int y; x=3; y=5; return *(&x-1); }'
assert 7 'int main() { int x; int y; int z; x=7; y=5; z=3; return *(&z+2); }'
assert 7 'int main() { int x; int y; int z; x=7; y=5; z=3; return *(&z+1+1); }'
assert 9 'int main() { int x; int y; x=3; y=5; *(&y+1)=9; return x; }'
assert 2 'int main() { int x; int y; int z; return &x-&z; }'
assert 1 'int main() { int x; int y; int z; return &z-&x==-2; }'
assert 15 'int main() { int x; int y; int z; int *p; int s; x=7; y=5; z=3; s=0; for (p=&z; p<=&x; p=p+1) s=s+*p; return s; }'
assert 4 'int main() { int a; int *p; int *q; int **r; a=4; p=&a; q=0; r=&q; return **(r+1); }'

assert 4 'int main() { int x; return sizeof(x); }'
assert 4 'int main() { int x; return sizeof x; }'
assert 8 'int main() { int *p; return sizeof(p); }'
assert 4 'int main() { int *p; return sizeof(*p); }'
assert 8 'int main() { int **q; return sizeof(*q); }'
assert 8 'int main() { int x; return sizeof(&x); }'
assert 8 'int main() { int *p; return sizeof(p+1); }'
assert 4 'int main() { return sizeof(1); }'
assert 4 'int main() { return sizeof(int); }'
assert 8 'int main() { return sizeof(int*); }'
assert 5 'int main() { int x; return sizeof x+1; }'
assert 3 'int main() { int x; x=3; sizeof(x=5); return x; }'
assert 7 'int main() { int sizeofx; sizeofx=7; return sizeofx; }'

assert 7 'int main() { int x; int y; x=7; y=5; return x; }'
assert 1 'int main() { int x; int y; x=1; y=-1; return x; }'
assert 2 'int main() { int x; x=-3; return x+5; }'
assert 2 'int main() { int x; int *p; x=-3; p=&x; return *p+5; }'
assert 6 'int main() { int a; int *p; int b; int *q; a=1; b=2; p=&a; q=&b; *p=4; return *p+*q; }'
assert 9 'int foo(int a, int *p, int b) { return a+*p+b; } int main() { int x; x=3; return foo(2, &x, 4); }'
assert 2 'int neg(int x) { return -x; } int main() { return neg(3)+5; }'
assert 1 'int main() { return minus(3, 5)<0; }'
assert 57 'int main() { int x; int y; x=7; y=5; return read2(&y); }'
assert 12 'int main() { int x; int y; write2(&y); return y*10+x; }'

assert 3 'int main() { int a[2]; *a=1; *(a+1)=2; int *p; p=a; return *p+*(p+1); }'
assert 12 'int main() { int a[3]; return sizeof(a); }'
assert 80 'int main() { int *a[10]; return sizeof(a); }'
assert 8 'int main() { int a[3]; return sizeof(a+1); }'
assert 8 'int main() { int a[3]; return sizeof(&a); }'
assert 4 'int main() { int a[3]; return sizeof(*a); }'
assert 3 'int main() { int a[3]; return (&a+1)-&a+2; }'
assert 1 'int main() { int a[3]; int *p; p=a; return p+3==&a+1; }'
assert 5 'int main() { int a[3]; *(a+2)=5; return *(2+a); }'
assert 9 'int main() { int x; int a[3]; int y; x=4; y=5; *a=1; *(a+1)=1; *(a+2)=1; return x+y; }'
assert 7 'int main() { int x; int *a[2]; x=7; *(a+1)=&x; return **(a+1); }'
assert 12 'int main() { int a[2]; write2(a); return *a*10+*(a+1); }'
assert 57 'int main() { int a[2]; *a=5; *(a+1)=7; return read2(a); }'

assert 6 'int main() { int a[3]; a[0]=1; a[1]=2; a[2]=3; return a[0]+a[1]+a[2]; }'
assert 3 'int main() { int a[2]; a[0]=1; a[1]=2; int *p; p=a; return p[0]+p[1]; }'
assert 7 'int main() { int a[3]; a[2]=7; return *(a+2); }'
assert 7 'int main() { int a[3]; 2[a]=7; return a[2]; }'
assert 5 'int main() { int a[3]; int i; i=1; a[i+1]=5; return a[2]; }'
assert 2 'int main() { int a[3]; return &a[2]-a; }'
assert 4 'int main() { int a[3]; return sizeof a[0]; }'
assert 9 'int main() { int a[3]; a[0]=2; a[2]=9; return a[a[0]]; }'
assert 6 'int main() { int a[2]; a[1]=-4; return -a[1]+2; }'
assert 8 'int main() { int x; int *a[2]; x=8; a[1]=&x; return *a[1]; }'
assert 8 'int main() { int x; int *a[2]; x=8; a[1]=&x; return a[1][0]; }'
assert 45 'int main() { int a[10]; int i; int s; for (i=0; i<10; i=i+1) a[i]=i; s=0; for (i=0; i<10; i=i+1) s=s+a[i]; return s; }'
assert 15 'int sum(int *a, int n) { int s; int i; s=0; for (i=0; i<n; i=i+1) s=s+a[i]; return s; } int main() { int a[5]; int i; for (i=0; i<5; i=i+1) a[i]=i+1; return sum(a, 5); }'
assert 123 'int main() { int a[3]; int i; int j; int t; a[0]=3; a[1]=1; a[2]=2; for (i=0; i<3; i=i+1) for (j=0; j<2; j=j+1) if (a[j]>a[j+1]) { t=a[j]; a[j]=a[j+1]; a[j+1]=t; } return a[0]*100+a[1]*10+a[2]; }'

assert 0 'int x; int main() { return x; }'
assert 3 'int x; int main() { x=3; return x; }'
assert 7 'int x; int y; int main() { x=3; y=4; return x+y; }'
assert 5 'int x; int set() { x=5; return 0; } int main() { set(); return x; }'
assert 3 'int count; int inc() { count=count+1; return 0; } int main() { inc(); inc(); inc(); return count; }'
assert 6 'int a[3]; int main() { a[0]=1; a[1]=2; a[2]=3; return a[0]+a[1]+a[2]; }'
assert 0 'int a[10]; int main() { int i; int s; s=0; for (i=0; i<10; i=i+1) s=s+a[i]; return s; }'
assert 40 'int a[10]; int main() { return sizeof(a); }'
assert 8 'int *p; int main() { return sizeof(p); }'
assert 9 'int *p; int main() { int x; x=1; p=&x; *p=9; return x; }'
assert 4 'int x; int main() { int *p; p=&x; *p=4; return x; }'
assert 2 'int x; int main() { int x; x=2; return x; }'
assert 1 'int x; int get() { return x; } int main() { int x; x=2; return get()+1; }'
assert 8 'int x; int foo(int x) { x=x+1; return x; } int main() { x=3; return foo(4)+x; }'
assert 5 'int main() { return foo(); } int x; int foo() { x=5; return x; }'
assert 57 'int a[2]; int main() { a[0]=5; a[1]=7; return read2(a); }'
assert 1 'int x; int y; int main() { x=1; y=-1; return x; }'

assert 1 'int main() { char c; c=1; return c; }'
assert 1 'int main() { char c; return sizeof(c); }'
assert 1 'int main() { return sizeof(char); }'
assert 8 'int main() { char *p; return sizeof(p); }'
assert 10 'int main() { char a[10]; return sizeof(a); }'
assert 4 'int main() { char c; return sizeof(c+1); }'
assert 3 'int main() { char x[3]; x[0]=-1; x[1]=2; int y; y=4; return x[0]+y; }'
assert 6 'int main() { char a[3]; a[0]=1; a[1]=2; a[2]=3; return a[0]+a[1]+a[2]; }'
assert 1 'int main() { char a; char b; a=1; b=-1; return a; }'
assert 2 'int main() { char c; c=-3; return c+5; }'
assert 1 'int main() { char a[3]; return &a[2]-&a[1]; }'
assert 5 'int main() { char c; char *p; p=&c; *p=5; return c; }'
assert 44 'int main() { char c; c=300; return c; }'
assert 44 'int main() { char c; int x; x=c=300; return x; }'
assert 9 'int main() { char c; int x; char d; int *p; c=2; x=4; d=3; p=&x; return c+*p+d; }'
assert 91 'int w(char a, char b, char c, char d, char e, char f) { return a+b*2+c*3+d*4+e*5+f*6; } int main() { return w(1,2,3,4,5,6); }'
assert 7 'char c; char a[3]; int main() { c=3; a[2]=4; return c+a[2]; }'
assert 57 'int main() { char a[2]; a[0]=5; a[1]=7; return read2c(a); }'
assert 7 'int main() { int char1; char1=7; return char1; }'

assert 97 'int main() { return "abc"[0]; }'
assert 99 'int main() { return "abc"[2]; }'
assert 0 'int main() { return "abc"[3]; }'
assert 4 'int main() { return sizeof("abc"); }'
assert 1 'int main() { return sizeof(""); }'
assert 66 'int main() { char *s; s="ABC"; return *(s+1); }'
assert 131 'int main() { char *s; char *t; s="A"; t="B"; return s[0]+t[0]; }'
assert 10 'int main() { return "\n"[0]; }'
assert 3 'int main() { return sizeof("\\\""); }'
assert 5 'int len(char *s) { int i; for (i=0; s[i]; i=i+1) {} return i; } int main() { return len("Hello"); }'
assert 3 'char *s; int main() { s="abc"; return sizeof("abc")-1; }'

assert_output 'Hello' 'int main() { printf("Hello"); return 0; }'
assert_output '3 + 4 = 7' 'int main() { int a; a=3; printf("%d + %d = %d", a, 4, a+4); return 0; }'
assert_output $'a\nb\tc' 'int main() { printf("a\nb\tc\n"); return 0; }'
assert_output 'say "hi" \' 'int main() { printf("say \"hi\" \\"); return 0; }'
assert_output 'こんにちは' 'int main() { printf("こんにちは"); return 0; }'
assert_output 'CAB' 'int main() { char s[4]; s[0]=67; s[1]=65; s[2]=66; s[3]=0; printf("%s", s); return 0; }'
assert_output '0 1 1 2 3 5 8 ' 'int fib(int n) { if (n<2) return n; return fib(n-1)+fib(n-2); } int main() { int i; for (i=0; i<7; i=i+1) printf("%d ", fib(i)); return 0; }'

assert 7 $'int main() {\n\tint a;\n\ta = 7;\n\treturn a;\n}\n'

assert 3 $'// 最初のコメント\nint main() { return 3; // return 4;\n}'
assert 5 'int main() { /* return 4; */ return 5; }'
assert 6 $'int main() {\n/* 複数行の\n   コメント */\n  return 6;\n}'
assert 2 'int main() { return 6/* 割り算 *// /**/ 3; }'
assert 7 'int main() { /* // */ return 7; }'
assert 4 $'int main() { // /*\n return 4; }'
assert_output '// /* x */' 'int main() { printf("// /* x */"); return 0; }'

assert 3 'int main() { int a = 3; return a; }'
assert 8 'int main() { int a = 3; int b = a + 5; return b; }'
assert 44 'int main() { char c = 300; return c; }'
assert 7 'int main() { int a = 3; int *p = &a; *p = 7; return a; }'
assert 98 'int main() { char *s = "abc"; return s[1]; }'
assert 5 'int main() { int a[2]; a[1] = 5; int *p = a; return p[1]; }'
assert 4 'int main() { int i = 0; int s = 0; while (i < 4) { int t = 0; t = t + 1; s = s + t; i = i + 1; } return s; }'
assert 120 'int fact(int n) { int r = 1; if (n > 1) r = n * fact(n - 1); return r; } int main() { return fact(5); }'
assert 2 'int x; int main() { int x = 2; return x; }'

assert 6 'int main() { int a[3] = {1, 2, 3}; return a[0]+a[1]+a[2]; }'
assert 123 'int main() { int a[3] = {1, 2, 3}; return a[0]*100+a[1]*10+a[2]; }'
assert 1 'int main() { int a[3] = {1}; return a[0]+a[1]+a[2]; }'
assert 0 'int dirty() { int a[8] = {9,9,9,9,9,9,9,9}; return 0; } int zero() { int a[8] = {}; int i; int s = 0; for (i=0; i<8; i=i+1) s = s + a[i]; return s; } int main() { dirty(); return zero(); }'
assert 16 'int main() { int a[] = {1, 2, 3, 4}; return sizeof(a); }'
assert 12 'int main() { int a[] = {1, 2, 3,}; return sizeof(a); }'
assert 4 'int main() { char s[] = "abc"; return sizeof(s); }'
assert 0 'int main() { char s[10] = "abc"; return s[3]+s[9]; }'
assert 99 'int main() { char s[3] = "abc"; return s[2]; }'
assert 1 'int main() { char s[] = ""; return sizeof(s); }'
assert 9 'int main() { int x = 4; int a[2] = {x, x + 1}; return a[0]+a[1]; }'
assert_output 'Cat' 'int main() { char s[] = "cat"; s[0] = 67; printf("%s", s); return 0; }'
assert_output 'red blue ' 'int main() { char *c[] = {"red", "blue"}; int i; for (i=0; i<2; i=i+1) printf("%s ", c[i]); return 0; }'

assert 7 'int main() { int a = 3; a += 4; return a; }'
assert 2 'int main() { int a = 5; a -= 3; return a; }'
assert 15 'int main() { int a = 5; a *= 1 + 2; return a; }'
assert 4 'int main() { int a = 12; a /= 3; return a; }'
assert 9 'int main() { int a = 3; int b = 1; b += a += 5; return b; }'
assert 30 'int main() { int a[] = {10, 20, 30}; int *p = a; p += 2; return *p; }'
assert 20 'int main() { int a[] = {10, 20, 30}; int *p = a + 2; p -= 1; return *p; }'
assert 16 'int main() { int i = 0; int a[] = {1, 2, 3}; a[i++] += 5; return i*10 + a[0]; }'
assert 34 'int main() { int a = 3; int b = a++; return b*10 + a; }'
assert 44 'int main() { int a = 3; int b = ++a; return b*10 + a; }'
assert 32 'int main() { int a = 3; int b = a--; return b*10 + a; }'
assert 22 'int main() { int a = 3; int b = --a; return b*10 + a; }'
assert 12 'int main() { int a[] = {1, 2, 3}; int *p = a; int x = *p++; return x*10 + *p; }'
assert 25 'int main() { int a[] = {1, 5, 3}; int i = 0; a[i]++; i++; return a[0]*10 + a[i]; }'
assert 127 'int main() { char c = 127; return c++; }'
assert 1 'int main() { char c = 127; c++; return c == -128; }'
assert 1 'int main() { char c; return sizeof(c++); }'
assert 5 'int main() { char *s = "Hello"; int n = 0; while (*s++) n++; return n; }'
assert 45 'int main() { int s = 0; int i; for (i = 0; i < 10; i++) s += i; return s; }'

assert 1 'int main() { return 1 && 2; }'
assert 0 'int main() { return 1 && 0; }'
assert 0 'int main() { return 0 && 1; }'
assert 1 'int main() { return 0 || 3; }'
assert 1 'int main() { return 3 || 0; }'
assert 0 'int main() { return 0 || 0; }'
assert 1 'int main() { return 1 || 0 && 0; }'
assert 1 'int main() { return 1 && 2 && 3; }'
assert 1 'int main() { int a = 5; return 0 < a && a < 10; }'
assert 3 'int main() { int a = 3; 0 && (a = 5); return a; }'
assert 3 'int main() { int a = 3; 1 || (a = 5); return a; }'
assert 5 'int main() { int a = 3; 1 && (a = 5); return a; }'
assert 5 'int main() { int a = 3; 0 || (a = 5); return a; }'
assert 0 'int main() { int *p = 0; return p && *p; }'
assert 1 'int main() { return !0; }'
assert 0 'int main() { return !5; }'
assert 1 'int main() { return !!5; }'
assert 1 'int main() { int *p = 0; return !p; }'
assert 1 'int main() { return 2 != 3 && !(2 == 3); }'
assert 2 'int main() { return 1 + (1 && is_aligned()); }'

assert 5 'int x; int *addr() { return &x; } int main() { *addr() = 5; return x; }'
assert 3 'int *next(int *p) { return p + 1; } int main() { int a[] = {1, 2, 3}; return *(next(a) + 1); }'
assert 2 'int *id(int *p) { return p; } int main() { int a[] = {1, 2}; return id(a)[1]; }'
assert 8 'int *id(int *p) { return p; } int main() { return sizeof(id(0)); }'
assert_output 'two' 'char *name(int n) { if (n == 1) return "one"; return "two"; } int main() { printf("%s", name(2)); return 0; }'
assert 44 'char c() { return 300; } int main() { return c(); }'
assert 1 'char c() { return -1; } int main() { return c() == -1; }'
assert 1 'char c() { return 1; } int main() { return sizeof(c()); }'
assert 44 'int f(char c) { return c; } int main() { return f(300); }'
assert 7 'int add(int a, int b); int main() { return add(3, 4); } int add(int x, int y) { return x + y; }'
assert 7 'int add(int, int); int main() { return add(3, 4); } int add(int x, int y) { return x + y; }'
assert 3 'int *second(int *p); int main() { int a[] = {1, 3}; return *second(a); } int *second(int *p) { return p + 1; }'
assert 3 'int f(); int f(); int main() { return f(); } int f() { return 3; }'
assert 8 'int plus(int x, int y); int main() { return plus(3, 5); }'
assert_output 'bc' 'char *strchr(char *s, int c); int main() { printf("%s", strchr("abc", 98)); return 0; }'

assert 5 'int x; void set(int n) { x = n; } int main() { set(5); return x; }'
assert 1 'int x; void f(int n) { x = 1; if (n) return; x = 2; } int main() { f(1); return x; }'
assert 2 'int x; void f(int n) { x = 1; if (n) return; x = 2; } int main() { f(0); return x; }'
assert 21 'void swap(int *p, int *q) { int t = *p; *p = *q; *q = t; } int main() { int a = 1; int b = 2; swap(&a, &b); return a*10 + b; }'
assert 3 'int f(void); int main(void) { return f(); } int f(void) { return 3; }'
assert 4 'int main() { int x = 4; void *v = &x; int *p = v; return *p; }'
assert 8 'int main() { void *p; return sizeof(p); }'
assert 1 'int main() { bool b = 5; return b; }'
assert 0 'int main() { bool b = 0; return b; }'
assert 1 'int main() { bool b = 256; return b; }'
assert 1 'int main() { bool b; return sizeof(b); }'
assert 1 'int main() { bool b = "abc"; return b; }'
assert 1 'bool f(int n) { return n; } int main() { return f(256); }'
assert 1 'int f(bool b) { return b; } int main() { return f(256); }'
assert 3 'bool even(int n) { return n/2*2 == n; } int main() { int s = 0; int i; for (i = 1; i < 8; i++) if (even(i)) s++; return s; }'
assert 1 '_Bool f() { return 2; } int main() { return f(); }'
assert 1 'bool dirty_true(); int main() { return dirty_true(); }'
assert 0 'bool dirty_false(); int main() { return dirty_false(); }'

assert_error '宣言されていない変数です' 'int main() { a=3; return a; }'
assert_error '宣言されていない変数です' 'int main() { a=3; int a; return a; }'
assert_error '宣言されていない変数です' 'int foo() { return a; } int main() { int a; a=1; return foo(); }'
assert_error '変数はすでに宣言されています' 'int main() { int a; int a; return 0; }'
assert_error '変数はすでに宣言されています' 'int foo(int a) { int a; return a; } int main() { return foo(1); }'
assert_error '変数名ではありません' 'int main() { int 3; }'
assert_error '型がありません' 'main() { return 0; }'
assert_error '型がありません' 'int foo(a) { return a; } int main() { return foo(1); }'

assert_error 'ポインタではないものに*は付けられません' 'int main() { int a; a=3; return *a; }'
assert_error 'ポインタではないものに*は付けられません' 'int main() { int a; int *p; p=&a; return **p; }'

assert_error 'ポインタどうしは足せません' 'int main() { int a; int b; return &a+&b; }'
assert_error '整数からポインタは引けません' 'int main() { int a; return 1-&a; }'
assert_error '整数からポインタは引けません' 'int main() { int a; return -&a; }'

assert_error '配列そのものには代入できません' 'int main() { int a[3]; int b[3]; a=b; return 0; }'
assert_error '配列の要素は1個以上必要です' 'int main() { int a[0]; return 0; }'

assert_error '配列でもポインタでもないものに[ ]は付けられません' 'int main() { int a; a=1; return a[0]; }'

assert_error '宣言されていない変数です' 'int main() { return x; } int x;'
assert_error '変数はすでに宣言されています' 'int x; int x; int main() { return 0; }'


assert_error '文字列が閉じられていません' 'int main() { return "abc; }'
assert_error '文字列が閉じられていません' 'int main() { return "abc\"; }'
assert_error '対応していないエスケープ文字です' 'int main() { return "\q"; }'

assert_error '<stdin>:1: ' 'int main() { a=3; }'
assert_error $'<stdin>:3:   a = 3;\n             ^ 宣言されていない変数です' $'int main() {\n  int b;\n  a = 3;\n}'
assert_error $'<stdin>:1: int main() { "あ"; x; }\n                              ^ 宣言されていない変数です' 'int main() { "あ"; x; }'
assert_error '<stdin>:2: ' $'int main() {\n  return 0;'
assert_error '文字列が閉じられていません' $'int main() { "abc\n"; }'

assert_error 'コメントが閉じられていません' 'int main() { return 0; } /* abc'
assert_error $'<stdin>:4: ' $'/* 1\n2 */ // 3\nint main() {\n  x; }'

assert_error '初期値が配列の要素より多くあります' 'int main() { int a[2] = {1, 2, 3}; }'
assert_error '初期値が配列の要素より多くあります' 'int main() { char s[2] = "abc"; }'
assert_error '配列の個数が分かりません' 'int main() { int a[]; }'
assert_error '配列の個数が分かりません' 'int main() { int a[] = {}; }'
assert_error '配列の個数が分かりません' 'int a[]; int main() { return 0; }'
assert_error '"{"ではありません' 'int main() { int a[2] = 5; }'

assert_error '配列そのものには代入できません' 'int main() { int a[2]; a++; }'
assert_error '配列そのものには代入できません' 'int main() { int a[2]; a += 1; }'
assert_error '変数か*pの形' 'int main() { 3++; }'

assert_error '返り値の型が、前の宣言や呼び出しと違います' 'int f(); char *f() { return 0; } int main() { return 0; }'
assert_error '返り値の型が、前の宣言や呼び出しと違います' 'int main() { f(); } char *f() { return 0; }'
assert_error '引数の個数が、前の宣言と違います' 'int f(int a); int f(int a, int b) { return a; } int main() { return 0; }'
assert_error '引数の型が、前の宣言と違います' 'int f(int a); int f(int *a) { return 0; } int main() { return 0; }'
assert_error '引数は2個必要です' 'int f(int a, int b) { return a; } int main() { return f(1); }'
assert_error '引数は1個必要です' 'int f(int a) { return a; } int main() { return f(1, 2); }'
assert_error '関数はすでに定義されています' 'int f() { return 1; } int f() { return 2; } int main() { return 0; }'
assert_error '引数の名前がありません' 'int f(int) { return 1; } int main() { return 0; }'
assert_error '引数名が重複しています' 'int f(int a, int a) { return 1; } int main() { return 0; }'

assert_error 'voidの変数は作れません' 'int main() { void x; }'
assert_error 'voidの変数は作れません' 'void x; int main() { return 0; }'
assert_error 'voidの変数は作れません' 'int f(void a) { return 0; } int main() { return 0; }'
assert_error '値として使えません' 'void f() {} int main() { int a = f(); }'
assert_error '値として使えません' 'void f() {} int main() { return f() + 1; }'
assert_error '値として使えません' 'void f() {} int main() { if (f()) return 1; }'
assert_error '値として使えません' 'void f() {} int main() { printf("%d", f()); }'
assert_error 'voidの関数は値を返せません' 'void f() { return 1; } int main() { return 0; }'
assert_error '返す値がありません' 'int f() { return; } int main() { return 0; }'
assert_error '型が分からないので使えません' 'int main() { void *p; *p; }'
assert_error '引数は0個必要です' 'int f(void) { return 1; } int main() { return f(1); }'

# ファイル名を指定して読み込む
printf 'int main() {\n  return 42;\n}' > tmp_file.c
./9cc tmp_file.c > tmp.s && cc -o tmp tmp.s && ./tmp
if [ "$?" != 42 ]; then
    echo "tmp_file.c => 42 expected"
    exit 1
fi
if ./9cc tmp_nothing.c > /dev/null 2>&1; then
    echo "tmp_nothing.c => error expected, but compiled"
    exit 1
fi

echo OK
