/*#include <iostream>
#include <exception>
#include "Tests.h"

int main() {

    int choice;

    while (true) {

        std::cout << "\n===== POKER TESTS =====\n";
        std::cout << "1. Connection test\n";
        std::cout << "2. Random AI test\n";
        std::cout << "3. Stress test\n";
        std::cout << "4. Legal actions test\n";
        std::cout << "5. All-in test\n";
        std::cout << "6. Hand evaluator test\n";
        std::cout << "7. Game flow test\n";
        std::cout << "8. Performance test\n";
        std::cout << "9. Run all functional tests\n";
        std::cout << "10. Heads-up evaluator test\n";
        std::cout << "11. Parallel performance test\n";
        std::cout << "0. Exit\n";
        std::cout << "Select test: ";

        if (!(std::cin >> choice))
            return 1;

        try {

            switch (choice) {

            case 1:
                connectionTest();
                break;

            case 2:
                randomAITest();
                break;

            case 3:
                stressTest();
                break;

            case 4:
                legalActionsTest();
                break;

            case 5:
                allInTest();
                break;

            case 6:
                handEvaluatorTest();
                break;

            case 7:
                gameFlowTest();
                break;

            case 8:
                performanceTest();
                break;

            case 9:
                connectionTest();
				randomAITest();
                legalActionsTest();
                allInTest();
                handEvaluatorTest();
                gameFlowTest();
				performanceTest();
                stressTest();
                break;
            case 10:
                headsUpEvaluatorTest();
                break;
            case 11:
                parallelPerformanceTest();
                break;
            case 0:
                return 0;

            default:
                std::cout << "Invalid choice\n";
                break;
            }
        }
        catch (const std::exception& e) {

            std::cout << "\nTEST FAILED\n";
            std::cout << "Error: " << e.what() << '\n';
        }
    }
}*/




/*#include <iostream>
#include <exception>
#include "MonteCarloTest.h"

int main()
{
    try
    {
        MonteCarloTest::runAll();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "\nTEST FAILED: "
            << ex.what() << '\n';

        return 1;
    }

    return 0;
}*/



/*include <iostream>
#include <exception>
#include "ExactEquityTests.h"

int main()
{
    try
    {
        ExactEquityTests::runAll();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "\nTEST FAILED: "
            << ex.what() << '\n';

        return 1;
    }

    return 0;
}*/

/*#include <iostream>
#include <exception>
#include "MonteCarloAITests.h"

int main()
{
    try
    {
        MonteCarloAITests::runAll();
    }
    catch (const std::exception& ex)
    {
        std::cerr
            << "\nTEST FAILED: "
            << ex.what() << '\n';

        return 1;
    }

    return 0;
}*/

/*#include <iostream>
#include <exception>
#include "MonteCarloAIV2Tests.h"

int main()
{
    try
    {
        MonteCarloAIV2Tests::runAll();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "\nTEST FAILED: "
            << ex.what() << '\n';

        return 1;
    }

    return 0;
}*/

#include <iostream>
#include <exception>
#include "MonteCarloAIMatchTests.h"

int main()
{
    try
    {
        MonteCarloAIMatchTests::runAll();
    }
    catch (const std::exception& ex)
    {
        std::cerr << "\nTEST FAILED: "
            << ex.what() << '\n';

        return 1;
    }

    return 0;
}