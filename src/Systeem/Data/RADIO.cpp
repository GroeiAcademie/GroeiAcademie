#include "Data.h"

#if ((DATA_LAYER_CONFIG) & DATA_TYPE_RADIO_SPI)
// Fabrikant: https://www.nordicsemi.com/Products/nRF24-series
// Official API: https://nrf24.github.io/RF24/

static_assert(sizeof(DATA_LAYER_RADIO_SPI_1_ADRES) == 6, "DATA_LAYER_RADIO_SPI_1_ADRES moet precies 5 tekens zijn.");

DataRADIOviaSPI::~DataRADIOviaSPI() {
  struct Data* data = static_cast<struct Data*>(parent);   // de ouder (Data) van deze chip
  if (data == nullptr) return;
  for (uint8_t teller = 0; teller < DATA_LAYER_RADIO_SPI_AANTAL; teller++) {
    if (data->RADIOviaSPI[teller] == this) data->RADIOviaSPI[teller] = nullptr;
  }
}

bool DataRADIOviaSPI::Activeren() {
  if (np_CE == HardwareResourcePin::NONE) return false;
  // begin() en isChipConnected() lezen registers terug: zonder module geen geldige antwoorden.
  const bool gelukt = RF24::begin() && RF24::isChipConnected();
  if (gelukt) {
    RF24::setChannel(DATA_LAYER_RADIO_SPI_1_RF_CHANNEL);
    RF24::setPayloadSize(15);   // één GB-record van 15 bytes per pakket
    RF24::setAutoAck(false);
    RF24::openWritingPipe(reinterpret_cast<const uint8_t*>(DATA_LAYER_RADIO_SPI_1_ADRES));
    RF24::stopListening();
  }
  return FoutDiagnoseSPI(gelukt, gelukt ? 0 : 1, gelukt);
}

bool DataRADIOviaSPI::ReceiveStart() {
  if (!actief) return false;
  RF24::openReadingPipe(1, reinterpret_cast<const uint8_t*>(DATA_LAYER_RADIO_SPI_1_ADRES));
  RF24::startListening();
  receiveActief = true;
  return true;
}

bool DataRADIOviaSPI::Receive(uint8_t (&record)[15]) {
  if (!actief || !RF24::available()) return false;
  RF24::read(record, sizeof(record));
  return true;
}

bool DataRADIOviaSPI::ReceiveStop() {
  receiveActief = false;
  if (!actief) return false;
  RF24::stopListening();
  RF24::openWritingPipe(reinterpret_cast<const uint8_t*>(DATA_LAYER_RADIO_SPI_1_ADRES));
  return true;
}

#endif
