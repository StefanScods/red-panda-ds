#include "common.h"

/**
 * @brief Test fixture for the Timer.
 */
class TestE2E_Timer : public TestE2E {
protected:
    TestE2E_Timer() {}
    ~TestE2E_Timer() {}

    void SetUp() override { TestE2E::SetUp(); }

    void TearDown() override { TestE2E::TearDown(); }
};
// =================================================================================================
TEST_F(TestE2E_Timer, DMA_0_SimpleTransfer) {
    core.loadROM(getTestROMFile("timer_0"));
    E2ETestResult result = core.runTestHarness();

    printTestResult(result, core);

    ASSERT_TRUE(result.valid);
    ASSERT_EQ(result.result, 1);
}
// =================================================================================================
