#!/bin/bash
assert() {
    expected="$1"
    input="$2"

    ./9cc "$input" > tmp.s
    cc -o tmp tmp.s
    ./tmp
    actual="$?"

    if [ "$actual" = "$expected" ]; then
        echo "$input => $actual"
    else
        echo "$input => $expected expected, but got $actual"
        exit 1
    fi 
}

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

echo OK
