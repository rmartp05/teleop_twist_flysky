#include <Arduino.h>
#include <micro_ros_platformio.h>
#include <IBusBM.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>

// Mensajes de ROS 2
#include <sensor_msgs/msg/joy.h>
#include <sensor_msgs/msg/battery_state.h>
#include <sensor_msgs/msg/nav_sat_fix.h> 
#include <std_msgs/msg/bool.h> 

#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// LIBRERÍA DE LA PANTALLA LCD I2C
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 20, 4);

// Pines de Hardware
#define IBUS_RX_PIN 16 
#define LED_PIN 2

IBusBM ibus_control; 

// --- ENTIDADES DE MICRO-ROS ---
rcl_publisher_t joy_publisher;
rcl_subscription_t gps_sub;  
rcl_subscription_t bat_sub;  
rcl_subscription_t bag_sub; 

sensor_msgs__msg__Joy joy_msg;
sensor_msgs__msg__NavSatFix gps_msg;
sensor_msgs__msg__BatteryState bat_msg;
std_msgs__msg__Bool bag_msg;

rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;
rcl_timer_t timer;
rclc_executor_t executor;

// --- VARIABLES DEL MANDO ---
float joy_axes[4];
// AMPLIADO A 8 HUECOS (del 0 al 7) PARA QUE QUEPA EL SWD EN EL ÍNDICE 7
int32_t joy_buttons[8]; 
char frame_id_str[] = "joy_link";

// --- VARIABLES DE TELEMETRÍA (PANTALLA) ---
double current_lat = 0.0;
double current_lon = 0.0; 
double current_alt = 0.0;
float current_bat = 0.0; 
bool bag_recording = false;

enum states { WAITING_AGENT, AGENT_AVAILABLE, AGENT_CONNECTED, AGENT_DISCONNECTED } state;

// ==========================================
// SOLUCIÓN A LA TRAMPA DE MEMORIA (BATERÍA)
// ==========================================
void allocate_battery_memory() {
  bat_msg.cell_voltage.capacity = 10;
  bat_msg.cell_voltage.data = (float*) malloc(bat_msg.cell_voltage.capacity * sizeof(float));
  bat_msg.cell_voltage.size = 0;

  bat_msg.cell_temperature.capacity = 10;
  bat_msg.cell_temperature.data = (float*) malloc(bat_msg.cell_temperature.capacity * sizeof(float));
  bat_msg.cell_temperature.size = 0;

  bat_msg.location.capacity = 50;
  bat_msg.location.data = (char*) malloc(bat_msg.location.capacity * sizeof(char));
  bat_msg.location.size = 0;

  bat_msg.serial_number.capacity = 50;
  bat_msg.serial_number.data = (char*) malloc(bat_msg.serial_number.capacity * sizeof(char));
  bat_msg.serial_number.size = 0;
}

// ==========================================
// CALLBACKS 
// ==========================================
void gps_callback(const void * msgin) {
  const sensor_msgs__msg__NavSatFix * msg = (const sensor_msgs__msg__NavSatFix *)msgin;
  current_lat = msg->latitude;
  current_lon = msg->longitude; 
  current_alt = msg->altitude;
}

void bat_callback(const void * msgin) {
  const sensor_msgs__msg__BatteryState * msg = (const sensor_msgs__msg__BatteryState *)msgin;
  current_bat = msg->voltage;
}

void bag_callback(const void * msgin) {
  const std_msgs__msg__Bool * msg = (const std_msgs__msg__Bool *)msgin;
  bag_recording = msg->data;
}

// ==========================================
// LÓGICA DE LA PANTALLA LCD
// ==========================================
void update_display() {
  char status_char = bag_recording ? 'o' : 'x';

  lcd.setCursor(0, 0);
  lcd.print("Bat: ");
  lcd.print(current_bat, 1); 
  lcd.print("V  Bag: ");
  lcd.print(status_char);
  lcd.print("    "); 

  lcd.setCursor(0, 1);
  lcd.print("Lat: ");
  lcd.print(current_lat, 4); 
  lcd.print("       "); 

  lcd.setCursor(0, 2);
  lcd.print("Lon: ");
  lcd.print(current_lon, 4); 
  lcd.print("       "); 

  lcd.setCursor(0, 3);
  lcd.print("Alt: ");
  lcd.print(current_alt, 1); 
  lcd.print(" m       "); 
}

// ==========================================
// BUCLE PRINCIPAL DEL MANDO (A 20 HZ)
// ==========================================
void timer_callback(rcl_timer_t * timer, int64_t last_call_time) {
  if (timer != NULL) {
    uint32_t time_micros = micros();
    joy_msg.header.stamp.sec = time_micros / 1000000;
    joy_msg.header.stamp.nanosec = (time_micros % 1000000) * 1000;
    
    joy_msg.header.frame_id.data = frame_id_str;
    joy_msg.header.frame_id.size = strlen(frame_id_str);
    joy_msg.header.frame_id.capacity = sizeof(frame_id_str);

    // Limpiamos TODOS los 8 botones (del 0 al 7)
    for(int i=0; i<8; i++) joy_buttons[i] = 0; 
    
    // Leemos físicamente los interruptores
    bool swa_pulsado = (ibus_control.readChannel(4) > 1500); // CH5
    bool swd_pulsado = (ibus_control.readChannel(7) > 1500); // CH8

    // Variables del "Truco"
    float multiplicador_lineal = 1.0;
    float multiplicador_angular = 1.0;

    if (swd_pulsado) {
      // MODO TURBO DESDE EL ESP32
      multiplicador_lineal = 2.5;  // 2.5 * 0.4 (límite ROS) = 1.0 m/s
      multiplicador_angular = 2.0; // 2.0 * 0.6 (límite ROS) = 1.2 rad/s
      
      // Engañamos a ROS 2 diciendo que el botón normal está pulsado
      joy_buttons[4] = 1; 
      joy_buttons[7] = 1; // Mandamos el 7 para saber que estamos en turbo
    } 
    else if (swa_pulsado) {
      // MODO NORMAL
      multiplicador_lineal = 1.0;
      multiplicador_angular = 1.0;
      joy_buttons[4] = 1; 
    }

    // --- LECTURA DE EJES APLICANDO EL MULTIPLICADOR ---
    // GIRO INVERTIDO: Canal 0 de Ibus (CH1 de emisora) 
    int val0 = ibus_control.readChannel(0);
    joy_axes[0] = (val0 < 1000) ? 0.0 : (((val0 - 1500) / 500.0) * -1.0) * multiplicador_angular; 

    // AVANZAR/RETROCEDER: Canal 1 de Ibus (CH2 de emisora)
    int val1 = ibus_control.readChannel(1);
    joy_axes[1] = (val1 < 1000) ? 0.0 : (((val1 - 1500) / 500.0)) * multiplicador_lineal;

    joy_axes[2] = 0.0;
    joy_axes[3] = 0.0;

    joy_msg.axes.data = joy_axes;
    joy_msg.axes.size = 4;
    joy_msg.axes.capacity = 4;
    joy_msg.buttons.data = joy_buttons;
    joy_msg.buttons.size = 8;      
    joy_msg.buttons.capacity = 8;  
    
    rcl_publish(&joy_publisher, &joy_msg, NULL);
    
    digitalWrite(LED_PIN, joy_buttons[4] || joy_buttons[7]); 

    static int display_counter = 0;
    display_counter++;
    if (display_counter >= 10) {
      update_display();
      display_counter = 0;
    }
  }
}

// ==========================================
// INICIALIZAR Y DESTRUIR ROS 2
// ==========================================
bool create_entities() {
  allocator = rcl_get_default_allocator();
  rcl_ret_t rc = rclc_support_init(&support, 0, NULL, &allocator);
  if (rc != RCL_RET_OK) return false;

  rc = rclc_node_init_default(&node, "flysky_node", "", &support);
  if (rc != RCL_RET_OK) return false;

  rc = rclc_publisher_init_best_effort(
    &joy_publisher, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Joy), "a200_3863/joy_teleop/joy_sky");

  rc = rclc_subscription_init_best_effort(
    &gps_sub, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, NavSatFix), "/a200_3863/sensors/gps_0/fix"); 

  rc = rclc_subscription_init_best_effort(
    &bat_sub, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, BatteryState), "/a200_3863/platform/bms/state"); 

  rc = rclc_subscription_init_best_effort(
    &bag_sub, &node, ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Bool), "/a200_3863/rosbag_status"); 

  rc = rclc_timer_init_default(&timer, &support, RCL_MS_TO_NS(50), timer_callback);
  
  rc = rclc_executor_init(&executor, &support.context, 4, &allocator);
  rc = rclc_executor_add_timer(&executor, &timer);
  rc = rclc_executor_add_subscription(&executor, &gps_sub, &gps_msg, &gps_callback, ON_NEW_DATA);
  rc = rclc_executor_add_subscription(&executor, &bat_sub, &bat_msg, &bat_callback, ON_NEW_DATA);
  rc = rclc_executor_add_subscription(&executor, &bag_sub, &bag_msg, &bag_callback, ON_NEW_DATA);

  return true;
}

void destroy_entities() {
  rmw_context_t * rmw_context = rcl_context_get_rmw_context(&support.context);
  (void) rmw_uros_set_context_entity_destroy_session_timeout(rmw_context, 0);

  rcl_publisher_fini(&joy_publisher, &node);
  rcl_subscription_fini(&gps_sub, &node);
  rcl_subscription_fini(&bat_sub, &node);
  rcl_subscription_fini(&bag_sub, &node);
  rcl_timer_fini(&timer);
  rclc_executor_fini(&executor);
  rcl_node_fini(&node);
  rclc_support_fini(&support);
}

// ==========================================
// SETUP Y LOOP
// ==========================================
void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  
  allocate_battery_memory();
  
  delay(1000);
  Wire.begin(21, 22); 
  lcd.init();         
  lcd.backlight();    
  
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando ESP32...");
  lcd.setCursor(0, 1);
  lcd.print("Pantalla: OK");
  lcd.setCursor(0, 3);
  lcd.print("Esperando a ROS 2...");

  Serial.begin(115200);
  set_microros_serial_transports(Serial);
  
  ibus_control.begin(Serial2, IBUSBM_NOTIMER, IBUS_RX_PIN, -1);
  pinMode(LED_PIN, OUTPUT);

  state = WAITING_AGENT;
}

void loop() {
  ibus_control.loop();
  
  switch (state) {
    case WAITING_AGENT:
      if (rmw_uros_ping_agent(100, 1) == RCL_RET_OK) {
        state = AGENT_AVAILABLE;
        lcd.clear();
        lcd.setCursor(0,1);
        lcd.print("  Conectado a ROS 2 ");
      }
      break;
    case AGENT_AVAILABLE:
      if (create_entities()) {
        state = AGENT_CONNECTED;
        lcd.clear(); 
      } else {
        state = WAITING_AGENT;
        destroy_entities();
      }
      break;
    case AGENT_CONNECTED:
      rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
      break;
    case AGENT_DISCONNECTED:
      destroy_entities();
      state = WAITING_AGENT;
      lcd.clear();
      lcd.setCursor(0,1);
      lcd.print(" Desconectado... ");
      break;
  }
  delay(1); 
}