// 配列を小さい順に並べ替えて表示する
int sort(int *a, int n) {
    int i;
    int j;
    int t;
    for (i = 0; i < n; i = i + 1)
        for (j = 0; j < n - 1; j = j + 1)
            if (a[j] > a[j + 1]) {
                t = a[j];
                a[j] = a[j + 1];
                a[j + 1] = t;
            }
    return 0;
}

int main() {
    int a[3];
    a[0] = 30;
    a[1] = 10;
    a[2] = 20;
    sort(a, 3);
    printf("%d %d %d\n", a[0], a[1], a[2]);
    return 0;
}
