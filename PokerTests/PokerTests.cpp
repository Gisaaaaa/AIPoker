#include <iostream>
#include "Tests.h"

int main() {
    int choice;

    while (true) {
        std::cout << "\n===== POKER TESTS =====\n";
        std::cout << "1. Connection test\n";
        std::cout << "2. Random AI test\n";
        std::cout << "0. Exit\n";
        std::cout << "Select test: ";

        if (!(std::cin >> choice)) {
            return 1;
        }

        switch (choice) {
        case 1:
            connectionTest();
            break;

        case 2:
            randomAITest();
            break;

        case 0:
            return 0;

        default:
            std::cout << "Invalid choice\n";
            break;
        }
    }
}