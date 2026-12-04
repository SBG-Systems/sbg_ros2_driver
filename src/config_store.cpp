// File header
#include "config_store.h"

using sbg::ConfigStore;

/*!
 * Class to handle the driver configuration.
 */
//---------------------------------------------------------------------//
//- Constructor                                                       -//
//---------------------------------------------------------------------//

ConfigStore::ConfigStore():
serial_communication_(false),
upd_communication_(false),
file_communication_(false),
configure_through_ros_(false),
legacy_params_present_(false),
ros_standard_output_(false),
rtcm_subscribe_(false),
nmea_publish_(false),
position_input_{false, ""},
velocity_input_{false, ""},
air_data_input_{false, ""},
velocity_input_frame_(aiding::VelocityFrame::NED)
{

}

//---------------------------------------------------------------------//
//- Private  methods                                                  -//
//---------------------------------------------------------------------//

void ConfigStore::loadDriverParameters(const rclcpp::Node& ref_node_handle)
{
  rate_frequency_ = getParameter<uint32_t>(ref_node_handle, "driver.frequency", 400);

  //
  // The timeout is a floating point number of seconds, but a whole number written in the yaml
  // file is loaded as an integer parameter, so both types are accepted.
  //
  rclcpp::Parameter data_timeout;

  if (!ref_node_handle.get_parameter("driver.dataTimeout", data_timeout))
  {
    data_timeout_ = 2.0;
  }
  else if (data_timeout.get_type() == rclcpp::ParameterType::PARAMETER_INTEGER)
  {
    data_timeout_ = static_cast<double>(data_timeout.as_int());
  }
  else
  {
    data_timeout_ = data_timeout.as_double();
  }

  if (data_timeout_ < 0.0)
  {
    rclcpp::exceptions::throw_from_rcl_error(RMW_RET_ERROR, "driver.dataTimeout must be positive, or 0 to disable the data stream diagnostic");
  }
}

void ConfigStore::loadOdomParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<bool>       ("odometry.enable"   , odom_enable_          , false);
  ref_node_handle.get_parameter_or<bool>       ("odometry.publishTf", odom_publish_tf_      , false);
  ref_node_handle.get_parameter_or<std::string>("odometry.odomFrameId", odom_frame_id_      , "odom");
  ref_node_handle.get_parameter_or<std::string>("odometry.baseFrameId", odom_base_frame_id_ , "base_link");
  ref_node_handle.get_parameter_or<std::string>("odometry.initFrameId", odom_init_frame_id_ , "map");
}

void ConfigStore::loadCommunicationParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<bool>("confWithRos", configure_through_ros_, false);

  if (ref_node_handle.has_parameter("uartConf.portName"))
  {
    serial_communication_ = true;
    ref_node_handle.get_parameter_or<std::string>("uartConf.portName", uart_port_name_, "/dev/ttyUSB0");
    ref_node_handle.get_parameter_or<std::vector<int64_t>>("uartConf.fallbackBaudRates", uart_fallback_baud_rates_, {});

    uart_baud_rate_ = getParameter<uint32_t>(ref_node_handle, "uartConf.baudRate", 0);
  }
  else if (ref_node_handle.has_parameter("ipConf.ipAddress"))
  {
    std::string ip_address;
    ref_node_handle.get_parameter_or<std::string>("ipConf.ipAddress", ip_address, "0.0.0.0");

    upd_communication_  = true;
    sbg_ip_address_     = sbgNetworkIpFromString(ip_address.c_str());
    out_port_address_   = getParameter<uint32_t>(ref_node_handle, "ipConf.out_port", 0);
    in_port_address_    = getParameter<uint32_t>(ref_node_handle, "ipConf.in_port", 0);
  }
  else if (ref_node_handle.has_parameter("fileConf.path"))
  {
    file_communication_ = true;
    ref_node_handle.get_parameter_or<std::string>("fileConf.path", sbg_file_, "sbg_data.dat");
  }
  else
  {
    rclcpp::exceptions::throw_from_rcl_error(RMW_RET_ERROR, "SBG DRIVER - Invalid communication interface parameters.");
  }
}

void ConfigStore::loadInsParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<std::string>("ins.settingsFile", ins_settings_file_, "");

  //
  // The presence of a device configuration parameter tells that the configuration is
  // still using the deprecated sbgECom command path.
  //
  legacy_params_present_ = ref_node_handle.has_parameter("sensorParameters.motionProfile");
}

void ConfigStore::loadMagnetometersParameters(const rclcpp::Node& ref_node_handle)
{
  mag_calib_mode_ = getParameter<SbgEComMagCalibMode>(ref_node_handle, "magnetometer.calibration.mode", SBG_ECOM_MAG_CALIB_MODE_2D);
}

void ConfigStore::loadOutputFrameParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<bool>("output.use_enu", use_enu_, false);

  if (use_enu_)
  {
    ref_node_handle.get_parameter_or<std::string>("output.frame_id", frame_id_, "imu_link");
  }
  else
  {
    ref_node_handle.get_parameter_or<std::string>("output.frame_id", frame_id_, "imu_link_ned");
  }

  // GPS logs are expressed at the GNSS antenna phase center, not at the IMU.
  // Fall back to frame_id to keep the previous behavior when unset.
  ref_node_handle.get_parameter_or<std::string>("output.gps_frame_id", gps_frame_id_, frame_id_);
}

void ConfigStore::loadOutputTimeReference(const rclcpp::Node& ref_node_handle, const std::string& ref_key)
{
  std::string time_reference;

  ref_node_handle.get_parameter_or<std::string>(ref_key, time_reference, "ros");

  if (time_reference == "ros")
  {
    time_reference_ = TimeReference::ROS;
  }
  else if (time_reference == "ins_unix")
  {
    time_reference_ = TimeReference::INS_UNIX;
  }
  else
  {
    rclcpp::exceptions::throw_from_rcl_error(RMW_RET_ERROR, "unknown time reference: " + time_reference);
  }
}

void ConfigStore::loadRtcmParameters(const rclcpp::Node &ref_node_handle)
{
  std::string     topic_name;
  std::string     rtcm_namespace;

  ref_node_handle.get_parameter_or<bool>("rtcm.subscribe",          rtcm_subscribe_,        false);
  ref_node_handle.get_parameter_or<std::string>("rtcm.topic_name",  topic_name,             "rtcm");
  ref_node_handle.get_parameter_or<std::string>("rtcm.namespace",   rtcm_namespace,         "ntrip_client");

  rtcm_full_topic_ = rtcm_namespace + "/" + topic_name;
}

void ConfigStore::loadNmeaParameters(const rclcpp::Node &ref_node_handle)
{
  std::string     topic_name;
  std::string     nmea_namespace;

  ref_node_handle.get_parameter_or<bool>("nmea.publish",            nmea_publish_,          false);
  ref_node_handle.get_parameter_or<std::string>("nmea.topic_name",  topic_name,             "nmea");
  ref_node_handle.get_parameter_or<std::string>("nmea.namespace",   nmea_namespace,         "ntrip_client");

  nmea_full_topic_ = nmea_namespace + "/" + topic_name;
}

void ConfigStore::loadAidingInputParameters(const rclcpp::Node &ref_node_handle)
{
  std::string     velocity_frame;

  ref_node_handle.get_parameter_or<bool>("aidingInput.position.subscribe",         position_input_.subscribe,  false);
  ref_node_handle.get_parameter_or<std::string>("aidingInput.position.topic_name", position_input_.topic,      "position");

  ref_node_handle.get_parameter_or<bool>("aidingInput.velocity.subscribe",         velocity_input_.subscribe,  false);
  ref_node_handle.get_parameter_or<std::string>("aidingInput.velocity.topic_name", velocity_input_.topic,      "velocity");
  ref_node_handle.get_parameter_or<std::string>("aidingInput.velocity.frame",      velocity_frame,             "ned");

  ref_node_handle.get_parameter_or<bool>("aidingInput.airData.subscribe",          air_data_input_.subscribe,  false);
  ref_node_handle.get_parameter_or<std::string>("aidingInput.airData.topic_name",  air_data_input_.topic,      "airData");

  if (velocity_frame == "ned")
  {
    velocity_input_frame_ = aiding::VelocityFrame::NED;
  }
  else if (velocity_frame == "enu")
  {
    velocity_input_frame_ = aiding::VelocityFrame::ENU;
  }
  else if (velocity_frame == "frd")
  {
    velocity_input_frame_ = aiding::VelocityFrame::FRD;
  }
  else if (velocity_frame == "flu")
  {
    velocity_input_frame_ = aiding::VelocityFrame::FLU;
  }
  else
  {
    rclcpp::exceptions::throw_from_rcl_error(RMW_RET_ERROR, "unknown velocity aiding input frame: " + velocity_frame);
  }
}

#ifdef SBG_USE_DEPRECATED_ECOM_CONFIG

void ConfigStore::loadSensorParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<double>("sensorParameters.initLat", init_condition_conf_.latitude, 48.419727);
  ref_node_handle.get_parameter_or<double>("sensorParameters.initLong", init_condition_conf_.longitude, -4.472119);
  ref_node_handle.get_parameter_or<double>("sensorParameters.initAlt", init_condition_conf_.altitude, 100);

  init_condition_conf_.year     = getParameter<uint16_t>(ref_node_handle, "sensorParameters.year", 2018);
  init_condition_conf_.month    = getParameter<uint8_t>(ref_node_handle, "sensorParameters.month", 03);
  init_condition_conf_.day      = getParameter<uint8_t>(ref_node_handle, "sensorParameters.day", 10);

  motion_profile_model_info_ = getParameter<SbgEComMotionProfileStdIds>(ref_node_handle, "sensorParameters.motionProfile", SBG_ECOM_MOTION_PROFILE_GENERAL_PURPOSE);
}

void ConfigStore::loadImuAlignementParameters(const rclcpp::Node& ref_node_handle)
{
  sensor_alignement_info_.axisDirectionX  = getParameter<SbgEComAxisDirection>(ref_node_handle, "imuAlignementLeverArm.axisDirectionX", SBG_ECOM_ALIGNMENT_FORWARD);
  sensor_alignement_info_.axisDirectionY  = getParameter<SbgEComAxisDirection>(ref_node_handle, "imuAlignementLeverArm.axisDirectionY", SBG_ECOM_ALIGNMENT_FORWARD);

  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.misRoll", sensor_alignement_info_.misRoll, 0.0f);
  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.misPitch", sensor_alignement_info_.misPitch, 0.0f);
  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.misYaw", sensor_alignement_info_.misYaw, 0.0f);

  float sensor_lever_arm[3];
  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.leverArmX", sensor_lever_arm[0], 0.0f);
  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.leverArmY", sensor_lever_arm[1], 0.0f);
  ref_node_handle.get_parameter_or<float>("imuAlignementLeverArm.leverArmZ", sensor_lever_arm[2], 0.0f);

  sensor_lever_arm_ = SbgVector3<float>(sensor_lever_arm, 3);
}

void ConfigStore::loadAidingAssignementParameters(const rclcpp::Node& ref_node_handle)
{
  aiding_assignement_conf_.gps1Port         = getParameter<SbgEComModulePortAssignment>(ref_node_handle, "aidingAssignment.gnss1ModulePortAssignment", SBG_ECOM_MODULE_PORT_B);
  aiding_assignement_conf_.gps1Sync         = getParameter<SbgEComModuleSyncAssignment>(ref_node_handle, "aidingAssignment.gnss1ModuleSyncAssignment", SBG_ECOM_MODULE_SYNC_DISABLED);
  aiding_assignement_conf_.rtcmPort         = getParameter<SbgEComModulePortAssignment>(ref_node_handle, "aidingAssignment.rtcmPortAssignment", SBG_ECOM_MODULE_DISABLED);
  aiding_assignement_conf_.odometerPinsConf = getParameter<SbgEComOdometerPinAssignment>(ref_node_handle, "aidingAssignment.odometerPinAssignment", SBG_ECOM_MODULE_ODO_DISABLED);
}

void ConfigStore::loadGnssParameters(const rclcpp::Node& ref_node_handle)
{
  gnss_model_info_ = getParameter<SbgEComGnssModelsStdIds>(ref_node_handle, "gnss.gnss_model_id", SBG_ECOM_GNSS_MODEL_NMEA);

  ref_node_handle.get_parameter_or<float>("gnss.primaryLeverArmX", gnss_installation_.leverArmPrimary[0], 0.0f);
  ref_node_handle.get_parameter_or<float>("gnss.primaryLeverArmY", gnss_installation_.leverArmPrimary[1], 0.0f);
  ref_node_handle.get_parameter_or<float>("gnss.primaryLeverArmZ", gnss_installation_.leverArmPrimary[2], 0.0f);
  ref_node_handle.get_parameter_or<bool>("gnss.primaryLeverPrecise", gnss_installation_.leverArmPrimaryPrecise, true);
  ref_node_handle.get_parameter_or<float>("gnss.secondaryLeverArmX", gnss_installation_.leverArmSecondary[0], 0.0f);
  ref_node_handle.get_parameter_or<float>("gnss.secondaryLeverArmY", gnss_installation_.leverArmSecondary[1], 0.0f);
  ref_node_handle.get_parameter_or<float>("gnss.secondaryLeverArmZ", gnss_installation_.leverArmSecondary[2], 0.0f);
  gnss_installation_.leverArmSecondaryMode = getParameter<SbgEComGnssInstallationMode>(ref_node_handle, "gnss.secondaryLeverMode", SBG_ECOM_GNSS_INSTALLATION_MODE_SINGLE);

  gnss_rejection_conf_.position = getParameter<SbgEComRejectionMode>(ref_node_handle, "gnss.posRejectMode", SBG_ECOM_AUTOMATIC_MODE);
  gnss_rejection_conf_.velocity = getParameter<SbgEComRejectionMode>(ref_node_handle, "gnss.velRejectMode", SBG_ECOM_AUTOMATIC_MODE);
  gnss_rejection_conf_.hdt      = getParameter<SbgEComRejectionMode>(ref_node_handle, "gnss.hdtRejectMode", SBG_ECOM_AUTOMATIC_MODE);
}

void ConfigStore::loadOdometerParameters(const rclcpp::Node& ref_node_handle)
{
  ref_node_handle.get_parameter_or<float>("odom.gain", odometer_conf_.gain, 4800.0f);
  ref_node_handle.get_parameter_or<bool>("odom.direction", odometer_conf_.reverseMode, false);

  float array_odometer_lever_arm[3];
  ref_node_handle.get_parameter_or<float>("odom.leverArmX", array_odometer_lever_arm[0], 0.0f);
  ref_node_handle.get_parameter_or<float>("odom.leverArmY", array_odometer_lever_arm[1], 0.0f);
  ref_node_handle.get_parameter_or<float>("odom.leverArmZ", array_odometer_lever_arm[2], 0.0f);

  odometer_lever_arm_ = SbgVector3<float>(array_odometer_lever_arm, 3);

  odometer_conf_.gainError          = getParameter<uint8_t>(ref_node_handle, "odom.gain_error", 0.1);
  odometer_rejection_conf_.velocity = getParameter<SbgEComRejectionMode>(ref_node_handle, "odom.rejectMode", SBG_ECOM_AUTOMATIC_MODE);
}

void ConfigStore::loadOutputConfiguration(const rclcpp::Node& ref_node_handle, const std::string& ref_key, SbgEComClass sbg_msg_class, SbgEComMsgId sbg_msg_id)
{
  SbgLogOutput log_output;

  log_output.message_class  = sbg_msg_class;
  log_output.message_id     = sbg_msg_id;
  log_output.output_mode    = getParameter<SbgEComOutputMode>(ref_node_handle, ref_key, SBG_ECOM_OUTPUT_MODE_DISABLED);

  output_modes_.push_back(log_output);
}

void ConfigStore::loadDeprecatedInsParameters(const rclcpp::Node& ref_node_handle)
{
  output_port_          = getParameter<SbgEComOutputPort>(ref_node_handle, "uartConf.portID", SBG_ECOM_OUTPUT_PORT_A);
  mag_calib_bandwidth_  = getParameter<SbgEComMagCalibBandwidth>(ref_node_handle, "magnetometer.calibration.bandwidth", SBG_ECOM_MAG_CALIB_HIGH_BW);

  loadSensorParameters(ref_node_handle);
  loadImuAlignementParameters(ref_node_handle);
  loadAidingAssignementParameters(ref_node_handle);
  loadGnssParameters(ref_node_handle);
  loadOdometerParameters(ref_node_handle);

  mag_model_info_                   = getParameter<SbgEComMagModelsStdId>(ref_node_handle, "magnetometer.magnetometerModel", SBG_ECOM_MAG_MODEL_INTERNAL_NORMAL);
  mag_rejection_conf_.magneticField  = getParameter<SbgEComRejectionMode>(ref_node_handle, "magnetometer.magnetometerRejectMode", SBG_ECOM_AUTOMATIC_MODE);

  loadOutputConfiguration(ref_node_handle, "output.log_status",               SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_STATUS);

  loadOutputConfiguration(ref_node_handle, "output.log_imu_data",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_IMU_DATA);

  loadOutputConfiguration(ref_node_handle, "output.log_ekf_euler",            SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_EULER);
  loadOutputConfiguration(ref_node_handle, "output.log_ekf_quat",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_QUAT);
  loadOutputConfiguration(ref_node_handle, "output.log_ekf_nav",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_NAV);
  loadOutputConfiguration(ref_node_handle, "output.log_ekf_rot_accel_body",   SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_ROT_ACCEL_BODY);
  loadOutputConfiguration(ref_node_handle, "output.log_ekf_rot_accel_ned",    SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_ROT_ACCEL_NED);
  loadOutputConfiguration(ref_node_handle, "output.log_ekf_vel_body",         SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EKF_VEL_BODY);

  loadOutputConfiguration(ref_node_handle, "output.log_ship_motion",          SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_SHIP_MOTION);

  loadOutputConfiguration(ref_node_handle, "output.log_utc_time",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_UTC_TIME);

  loadOutputConfiguration(ref_node_handle, "output.log_mag",                  SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_MAG);
  loadOutputConfiguration(ref_node_handle, "output.log_mag_calib",            SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_MAG_CALIB);

  loadOutputConfiguration(ref_node_handle, "output.log_gps1_vel",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_GPS1_VEL);
  loadOutputConfiguration(ref_node_handle, "output.log_gps1_pos",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_GPS1_POS);
  loadOutputConfiguration(ref_node_handle, "output.log_gps1_hdt",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_GPS1_HDT);
  loadOutputConfiguration(ref_node_handle, "output.log_gps1_raw",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_GPS1_RAW);

  loadOutputConfiguration(ref_node_handle, "output.log_odo_vel",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_ODO_VEL);

  loadOutputConfiguration(ref_node_handle, "output.log_event_a",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EVENT_A);
  loadOutputConfiguration(ref_node_handle, "output.log_event_b",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EVENT_B);
  loadOutputConfiguration(ref_node_handle, "output.log_event_c",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EVENT_C);
  loadOutputConfiguration(ref_node_handle, "output.log_event_d",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EVENT_D);
  loadOutputConfiguration(ref_node_handle, "output.log_event_e",              SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_EVENT_E);

  loadOutputConfiguration(ref_node_handle, "output.log_air_data",             SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_AIR_DATA);

  loadOutputConfiguration(ref_node_handle, "output.log_imu_short",            SBG_ECOM_CLASS_LOG_ECOM_0, SBG_ECOM_LOG_IMU_SHORT);
}

#endif // SBG_USE_DEPRECATED_ECOM_CONFIG

//---------------------------------------------------------------------//
//- Parameters                                                        -//
//---------------------------------------------------------------------//

bool ConfigStore::checkConfigWithRos() const
{
  return configure_through_ros_;
}

const std::string &ConfigStore::getInsSettingsFile() const
{
  return ins_settings_file_;
}

bool ConfigStore::hasLegacyInsParameters() const
{
  return legacy_params_present_;
}

bool ConfigStore::isInterfaceSerial() const
{
  return serial_communication_;
}

const std::string &ConfigStore::getUartPortName() const
{
  return uart_port_name_;
}

uint32_t ConfigStore::getBaudRate() const
{
  return uart_baud_rate_;
}

const std::vector<int64_t> ConfigStore::getFallbackBaudRates() const
{
  return uart_fallback_baud_rates_;
}

bool ConfigStore::isInterfaceUdp() const
{
  return upd_communication_;
}

sbgIpAddress ConfigStore::getIpAddress() const
{
  return sbg_ip_address_;
}

uint32_t ConfigStore::getOutputPortAddress() const
{
  return out_port_address_;
}

uint32_t ConfigStore::getInputPortAddress() const
{
  return in_port_address_;
}

bool ConfigStore::isInterfaceFile() const
{
  return file_communication_;
}

const std::string &ConfigStore::getFile() const
{
  return sbg_file_;
}

const SbgEComMagCalibMode &ConfigStore::getMagnetometerCalibMode() const
{
  return mag_calib_mode_;
}

bool ConfigStore::checkRosStandardMessages() const
{
  return ros_standard_output_;
}

uint32_t ConfigStore::getReadingRateFrequency() const
{
  return rate_frequency_;
}

double ConfigStore::getDataTimeout() const
{
  return data_timeout_;
}

const std::string &ConfigStore::getFrameId() const
{
  return frame_id_;
}

const std::string &ConfigStore::getGpsFrameId() const
{
  return gps_frame_id_;
}

bool ConfigStore::getUseEnu() const
{
  return use_enu_;
}

sbg::TimeReference ConfigStore::getTimeReference() const
{
  return time_reference_;
}

bool ConfigStore::getOdomEnable() const
{
  return odom_enable_;
}

bool ConfigStore::getOdomPublishTf() const
{
  return odom_publish_tf_;
}

const std::string &ConfigStore::getOdomFrameId() const
{
  return odom_frame_id_;
}

const std::string &ConfigStore::getOdomBaseFrameId() const
{
  return odom_base_frame_id_;
}

const std::string &ConfigStore::getOdomInitFrameId() const
{
  return odom_init_frame_id_;
}

bool ConfigStore::shouldSubscribeToRtcm() const
{
  return rtcm_subscribe_;
}

const std::string &ConfigStore::getRtcmFullTopic() const
{
  return rtcm_full_topic_;
}

const sbg::AidingInputConf &ConfigStore::getPositionInputConf() const
{
  return position_input_;
}

const sbg::AidingInputConf &ConfigStore::getVelocityInputConf() const
{
  return velocity_input_;
}

sbg::aiding::VelocityFrame ConfigStore::getVelocityInputFrame() const
{
  return velocity_input_frame_;
}

const sbg::AidingInputConf &ConfigStore::getAirDataInputConf() const
{
  return air_data_input_;
}

bool ConfigStore::shouldPublishNmea() const
{
  return nmea_publish_;
}

const std::string &ConfigStore::getNmeaFullTopic() const
{
  return nmea_full_topic_;
}

#ifdef SBG_USE_DEPRECATED_ECOM_CONFIG

const SbgEComMagCalibBandwidth &ConfigStore::getMagnetometerCalibBandwidth() const
{
  return mag_calib_bandwidth_;
}

SbgEComOutputPort ConfigStore::getOutputPort() const
{
  return output_port_;
}

const SbgEComInitConditionConf &ConfigStore::getInitialConditions() const
{
  return init_condition_conf_;
}

const SbgEComMotionProfileStdIds &ConfigStore::getMotionProfile() const
{
  return motion_profile_model_info_;
}

const SbgEComSensorAlignmentInfo &ConfigStore::getSensorAlignement() const
{
  return sensor_alignement_info_;
}

const sbg::SbgVector3<float> &ConfigStore::getSensorLeverArm() const
{
  return sensor_lever_arm_;
}

const SbgEComAidingAssignConf &ConfigStore::getAidingAssignement() const
{
  return aiding_assignement_conf_;
}

const SbgEComMagModelsStdId &ConfigStore::getMagnetometerModel() const
{
  return mag_model_info_;
}

const SbgEComMagRejectionConf &ConfigStore::getMagnetometerRejection() const
{
  return mag_rejection_conf_;
}

const SbgEComGnssModelsStdIds &ConfigStore::getGnssModel() const
{
  return gnss_model_info_;
}

const SbgEComGnssInstallation &ConfigStore::getGnssInstallation() const
{
  return gnss_installation_;
}

const SbgEComGnssRejectionConf &ConfigStore::getGnssRejection() const
{
  return gnss_rejection_conf_;
}

const SbgEComOdoConf &ConfigStore::getOdometerConf() const
{
  return odometer_conf_;
}

const sbg::SbgVector3<float> &ConfigStore::getOdometerLeverArm() const
{
  return odometer_lever_arm_;
}

const SbgEComOdoRejectionConf &ConfigStore::getOdometerRejection() const
{
  return odometer_rejection_conf_;
}

const std::vector<ConfigStore::SbgLogOutput> &ConfigStore::getOutputModes() const
{
  return output_modes_;
}

#endif // SBG_USE_DEPRECATED_ECOM_CONFIG

//---------------------------------------------------------------------//
//- Operations                                                        -//
//---------------------------------------------------------------------//

void ConfigStore::loadFromRosNodeHandle(const rclcpp::Node& ref_node_handle)
{
  loadDriverParameters(ref_node_handle);
  loadOdomParameters(ref_node_handle);
  loadCommunicationParameters(ref_node_handle);
  loadInsParameters(ref_node_handle);
  loadMagnetometersParameters(ref_node_handle);
  loadOutputFrameParameters(ref_node_handle);
  loadRtcmParameters(ref_node_handle);
  loadNmeaParameters(ref_node_handle);
  loadAidingInputParameters(ref_node_handle);

  loadOutputTimeReference(ref_node_handle, "output.time_reference");

  ref_node_handle.get_parameter_or<bool>("output.ros_standard", ros_standard_output_, false);

#ifdef SBG_USE_DEPRECATED_ECOM_CONFIG
  loadDeprecatedInsParameters(ref_node_handle);
#endif
}
