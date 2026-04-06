#include "pipeline_manager.hpp"
#include <chrono>
#include <gst/gst.h>
#include <gtest/gtest.h>
#include <thread>

using json = nlohmann::json;

class PipelineManagerTest : public ::testing::Test {
protected:
  PipelineManager pm;

  void SetUp() override {
    bool loaded = pm.load_config("../tests/test_config.json");
    if (!loaded)
      loaded = pm.load_config("tests/test_config.json");
    ASSERT_TRUE(loaded) << "Failed to load test_config.json.";

    // Wait briefly for the internal pipeline nodes to reach PLAYING
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
  }

  void TearDown() override {
    // PipelineManager handles its own memory garbage collection natively on
    // destruct
  }
};

TEST_F(PipelineManagerTest, ReadConfiguration) {
  std::string out =
      pm.process_command("read structured_pipeline/jpegenc/quality");
  EXPECT_TRUE(out == "50" || out == "\"50\"");
}

TEST_F(PipelineManagerTest, WriteProperty) {
  std::string out =
      pm.process_command("write structured_pipeline/jpegenc/quality 80");
  EXPECT_NE(out.find("\"status\": \"OK\""), std::string::npos);

  std::string verify =
      pm.process_command("read structured_pipeline/jpegenc/quality");
  EXPECT_TRUE(verify == "80" || verify == "\"80\"");
}

TEST_F(PipelineManagerTest, WriteStatus) {
  std::string stop_out =
      pm.process_command("write structured_pipeline/status stop");
  EXPECT_NE(stop_out.find("\"status\": \"OK\""), std::string::npos);

  std::this_thread::sleep_for(std::chrono::milliseconds(100));

  std::string read_state = pm.process_command("read structured_pipeline/state");
  EXPECT_EQ(read_state, "PAUSED");

  std::string start_out =
      pm.process_command("write structured_pipeline/status start");
  EXPECT_NE(start_out.find("\"status\": \"OK\""), std::string::npos);
}

TEST_F(PipelineManagerTest, WriteCaps) {
  std::string out =
      pm.process_command("write structured_pipeline/jpegenc/link_caps "
                         "image/jpeg,width=800,height=600");
  EXPECT_NE(out.find("\"status\": \"OK\""), std::string::npos);

  std::string verify =
      pm.process_command("read structured_pipeline/jpegenc/link_caps");
  EXPECT_TRUE(verify == "image/jpeg,width=800,height=600" ||
              verify == "\"image/jpeg,width=800,height=600\"");
}

int main(int argc, char **argv) {
  // Explicitly initialize GStreamer ahead of the testing suite framework so
  // elements can resolve correctly
  gst_init(&argc, &argv);

  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
