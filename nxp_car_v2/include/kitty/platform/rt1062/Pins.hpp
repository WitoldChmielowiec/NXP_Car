#pragma once

namespace kitty::rt1062::pins {

// ============================================================================
// MIMXRT1062DVJ6B (196-pin MAPBGA) pin map
//
// Only the OLED pins are confirmed (from the new PCB design):
//   OLED on LPI2C1 @ 400 kHz
//   SCL = GPIO_AD_B1_00   (LPI2C1_SCL, ALT mode 0)
//   SDA = GPIO_AD_B1_01   (LPI2C1_SDA, ALT mode 0)
//
// Everything else is a placeholder ("TBD_*") until the PCB schematic is final
// and the MCUXpresso Config Tools pin-mux file is generated. Update these
// names here; the drivers read them from Board.cpp only.
// ============================================================================

inline constexpr const char* kOledScl = "GPIO_AD_B1_00";
inline constexpr const char* kOledSda = "GPIO_AD_B1_01";

// ---- Line-scan cameras (same model as the old car): CLK + SI + ADC input ----
inline constexpr const char* kCamA_Clk    = "TBD_CAM_A_CLK";
inline constexpr const char* kCamA_Si     = "TBD_CAM_A_SI";
inline constexpr const char* kCamA_AdcCh  = "TBD_CAM_A_ADC";
inline constexpr const char* kCamB_Clk    = "TBD_CAM_B_CLK";
inline constexpr const char* kCamB_Si     = "TBD_CAM_B_SI";
inline constexpr const char* kCamB_AdcCh  = "TBD_CAM_B_ADC";

// ---- Single brushed drive motor (H-bridge) ----
inline constexpr const char* kMotorForwardPwm = "TBD_MOTOR_IN1_PWM";
inline constexpr const char* kMotorBackwardPwm = "TBD_MOTOR_IN2_PWM";
inline constexpr const char* kMotorEnablePin   = "TBD_MOTOR_EN";

// ---- Steering servo (PWM, 50 Hz) ----
inline constexpr const char* kServoPwm = "TBD_SERVO_PWM";

// ---- Menu buttons (active low, internal pull-ups) ----
inline constexpr const char* kButtonPage  = "TBD_BTN_PAGE";
inline constexpr const char* kButtonPlus  = "TBD_BTN_PLUS";
inline constexpr const char* kButtonMinus = "TBD_BTN_MINUS";
inline constexpr const char* kButtonRun   = "TBD_BTN_RUN";

// ---- Optional ultrasonic obstacle sensor (HC-SR04 class) ----
inline constexpr const char* kUltrasonicTrigger = "TBD_US_TRIG";
inline constexpr const char* kUltrasonicEcho    = "TBD_US_ECHO";

// ---- Debug / telemetry UART ----
inline constexpr const char* kUartTelemetry = "TBD_LPUART_TX/RX";

// ---- Optional status LED ----
inline constexpr const char* kStatusLed = "TBD_LED_STATUS";

} // namespace kitty::rt1062::pins
