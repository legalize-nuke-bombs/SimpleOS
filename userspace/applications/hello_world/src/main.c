#include <unistd.h>


int main() {
    static const char message[] = "Hello world\n";
    return write(1, message, sizeof(message) - 1) < 0 ? 1 : 0;
}
