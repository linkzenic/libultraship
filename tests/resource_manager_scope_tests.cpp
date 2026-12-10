#include <gtest/gtest.h>
#include <memory>

#include "ship/Context.h"
#include "ship/resource/ResourceManager.h"
#include "ship/resource/ResourceManagerScope.h"

namespace {

Ship::Context& TestContext() {
    return *Ship::Context::GetRawInstance();
}

std::shared_ptr<Ship::ResourceManager> MakeRm() {
    return std::make_shared<Ship::ResourceManager>();
}

} // namespace

class ResourceManagerScope : public testing::Test {
  protected:
    void SetUp() override {
        Ship::Context::CreateUninitializedInstance("LusTest", "lustest", "");
    }
    void TearDown() override {
        // Release retained resources while logging and the test runtime are still alive.
        Ship::Context::DestroyInstance();
    }
};

TEST_F(ResourceManagerScope, SwapsAndRestores) {
    auto& ctx = TestContext();

    auto original = MakeRm();
    ctx.SetResourceManager(original);
    ASSERT_EQ(ctx.GetResourceManager(), original);

    auto other = MakeRm();
    {
        Ship::ResourceManagerScope scope(other);
        EXPECT_EQ(ctx.GetResourceManager(), other);
    }
    EXPECT_EQ(ctx.GetResourceManager(), original);
}

TEST_F(ResourceManagerScope, NullTargetIsNoOp) {
    auto& ctx = TestContext();

    auto original = MakeRm();
    ctx.SetResourceManager(original);

    {
        Ship::ResourceManagerScope scope(nullptr);
        EXPECT_EQ(ctx.GetResourceManager(), original);
    }
    EXPECT_EQ(ctx.GetResourceManager(), original);
}
