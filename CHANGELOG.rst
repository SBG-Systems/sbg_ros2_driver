^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
Changelog for package sbg_driver
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Forthcoming
-----------
* Update the bundled sbgECom to 6.0.4661-stable
* Forward generic position aiding to the INS from a sensor_msgs/NavSatFix topic
* Forward generic velocity aiding to the INS from a geometry_msgs/TwistWithCovarianceStamped topic
* Forward barometric altimeter aiding to the INS from a sensor_msgs/FluidPressure topic
* Configure the INS with the sbgInsRestApi (api/v1/settings/import) from a JSON settings export document referenced by the new ins.settingsFile parameter, uploaded to the HTTP server of the device on an Ethernet interface and sent through the sbgECom API tunnel on a serial one
* Add a libcurl dependency
* Remove the INS parameters from the yaml config files, only ROS related ones are left
* Deprecate the sbgECom command configuration path, built behind the SBG_USE_DEPRECATED_ECOM_CONFIG option (ON by default) and used as a runtime fallback for devices without sbgInsRestApi support
* Read the device information from the sbgInsRestApi api/v1/info endpoint, falling back to sbgEComCmdGetInfo
* Run the magnetic calibration over the sbgInsRestApi, falling back to the sbgECom commands
* Remove the output log rate parameters, every received SBG log is now published
* Remove the magnetometer calibration bandwidth parameter, it has no sbgInsRestApi equivalent
* Reopen the communication interface after an operation that reboots the device
* Add a nlohmann_json dependency
* Report the data stream state on /diagnostics, with an error when no log is received for driver.dataTimeout seconds
* Add a diagnostic_updater dependency

3.4.0 (2026-07-22)
------------------
* Use std::this_thread::sleep_for in log replay
* Enable MSVC math constants
* Proper integration of imu_short and remove dynamic tf-broadcaster for static transform
* Add sensor fusion integration section to README
* Document GNSS antenna and INS reference points in messages
* Fix use_enu handling of body-frame EKF outputs
* Fix body frame convention comments in IMU and Mag messages
* Fix wrapAnglePi returning out-of-range or reflected angles
* Add gps_frame_id parameter to fix GPS message frame ID
* Revert "Fix transformations to use correct parents and children frames"
* Use target_link_libraries instead of ament_target_dependencies to comply with new CMake standard
* Fix ECEF prime vertical radius to use e^2
* Fix month and day reading from wrong parameter key
* FEAT: Better rollover handling to avoid issues with late sensor messages
* Contributors: Braden Meyers, Fabian Freihube, Guido Linden, Samuel TOLEDANO, Tobias Fischer, michaelschleiss

3.3.2 (2025-11-14)
------------------
* Stop using CMake FetchContent to get sbgECom and update it to v5.3.2276-stable
* Contributors: Samuel TOLEDANO

3.3.1 (2025-11-10)
------------------
* fix: removed usage of deprecated tf2 C header
* Contributors: Fabian Freihube

3.3.0 (2025-10-17)
------------------
* Update README.md
* Don't apply scale factor on SbgImuData message, it already has the good unit
* Update sbgECom to latest stable
* Fix transformations to use correct parents and children frames
* Issue-35 Add Ellipse STL and URDF files
* fix lon&lat minutes snprintf format error in NMEA sentence for ntrip
* Update README
* uart: implement baudrate discovery mechanism
* Apply LSB on IMU messages
* Add file mode to replay sbgECom logs on the driver
* Provide /imu/data topic even if orientation is not available
* Handle INS internal clock rollover
* Fix timestamp computation for out-of-order messages
* Use cmake fetch content to get sbgECom, get the latest release and fix compilation issue
* Send odometry topic as soon as the solution mode is full navigation instead of waiting for position valid flag
* Use imu_short to populate standard topics
* Improved documentation
* Contributors: Christoph Gruber, Kaoutar Benmakhlouf, Samuel Toledano, djason-todd

3.2.0 (2024-10-17)
------------------
* Update README with ROS2 commands to launch magnetic calibration
* Fix segfault when running magnetic calibration
* Removed unused flags from SbgEkfStatus message
* Added new flags to SbgShipMotionStatus message
* Improved SbgStatusAiding message with new flags
* Improved SbgPosStatus message with new flags
* Improved SbgEkfStatus message with new flags
* Improved SbgStatusGeneral message with datalogger and cpu flags
* Updated documentation for sbgGpsPos message
* Updated documentation for sbgGpsHdt message
* Improved SbgUtcTime message with internal clock quality indicators
* Improved SbgStatusCom message with ethernet tx and rx status
* Improved SbgGpsHdt message with number of SV tracked and used
* Improved SbgGpsPos message with numSvTracked
* Improved SbgGpsPosStatus message with spoofing, jamming and OSNMA status
* Updated config files with new messages
* Removed obsolete documentation
* Updated published topic list
* Added missing topic names
* Updated dependencies requirement
* Added settings log_ekf_rot_accel_body / log_ekf_rot_accel_ned / log_ekf_vel_body
* Fixed functions description
* Added SbgEkfRotAccel body and NED messages
* Added SbgEkfVelBody message
* Fixing compiling issues
* Updated sbgECom lib with version 4.0-1987-stable
* Fixed typos about lever arm
* Fixed config applier for IMU Alignment / Aiding / Odometer lever arms
* Remove boost dependency
  (cherry picked from commit ab54c33f1e442c3737dd8e1c09a8b6f36c2c1afa)
* Cleanup
* Moved LLAtoECEF into a helper
* Variable naming
* WIP code cleanup
* Class documentation
* Code indentation
* Utm as class
* Indentation fix
* Updated sbg_utm documentation and function prototype
* Added documentation on Utm structure
* Added documentation on Position class
* Added Position class
* Factory for UTM data
* Fixed space / tabluations issues
* Code indentation
* SbgUtm documentation
* Using fma for computation
* Added constexpr to some variables
* Using pow instead of multiply
* Reworked createRosPointStampedMessage computations
* Removed sendTransform in fillTransform method
* Moved functions into helper namespace
* Moved UTM initialization into its own class
* Removed catkin reference in CMakeLists.txt
* Updated naming convention
* Improved ENU/NED documentation
* Disabling ROS standard message when in NED frame convention
* Reverted NED to ENU quaternion conversion
* Quaternion: cleaner version for NED to ENU conversion
* Reworked odometry message
* Quaternion: NED to ENU conversion rework
* Updated readme about ENU frame convention
* Reworked angle wrapping functions
* Added range for Euler angle measurement.
* More explicit naming for quaternions
* Reverted NED to ENU array conversion
* Documentation update
* odom->base_link is now correct in NED mode
* Renamed function.
* Fixed variable inversion.
* odom->base_link is now correct in NED mode
* Refactored NED to ENU array conversion
* Updated ROS messages documentation
* Fixed Euler / Quaternion orientation in ENU mode
* Fixed nmea output condition
* Compilation fixes
* NTRIP: GGA generation Work In Progress with the following fixex:
  - GPS to UTC time correctly apply leap second offset
  - GGA only sent if a valid position is available
  - GGA is sent at 1 Hz only
  - Minor improvements
  Code is not yet tested nor build
* Compilation fix
* Improved GGA generation and code cleanup
* Improved RTCM and NMEA parameters naming
* Code cleanup - removed (void) as it is not recommended in C++
* Reworked and improved main project README and small fixed in yaml examples
* Added documentation about RTCM messages and device configuration.
* Removed MessageSubscriber class
* Switched dependency from mavros_msgs to rtcm_msgs
* Updated documentation
* Removed SbgInterface as class member
* Removed threaded subscription.
* Namespace related coding style fix
* Fixes in GGA serialization
* Realigned members.
* Code documentation
* Improved NMEA GGA message
* Added rtcm / nmea parameters in config files
* Fixed deprecated header warning
* Added publisher for nmea msg
* Added subscription to RTCM msg
* remove build status
* fix build on Windows
* time_reference parameter fix
* Fix deprecated use of rosidl_target_interfaces
  The use of rosidl_target_interfaces is deprecated (see [Humble release notes](http://docs.ros.org.ros.informatik.uni-freiburg.de/en/humble/Releases/Release-Humble-Hawksbill.html#deprecation-of-rosidl-target-interfaces). Here that actually causes an issue with CMake not setting the right include directory paths, breaking `colcon build` on humble.
  This applies the documented update, making the driver build under Humble
* Contributors: Michael Zemb, Raphael Siryani, Samuel Toledano, SanderVanDijk-StreetDrone, Timon Mentink, VladimirL, cledant, rsiryani

3.1.0 (2021-10-18)
------------------
* Add imu/odometry publisher
  * Fix dependencies
  * Fix wrong SbgGpsHdt description
  * Update doc
  * Add missing MIT licences
  * Based on release 3.1 of ros1 driver
* Add ENU/NED option, rework frame IDs, time stamps and driver frequency.
  * Add parameters to set frame ID and ENU convention
  * Add a parameter to select header stamp source and read ROS time when publishing the message
  * Remove node ros::Rate period auto computation and only read it from a node parameter
  * Update documentation and messages definitions
  * Fix timeStamp value initializing in SbgEkfNavMessage
  * Based on release 3.0.0 of ros1 driver
* update maintainer
* print interface details at startup
* fix configuration files
* Contributors: Michael Zemb, Raphael Siryani

1.0.1 (2020-07-09)
------------------
* Update Licenses
* First version
