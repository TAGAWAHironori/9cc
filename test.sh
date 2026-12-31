#!/bin/bash
assert() {
    expected="$1"
    input="$2"

    ./9cc "$input" > tmp.s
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

# 関数呼び出しのテストで使う関数
cc -c -o tmp_helper.o test_helper.c || exit 1

assert 0 'main() { 0; }'
assert 42 'main() { 42; }'
assert 21 'main() { 5+20-4; }'
assert 41 'main() {  12 + 34 - 5 ; }'
assert 47 'main() { 5+6*7; }'
assert 15 'main() { 5*(9-6); }'
assert 4 'main() { (3+5)/2; }'
assert 10 'main() { -10+20; }'
assert 10 'main() { - -10; }'
assert 10 'main() { - - +10; }'

assert 0 'main() { 0==1; }'
assert 1 'main() { 42==42; }'
assert 1 'main() { 0!=1; }'
assert 0 'main() { 42!=42; }'

assert 1 'main() { 0<1; }'
assert 0 'main() { 1<1; }'
assert 0 'main() { 2<1; }'
assert 1 'main() { 0<=1; }'
assert 1 'main() { 1<=1; }'
assert 0 'main() { 2<=1; }'

assert 0 'main() { 0>1; }'
assert 0 'main() { 1>1; }'
assert 1 'main() { 2>1; }'
assert 0 'main() { 0>=1; }'
assert 1 'main() { 1>=1; }'
assert 1 'main() { 2>=1; }'

assert 3 'main() { 1; 2; 3; }'
assert 3 'main() { a=3; }'
assert 5 'main() { a=3; a+2; }'
assert 14 'main() { a=3; b=5*6-8; a+b/2; }'
assert 8 'main() { a=3; z=5; a+z; }'
assert 6 'main() { a=b=3; a+b; }'
assert 7 'main() { a=1; a=a+6; a; }'
assert 1 'main() { a=3; a==3; }'

assert 3 'main() { foo=1; bar=2; foo+bar; }'
assert 12 'main() { foo=1; foobar=2; foo*10+foobar; }'
assert 21 'main() { foobar=1; foo=2; foo*10+foobar; }'
assert 5 'main() { a1=2; _b=3; a1+_b; }'
assert 7 'main() { Foo=3; foo=4; Foo+foo; }'
assert 6 'main() { foo=1; bar=2; foo=foo+3; foo+bar; }'

assert 5 'main() { return 5; return 6; }'
assert 14 'main() { a=3; b=5*6-8; return a+b/2; }'
assert 3 'main() { a=3; return a; a=10; }'
assert 7 'main() { returnx=7; return returnx; }'

assert 2 'main() { a=1; b=0; if (a) b=2; return b; }'
assert 0 'main() { a=0; b=0; if (a) b=2; return b; }'
assert 1 'main() { a=5; if (a) b=1; else b=2; return b; }'
assert 2 'main() { a=0; if (a) b=1; else b=2; return b; }'
assert 3 'main() { if (1<2) return 3; return 4; }'
assert 4 'main() { if (1>2) return 3; return 4; }'
assert 2 'main() { a=2; if (a==1) return 1; else if (a==2) return 2; else return 3; }'
assert 3 'main() { a=9; if (a==1) return 1; else if (a==2) return 2; else return 3; }'
assert 5 'main() { a=5; if (1) if (0) a=6; else a=a; return a; }'
assert 7 'main() { a=5; if (1) if (0) a=6; else a=7; return a; }'
assert 5 'main() { a=5; if (0) if (0) a=6; else a=7; return a; }'
assert 9 'main() { iff=4; else1=5; return iff+else1; }'

assert 0 'main() { a=5; while (a) a=a-1; return a; }'
assert 10 'main() { a=0; while (a<10) a=a+1; return a; }'
assert 3 'main() { a=3; while (0) a=9; return a; }'
assert 7 'main() { a=0; while (1) if (a==7) return a; else a=a+1; }'
assert 6 'main() { a=0; b=0; while (a<3) if (b<2) b=b+1; else a=a+(b=1); return a*2; }'
assert 12 'main() { a=0; while (a<5) a=a+1; while (a<12) a=a+1; return a; }'
assert 5 'main() { a=0; while (a<5) while (a<5) a=a+1; return a; }'
assert 160 'main() { a=0; while (a<100000) a=a+1; return a; }'
assert 4 'main() { while1=4; return while1; }'

assert 10 'main() { s=0; for (i=1; i<5; i=i+1) s=s+i; return s; }'
assert 5 'main() { for (i=0; i<5; i=i+1) 1; return i; }'
assert 3 'main() { i=3; for (; i<2; i=i+1) i=9; return i; }'
assert 6 'main() { i=0; for (; i<6;) i=i+1; return i; }'
assert 8 'main() { i=0; for (;;) if (i==8) return i; else i=i+1; }'
assert 12 'main() { s=0; for (i=0; i<3; i=i+1) for (j=0; j<4; j=j+1) s=s+1; return s; }'
assert 7 'main() { for1=7; return for1; }'

assert 3 'main() { { 1; 2; 3; } }'
assert 6 'main() { { a=1; b=2; c=3; } return a+b+c; }'
assert 10 'main() { a=0; b=0; while (a<5) { a=a+1; b=b+2; } return b; }'
assert 45 'main() { s=0; for (i=0; i<10; i=i+1) { t=i; s=s+t; } return s; }'
assert 3 'main() { a=1; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c; }'
assert 11 'main() { a=0; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c; }'
assert 5 'main() { {{{ return 5; }}} }'
assert 4 'main() { a=4; {} while (0) {} return a; }'
assert 3 'main() { a=0; while (1) { a=a+1; if (a==3) { return a; } } }'

assert 3 'main() { ret3(); }'
assert 8 'main() { return plus(3, 5); }'
assert 2 'main() { return minus(5, 3); }'
assert 6 'main() { return plus(1, 2+3); }'
assert 91 'main() { return weighted6(1, 2, 3, 4, 5, 6); }'
assert 10 'main() { return plus(plus(1, 2), plus(3, 4)); }'
assert 7 'main() { a=3; b=4; return plus(a, b); }'
assert 5 'main() { ret3=2; return ret3()+ret3; }'
assert 1 'main() { return is_aligned(); }'
assert 1 'main() { a=1; return is_aligned(); }'
assert 2 'main() { return 1+is_aligned(); }'
assert 3 'main() { return 1+(1+is_aligned()); }'
assert 4 'main() { return plus(3, is_aligned()); }'
assert 10 'main() { s=0; for (i=0; i<5; i=i+1) { s=plus(s, i); } return s; }'

assert 5 'five() { return 5; } main() { return five(); }'
assert 5 'main() { return five(); } five() { return 5; }'
assert 7 'sum(x, y) { return x+y; } main() { return sum(3, 4); }'
assert 2 'diff(x, y) { return x-y; } main() { return diff(5, 3); }'
assert 91 'w(a,b,c,d,e,f) { return a+b*2+c*3+d*4+e*5+f*6; } main() { return w(1,2,3,4,5,6); }'
assert 2 'foo() { a=1; return a; } main() { b=5; a=2; foo(); return a; }'
assert 1 'foo(a) { a=9; return a; } main() { a=1; foo(a); return a; }'
assert 120 'fact(n) { if (n==0) return 1; return n*fact(n-1); } main() { return fact(5); }'
assert 55 'fib(n) { if (n<2) return n; return fib(n-1)+fib(n-2); } main() { return fib(10); }'
assert 1 'even(n) { if (n==0) return 1; return odd(n-1); } odd(n) { if (n==0) return 0; return even(n-1); } main() { return even(10); }'
assert 2 'foo(a) { return 1+is_aligned(); } main() { return foo(1); }'

assert 3 'main() { a=3; p=&a; return *p; }'
assert 3 'main() { a=3; return *&a; }'
assert 7 'main() { a=3; p=&a; *p=7; return a; }'
assert 8 'main() { a=3; p=&a; *p=*p+5; return a; }'
assert 9 'main() { a=3; p=&a; q=&p; **q=9; return a; }'
assert 1 'main() { a=3; p=&a; return &*p==&a; }'
assert 3 'main() { x=3; y=5; z=&y+8; return *z; }'
assert 6 'main() { a=2; p=&a; return 3**p; }'
assert 5 'set(p) { *p=5; return 0; } main() { a=1; set(&a); return a; }'
assert 12 'swap(p, q) { t=*p; *p=*q; *q=t; return 0; } main() { a=2; b=1; swap(&a, &b); return a*10+b; }'

echo OK
