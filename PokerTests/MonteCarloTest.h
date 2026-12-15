#pragma once

class MonteCarloTest
{
public:
    static void runAll();

private:
    static void testValidation();
    static void testAccuracy();
    static void benchmark();
};