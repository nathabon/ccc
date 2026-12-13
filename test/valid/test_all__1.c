int main() {
    int a = 5;
    int b = 3;
    a += b * 2;
    a ^= b | 1;
    a <<= 1;
    return (a > 10) && (b != 0);
}
