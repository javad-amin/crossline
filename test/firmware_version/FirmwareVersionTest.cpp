#include <gtest/gtest.h>

#include "FirmwareVersion.h"

using firmware_version::isNewer;

TEST(FirmwareVersion, ComparesTheCrosslineNumber) {
  EXPECT_TRUE(isNewer("2.1.0.2", "2.1.0.1"));
  EXPECT_TRUE(isNewer("2.1.0.10", "2.1.0.9"));
  EXPECT_FALSE(isNewer("2.1.0.1", "2.1.0.1"));
  EXPECT_FALSE(isNewer("2.1.0.1", "2.1.0.2"));
}

TEST(FirmwareVersion, CrossPointPartComesFirst) {
  EXPECT_TRUE(isNewer("2.2.0.1", "2.1.0.9"));
  EXPECT_TRUE(isNewer("3.0.0.1", "2.9.9.9"));
  EXPECT_FALSE(isNewer("2.1.0.9", "2.2.0.1"));
}

TEST(FirmwareVersion, MissingCrosslineNumberIsZero) {
  EXPECT_TRUE(isNewer("2.1.0.1", "2.1.0"));
  EXPECT_FALSE(isNewer("2.1.0", "2.1.0.1"));
  EXPECT_FALSE(isNewer("2.1.0", "2.1.0"));
}

TEST(FirmwareVersion, AcceptsTagPrefix) {
  EXPECT_TRUE(isNewer("v2.1.0.2", "2.1.0.1"));
  EXPECT_FALSE(isNewer("v2.1.0.1", "2.1.0.1"));
}

TEST(FirmwareVersion, ReleaseReplacesItsCandidate) {
  EXPECT_TRUE(isNewer("2.1.0.1", "2.1.0.1-rc+abc1234"));
  EXPECT_FALSE(isNewer("2.1.0.1rc", "2.1.0.1-rc+abc1234"));
  EXPECT_FALSE(isNewer("2.1.0.1", "2.1.0.2-rc+abc1234"));
}

TEST(FirmwareVersion, DevelopmentBuildIsNotReplacedByTheSameVersion) {
  EXPECT_FALSE(isNewer("2.1.0.1", "2.1.0.1-dev-stable-abc1234"));
  EXPECT_TRUE(isNewer("2.1.0.2", "2.1.0.1-dev-stable-abc1234"));
}

TEST(FirmwareVersion, IgnoresUnreadableVersions) {
  EXPECT_FALSE(isNewer("fonts", "2.1.0.1"));
  EXPECT_FALSE(isNewer("", "2.1.0.1"));
  EXPECT_FALSE(isNewer("2.2", "2.1.0.1"));
}
