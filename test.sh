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

assert 0 '0;'
assert 42 '42;'
assert 21 '5+20-4;'
assert 41 ' 12 + 34 - 5 ;'
assert 47 '5+6*7;'
assert 15 '5*(9-6);'
assert 4 '(3+5)/2;'
assert 10 '-10+20;'
assert 10 '- -10;'
assert 10 '- - +10;'

assert 0 '0==1;'
assert 1 '42==42;'
assert 1 '0!=1;'
assert 0 '42!=42;'

assert 1 '0<1;'
assert 0 '1<1;'
assert 0 '2<1;'
assert 1 '0<=1;'
assert 1 '1<=1;'
assert 0 '2<=1;'

assert 0 '0>1;'
assert 0 '1>1;'
assert 1 '2>1;'
assert 0 '0>=1;'
assert 1 '1>=1;'
assert 1 '2>=1;'

assert 3 '1; 2; 3;'
assert 3 'a=3;'
assert 5 'a=3; a+2;'
assert 14 'a=3; b=5*6-8; a+b/2;'
assert 8 'a=3; z=5; a+z;'
assert 6 'a=b=3; a+b;'
assert 7 'a=1; a=a+6; a;'
assert 1 'a=3; a==3;'

assert 3 'foo=1; bar=2; foo+bar;'
assert 12 'foo=1; foobar=2; foo*10+foobar;'
assert 21 'foobar=1; foo=2; foo*10+foobar;'
assert 5 'a1=2; _b=3; a1+_b;'
assert 7 'Foo=3; foo=4; Foo+foo;'
assert 6 'foo=1; bar=2; foo=foo+3; foo+bar;'

assert 5 'return 5; return 6;'
assert 14 'a=3; b=5*6-8; return a+b/2;'
assert 3 'a=3; return a; a=10;'
assert 7 'returnx=7; return returnx;'

assert 2 'a=1; b=0; if (a) b=2; return b;'
assert 0 'a=0; b=0; if (a) b=2; return b;'
assert 1 'a=5; if (a) b=1; else b=2; return b;'
assert 2 'a=0; if (a) b=1; else b=2; return b;'
assert 3 'if (1<2) return 3; return 4;'
assert 4 'if (1>2) return 3; return 4;'
assert 2 'a=2; if (a==1) return 1; else if (a==2) return 2; else return 3;'
assert 3 'a=9; if (a==1) return 1; else if (a==2) return 2; else return 3;'
assert 5 'a=5; if (1) if (0) a=6; else a=a; return a;'
assert 7 'a=5; if (1) if (0) a=6; else a=7; return a;'
assert 5 'a=5; if (0) if (0) a=6; else a=7; return a;'
assert 9 'iff=4; else1=5; return iff+else1;'

assert 0 'a=5; while (a) a=a-1; return a;'
assert 10 'a=0; while (a<10) a=a+1; return a;'
assert 3 'a=3; while (0) a=9; return a;'
assert 7 'a=0; while (1) if (a==7) return a; else a=a+1;'
assert 6 'a=0; b=0; while (a<3) if (b<2) b=b+1; else a=a+(b=1); return a*2;'
assert 12 'a=0; while (a<5) a=a+1; while (a<12) a=a+1; return a;'
assert 5 'a=0; while (a<5) while (a<5) a=a+1; return a;'
assert 160 'a=0; while (a<100000) a=a+1; return a;'
assert 4 'while1=4; return while1;'

assert 10 's=0; for (i=1; i<5; i=i+1) s=s+i; return s;'
assert 5 'for (i=0; i<5; i=i+1) 1; return i;'
assert 3 'i=3; for (; i<2; i=i+1) i=9; return i;'
assert 6 'i=0; for (; i<6;) i=i+1; return i;'
assert 8 'i=0; for (;;) if (i==8) return i; else i=i+1;'
assert 12 's=0; for (i=0; i<3; i=i+1) for (j=0; j<4; j=j+1) s=s+1; return s;'
assert 7 'for1=7; return for1;'

assert 3 '{ 1; 2; 3; }'
assert 6 '{ a=1; b=2; c=3; } return a+b+c;'
assert 10 'a=0; b=0; while (a<5) { a=a+1; b=b+2; } return b;'
assert 45 's=0; for (i=0; i<10; i=i+1) { t=i; s=s+t; } return s;'
assert 3 'a=1; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c;'
assert 11 'a=0; if (a) { b=1; c=2; } else { b=5; c=6; } return b+c;'
assert 5 '{{{ return 5; }}}'
assert 4 'a=4; {} while (0) {} return a;'
assert 3 'a=0; while (1) { a=a+1; if (a==3) { return a; } }'

assert 3 'ret3();'
assert 8 'return plus(3, 5);'
assert 2 'return minus(5, 3);'
assert 6 'return plus(1, 2+3);'
assert 91 'return weighted6(1, 2, 3, 4, 5, 6);'
assert 10 'return plus(plus(1, 2), plus(3, 4));'
assert 7 'a=3; b=4; return plus(a, b);'
assert 5 'ret3=2; return ret3()+ret3;'
assert 1 'return is_aligned();'
assert 1 'a=1; return is_aligned();'
assert 2 'return 1+is_aligned();'
assert 3 'return 1+(1+is_aligned());'
assert 4 'return plus(3, is_aligned());'
assert 10 's=0; for (i=0; i<5; i=i+1) { s=plus(s, i); } return s;'

echo OK
