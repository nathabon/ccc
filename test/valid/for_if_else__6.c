int main() {
    int sum = 0;
    for (int i = 0; i < 5; i = i + 1) {
        if (i < 3) {
            sum = sum + 2;
        } else {
            sum = sum + 0;
        }
    }
    return sum;
}
