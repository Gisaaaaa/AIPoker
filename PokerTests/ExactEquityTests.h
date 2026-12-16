#pragma once

class ExactEquityTests
{
public:
    static void runAll();

private:
    static void testValidation();
    static void testAccuracy();
    static void testMonteCarloComparison();
    static void benchmark();
};