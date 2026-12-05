/*!
*  \file         data_stream_diagnostic.h
*  \author       SBG Systems
*  \date         04/12/2026
*
*  \brief        Diagnostic task reporting whether the driver still receives logs from the device.
*
*  The task is fed by the sbgECom receive callback, so it covers the serial, UDP and file
*  interfaces alike, and is published on /diagnostics by a diagnostic_updater::Updater.
*
*  \section CodeCopyright Copyright Notice
*  MIT License
*
*  Copyright (c) 2026 SBG Systems
*
*  Permission is hereby granted, free of charge, to any person obtaining a copy
*  of this software and associated documentation files (the "Software"), to deal
*  in the Software without restriction, including without limitation the rights
*  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
*  copies of the Software, and to permit persons to whom the Software is
*  furnished to do so, subject to the following conditions:
*
*  The above copyright notice and this permission notice shall be included in all
*  copies or substantial portions of the Software.
*
*  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
*  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
*  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
*  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
*  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
*  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
*  SOFTWARE.
*/

#ifndef SBG_ROS_DATA_STREAM_DIAGNOSTIC_H
#define SBG_ROS_DATA_STREAM_DIAGNOSTIC_H

// ROS headers
#include <diagnostic_updater/diagnostic_updater.hpp>

// STL headers
#include <chrono>
#include <cstdint>
#include <functional>

namespace sbg
{
/*!
 * Diagnostic task watching the stream of logs received from the device.
 *
 * The task reports:
 *  - OK while logs keep arriving within the timeout,
 *  - WARN until the first log is received, as long as the timeout has not elapsed since the
 *    task was created,
 *  - ERROR once no log has been received for longer than the timeout.
 *
 * Time is measured with a monotonic clock, so the status doesn't depend on the ROS time source.
 */
class DataStreamDiagnostic : public diagnostic_updater::DiagnosticTask
{
public:

  //---------------------------------------------------------------------//
  //- Public definitions                                                -//
  //---------------------------------------------------------------------//

  using Clock     = std::chrono::steady_clock;
  using TimePoint = Clock::time_point;

  //---------------------------------------------------------------------//
  //- Constructor                                                       -//
  //---------------------------------------------------------------------//

  /*!
   * Constructor.
   *
   * \param[in] timeout           Time without any received log after which the data stream is reported as lost (in seconds), must be strictly positive.
   * \param[in] now               Function returning the current time, the monotonic clock by default.
   */
  explicit DataStreamDiagnostic(double timeout, std::function<TimePoint()> now = Clock::now);

  //---------------------------------------------------------------------//
  //- Public  methods                                                   -//
  //---------------------------------------------------------------------//

  /*!
   * Record that a log has been received from the device.
   */
  void notifyLogReceived();

  /*!
   * Fill the diagnostic status from the time elapsed since the last received log.
   *
   * \param[out] ref_status       Diagnostic status to fill.
   */
  void run(diagnostic_updater::DiagnosticStatusWrapper &ref_status) override;

private:

  //---------------------------------------------------------------------//
  //- Private variables                                                 -//
  //---------------------------------------------------------------------//

  std::chrono::duration<double>                             timeout_;
  std::function<TimePoint()>                                now_;
  TimePoint                                                 start_time_;
  TimePoint                                                 last_log_time_;
  uint64_t                                                  num_logs_received_;
};
}

#endif // SBG_ROS_DATA_STREAM_DIAGNOSTIC_H
