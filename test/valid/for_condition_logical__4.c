int main() {
    int i = 0;
    int sum = 0;
    for (; i < 5 && sum < 4; i = i + 1) {
        sum = sum + 2;
    }
    return sum;
}
