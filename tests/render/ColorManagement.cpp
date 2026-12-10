#include <helpers/cm/ColorManagement.hpp>

#include <gtest/gtest.h>

using namespace NColorManagement;

TEST(ColorManagement, hdrReferenceScaleMapsAdvertisedReferenceWhiteToRuleValue) {
    const SImageDescription desc{
        .transferFunction = CM_TRANSFER_FUNCTION_ST2084_PQ,
        .luminances       = {.min = HDR_MIN_LUMINANCE, .max = HDR_MAX_LUMINANCE, .reference = 203},
    };

    EXPECT_FLOAT_EQ(desc.hdrReferenceWhiteScale(40), 40.F / 203.F);
}

TEST(ColorManagement, hdrReferenceScaleLeavesSdrDescriptionsUnchanged) {
    const SImageDescription desc{
        .transferFunction = CM_TRANSFER_FUNCTION_SRGB,
        .luminances       = {.min = SDR_MIN_LUMINANCE, .max = SDR_MAX_LUMINANCE, .reference = 80},
    };

    EXPECT_FLOAT_EQ(desc.hdrReferenceWhiteScale(40), 1.F);
}

TEST(ColorManagement, clientHdrReferenceUsesConfiguredSdrMaxLuminance) {
    const SImageDescription desc{
        .transferFunction = CM_TRANSFER_FUNCTION_ST2084_PQ,
        .luminances       = {.min = HDR_MIN_LUMINANCE, .max = 1000, .reference = 203},
    };

    const auto adjusted = desc.withClientHdrReferenceLuminance(40);
    EXPECT_EQ(adjusted.luminances.reference, 40U);
    EXPECT_FLOAT_EQ(adjusted.luminances.min, HDR_MIN_LUMINANCE);
    EXPECT_EQ(adjusted.luminances.max, 1000U);
    // Matching window rule value produces no double-dimming when client adopts the advertised reference.
    EXPECT_FLOAT_EQ(adjusted.hdrReferenceWhiteScale(40), 1.F);
}

TEST(ColorManagement, clientHdrReferenceClampsToValidBoundsAndSkipsSdr) {
    const SImageDescription hdrDesc{
        .transferFunction = CM_TRANSFER_FUNCTION_ST2084_PQ,
        .luminances       = {.min = 2.5F, .max = 600, .reference = 203},
    };
    EXPECT_EQ(hdrDesc.withClientHdrReferenceLuminance(0).luminances.reference, 203U);
    EXPECT_EQ(hdrDesc.withClientHdrReferenceLuminance(-1).luminances.reference, 203U);
    EXPECT_EQ(hdrDesc.withClientHdrReferenceLuminance(1).luminances.reference, 3U);
    EXPECT_EQ(hdrDesc.withClientHdrReferenceLuminance(1000).luminances.reference, 600U);

    const SImageDescription sdrDesc{
        .transferFunction = CM_TRANSFER_FUNCTION_GAMMA22,
        .luminances       = {.min = SDR_MIN_LUMINANCE, .max = SDR_MAX_LUMINANCE, .reference = 80},
    };
    EXPECT_EQ(sdrDesc.withClientHdrReferenceLuminance(40).luminances.reference, 80U);
}

TEST(ColorManagement, bt1886KeepsProtocolLuminanceDefaults) {
    const SImageDescription desc{.transferFunction = CM_TRANSFER_FUNCTION_BT1886};

    EXPECT_FLOAT_EQ(desc.getTFMinLuminance(), 0.01F);
    EXPECT_FLOAT_EQ(desc.getTFMaxLuminance(), 100.F);
    EXPECT_FLOAT_EQ(desc.getTFRefLuminance(), 100.F);
}

TEST(ColorManagement, bt1886UsesConfiguredSdrLuminance) {
    const SImageDescription desc{.transferFunction = CM_TRANSFER_FUNCTION_BT1886};

    EXPECT_FLOAT_EQ(desc.getTFMinLuminance(0.005F), 0.005F);
    EXPECT_FLOAT_EQ(desc.getTFMaxLuminance(40), 40.F);
    EXPECT_FLOAT_EQ(desc.getTFRefLuminance(40), 40.F);
}

TEST(ColorManagement, pqKeepsAbsoluteLuminanceWithSdrOverrides) {
    const SImageDescription desc{.transferFunction = CM_TRANSFER_FUNCTION_ST2084_PQ};

    EXPECT_FLOAT_EQ(desc.getTFMinLuminance(0.01F), HDR_MIN_LUMINANCE);
    EXPECT_FLOAT_EQ(desc.getTFMaxLuminance(40), HDR_MAX_LUMINANCE);
    EXPECT_FLOAT_EQ(desc.getTFRefLuminance(40), HDR_REF_LUMINANCE);
}

TEST(ColorManagement, bt1886UsesDisplayGammaAtZeroBlack) {
    EXPECT_NEAR(bt1886Eotf(0.5, 0, 1), 0.18946457081379976, 1e-12);
    EXPECT_NEAR(bt1886Eotf(0.1, 0, 1), 0.003981071705534973, 1e-12);
}

TEST(ColorManagement, bt1886CompensatesForBlackLuminance) {
    EXPECT_NEAR(bt1886Eotf(0.5, 0.005, 40), 8.015765473428517, 1e-10);
    EXPECT_NEAR(bt1886Eotf(0.5, 0.1, 100), 21.604911167389365, 1e-10);
    EXPECT_NEAR(bt1886Eotf(0, 0.005, 40), 0.005, 1e-12);
    EXPECT_NEAR(bt1886Eotf(1, 0.005, 40), 40, 1e-10);
}

TEST(ColorManagement, bt1886InverseMapsKnownLuminances) {
    EXPECT_NEAR(bt1886InverseEotf(8.015765473428517, 0.005, 40), 0.5, 1e-12);
    EXPECT_NEAR(bt1886InverseEotf(0.005, 0.005, 40), 0, 1e-12);
    EXPECT_NEAR(bt1886InverseEotf(40, 0.005, 40), 1, 1e-12);
}

TEST(ColorManagement, bt1886PreservesExtendedCodeValues) {
    EXPECT_NEAR(bt1886InverseEotf(bt1886Eotf(1.1, 0.005, 40), 0.005, 40), 1.1, 1e-12);
    EXPECT_NEAR(bt1886InverseEotf(bt1886Eotf(-0.01, 0.005, 40), 0.005, 40), -0.01, 1e-12);
    EXPECT_DOUBLE_EQ(bt1886Eotf(-1, 0.005, 40), 0);
}
