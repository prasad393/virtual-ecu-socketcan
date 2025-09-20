#include <gtest/gtest.h>
#include <vector>
#include <cstdint>

TEST(UDS, ReadDIDResponseShape) {
    std::vector<uint8_t> resp = {0x62, 0xF1, 0x90};
    std::string vin = "PRASAD1234567890"; // 17 chars
    resp.insert(resp.end(), vin.begin(), vin.end());
    ASSERT_EQ(resp.size(), 3 + 17);
    EXPECT_EQ(resp[0], 0x62);
    EXPECT_EQ(resp[1], 0xF1);
    EXPECT_EQ(resp[2], 0x90);
}
