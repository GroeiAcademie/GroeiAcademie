#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include "../GedeeldeBus/GedeeldeBus.h"

// ============================================================================
// BLUETOOTH UART: Bluetoothmodule HC-05 op GA_SENSOR_SERIAL. Elk record dat naar Data gaat, wordt ook draadloos verstuurd.
// De HC-05 geeft geen antwoord op de seriële poort: Activeren() start de poort, maar kan de module zelf niet controleren.
// ============================================================================
#if ((DATA_LAYER_CONFIG) & DATA_TYPE_BLUETOOTH_UART)

struct DataBLUETOOTHviaUART : GedeeldeBusNode {
  Stream* poort;
  uint8_t exclusief_[2];
  DataBLUETOOTHviaUART(GedeeldeBusNode* parent, HardwareResourcePin np_TX, HardwareResourcePin np_RX, HardwareResourceToegang Extender = HardwareResourceToegang::GEDEELD);

  ~DataBLUETOOTHviaUART() override;   // wist de eigen plaats in de lijst van Data

  bool Activeren() override;

  bool ReceiveStart();                  // oude bytes weggooien en op "GB" wachten
  bool Receive(uint8_t (&record)[15]);  // true = een ontvangen record staat in record
  bool ReceiveStop();                   // een onvolledig record weggooien

  uint8_t receiveBuffer[15] = {};       // het record dat nog binnenkomt
  uint8_t receiveCount = 0;             // aantal bytes in receiveBuffer
  bool receiveActief = false;           // true tussen ReceiveStart() en ReceiveStop()
};

#endif

#endif // BLUETOOTH_H
