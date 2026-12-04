// File header
#include "data_stream_diagnostic.h"

// STL headers
#include <stdexcept>
#include <utility>

using sbg::DataStreamDiagnostic;

//---------------------------------------------------------------------//
//- Constructor                                                       -//
//---------------------------------------------------------------------//

DataStreamDiagnostic::DataStreamDiagnostic(double timeout, std::function<TimePoint()> now):
diagnostic_updater::DiagnosticTask("Data stream"),
timeout_(timeout),
now_(std::move(now)),
num_logs_received_(0)
{
  if (!(timeout > 0.0))
  {
    throw std::invalid_argument("the data stream timeout must be strictly positive");
  }

  start_time_     = now_();
  last_log_time_  = start_time_;
}

//---------------------------------------------------------------------//
//- Public  methods                                                   -//
//---------------------------------------------------------------------//

void DataStreamDiagnostic::notifyLogReceived()
{
  last_log_time_ = now_();
  num_logs_received_++;
}

void DataStreamDiagnostic::run(diagnostic_updater::DiagnosticStatusWrapper &ref_status)
{
  const std::chrono::duration<double> elapsed = now_() - last_log_time_;

  if (num_logs_received_ == 0)
  {
    if (elapsed > timeout_)
    {
      ref_status.summaryf(diagnostic_msgs::msg::DiagnosticStatus::ERROR, "No log received from the device since the driver started %.1f s ago", elapsed.count());
    }
    else
    {
      ref_status.summary(diagnostic_msgs::msg::DiagnosticStatus::WARN, "Waiting for the first log from the device");
    }
  }
  else if (elapsed > timeout_)
  {
    ref_status.summaryf(diagnostic_msgs::msg::DiagnosticStatus::ERROR, "No log received from the device for %.1f s", elapsed.count());
  }
  else
  {
    ref_status.summary(diagnostic_msgs::msg::DiagnosticStatus::OK, "Receiving logs from the device");
  }

  ref_status.add("Logs received", num_logs_received_);

  if (num_logs_received_ == 0)
  {
    ref_status.add("Time since last log (s)", "none received");
  }
  else
  {
    ref_status.addf("Time since last log (s)", "%.3f", elapsed.count());
  }

  ref_status.addf("Timeout (s)", "%.3f", timeout_.count());
}
