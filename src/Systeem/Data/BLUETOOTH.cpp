#include "Data.h"

#if ((DATA_LAYER_CONFIG) & DATA_TYPE_BLUETOOTH_UART)

#if BOARD_VERSION == BOARD_STM32F4_NUCLEO64_F401RE
// Op de Nucleo maakt de sketch Serial1 zelf aan, zie GA_SENSOR_SERIAL in SystemConfig.h.
extern Uart Serial1;
#endif

DataBLUETOOTHviaUART::DataBLUETOOTHviaUART(GedeeldeBusNode* parent, HardwareResourcePin np_TX, HardwareResourcePin np_RX, HardwareResourceToegang Extender)
  : GedeeldeBusNode(parent, { nullptr, 0, exclusief_, 2 }, GedeeldeBusComponent::DATA_BLUETOOTH, Extender), poort(&GA_SENSOR_SERIAL) {
  exclusief_[0] = static_cast<uint8_t>(np_TX);
  exclusief_[1] = static_cast<uint8_t>(np_RX);
}

DataBLUETOOTHviaUART::~DataBLUETOOTHviaUART() {
  struct Data* data = static_cast<struct Data*>(parent);   // de ouder (Data) van deze module
  if (data == nullptr) return;
  for (uint8_t teller = 0; teller < DATA_LAYER_BLUETOOTH_UART_AANTAL; teller++) {
    if (data->BLUETOOTHviaUART[teller] == this) data->BLUETOOTHviaUART[teller] = nullptr;
  }
}

bool DataBLUETOOTHviaUART::Activeren() {
  if (exclusief_[0] == static_cast<uint8_t>(HardwareResourcePin::NONE) || exclusief_[1] == static_cast<uint8_t>(HardwareResourcePin::NONE)) return false;
#if defined(ARDUINO_ARCH_ESP32)
  GA_SENSOR_SERIAL.begin(DATA_LAYER_BLUETOOTH_UART_1_BAUDRATE, SERIAL_8N1, NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_RX), NativeArduinoPinVan(GA_SENSOR_SERIAL_PIN_TX));
#else
  GA_SENSOR_SERIAL.begin(DATA_LAYER_BLUETOOTH_UART_1_BAUDRATE);
#endif
  return true;
}

#endif
