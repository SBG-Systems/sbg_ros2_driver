// File header
#include <data_stream_diagnostic.h>

// Test framework
#include <gtest/gtest.h>

// STL headers
#include <chrono>
#include <map>
#include <stdexcept>
#include <string>

using sbg::DataStreamDiagnostic;
using diagnostic_msgs::msg::DiagnosticStatus;

namespace
{
  /*!
   * Monotonic clock driven by the test.
   */
  class FakeClock
  {
  public:

    DataStreamDiagnostic::TimePoint now() const
    {
      return now_;
    }

    void advance(double seconds)
    {
      now_ += std::chrono::duration_cast<DataStreamDiagnostic::Clock::duration>(std::chrono::duration<double>(seconds));
    }

  private:

    DataStreamDiagnostic::TimePoint now_{std::chrono::seconds(1000)};
  };

  /*!
   * Run the task and return its status.
   */
  DiagnosticStatus runTask(DataStreamDiagnostic &ref_task)
  {
    diagnostic_updater::DiagnosticStatusWrapper status;

    ref_task.run(status);

    return status;
  }

  /*!
   * Return the key/value pairs of a status as a map.
   */
  std::map<std::string, std::string> valuesOf(const DiagnosticStatus &ref_status)
  {
    std::map<std::string, std::string> values;

    for (const auto &ref_key_value : ref_status.values)
    {
      values[ref_key_value.key] = ref_key_value.value;
    }

    return values;
  }

  class DataStreamDiagnosticTest : public ::testing::Test
  {
  protected:

    FakeClock             clock_;
    DataStreamDiagnostic  task_{1.0, [this]() { return clock_.now(); }};
  };
}

TEST_F(DataStreamDiagnosticTest, isNamedDataStream)
{
  EXPECT_EQ(task_.getName(), "Data stream");
}

TEST_F(DataStreamDiagnosticTest, warnsWhileWaitingForTheFirstLog)
{
  clock_.advance(0.5);

  const auto status = runTask(task_);
  auto values = valuesOf(status);

  EXPECT_EQ(status.level, DiagnosticStatus::WARN);
  EXPECT_EQ(values["Logs received"], "0");
  EXPECT_EQ(values["Time since last log (s)"], "none received");
  EXPECT_EQ(values["Timeout (s)"], "1.000");
}

TEST_F(DataStreamDiagnosticTest, reportsAnErrorWhenNoLogArrivesAfterStartUp)
{
  clock_.advance(1.5);

  const auto status = runTask(task_);

  EXPECT_EQ(status.level, DiagnosticStatus::ERROR);
  EXPECT_NE(status.message.find("since the driver started"), std::string::npos) << status.message;
  EXPECT_EQ(valuesOf(status)["Logs received"], "0");
}

TEST_F(DataStreamDiagnosticTest, isOkWhileLogsArriveWithinTheTimeout)
{
  for (int i = 0; i < 10; i++)
  {
    clock_.advance(0.9);
    task_.notifyLogReceived();
  }

  clock_.advance(0.25);

  const auto status = runTask(task_);
  auto values = valuesOf(status);

  EXPECT_EQ(status.level, DiagnosticStatus::OK);
  EXPECT_EQ(values["Logs received"], "10");
  EXPECT_EQ(values["Time since last log (s)"], "0.250");
}

TEST_F(DataStreamDiagnosticTest, reportsAnErrorOnceTheStreamStopsThenRecovers)
{
  task_.notifyLogReceived();
  clock_.advance(1.0);

  //
  // The timeout itself is still accepted, only a longer silence is an error.
  //
  EXPECT_EQ(runTask(task_).level, DiagnosticStatus::OK);

  clock_.advance(0.5);

  const auto stalled = runTask(task_);

  EXPECT_EQ(stalled.level, DiagnosticStatus::ERROR);
  EXPECT_EQ(stalled.message, "No log received from the device for 1.5 s");
  EXPECT_EQ(valuesOf(stalled)["Time since last log (s)"], "1.500");

  task_.notifyLogReceived();

  const auto recovered = runTask(task_);

  EXPECT_EQ(recovered.level, DiagnosticStatus::OK);
  EXPECT_EQ(valuesOf(recovered)["Logs received"], "2");
}

TEST(DataStreamDiagnostic, rejectsANonPositiveTimeout)
{
  EXPECT_THROW(DataStreamDiagnostic(0.0), std::invalid_argument);
  EXPECT_THROW(DataStreamDiagnostic(-1.0), std::invalid_argument);
}
