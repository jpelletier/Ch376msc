/*
 * Comm.cpp
 *
 *  Created on: Apr 6, 2019
 *      Author: György Kovács
 */


#include "Ch376msc.h"

/////////////////Alap parancs kuldes az USB fele/////////////////
void Ch376msc::sendCommand(uint8_t b_parancs){
	switch(_interface){
		case UARTT:
			write(0x57);// UART first sync command
			write(0xAB);// UART second sync command
			write(b_parancs);
			break;
		case SPII:
			write(b_parancs);
			break;
		case PARALLELL:
			parWrite(CH376_ADR_CTL_ST, b_parancs);
			break;
		default:
			;
	}//end switch
}

//////////////////////////////////////////////////
uint8_t Ch376msc::readSerDataUSB(){
	uint32_t oldMillis = millis();
		while (!_comPort->available()){ // wait until data is arrive
			if ((millis()- oldMillis) > ANSWTIMEOUT){
				setError(CH376_ERR_TIMEOUT);
				return 0x00; // Timeout valasz
			}//end if
		}//end while
	return _comPort->read();
}

void Ch376msc::write(uint8_t data){
	switch(_interface){
		case UARTT:
			_comPort->write(data);
			break;
		case SPII: // SPI
			delayMicroseconds(2);//datasheet TSC min 1.5uSec
			SPI.transfer(data);
			break;
		case PARALLELL:
			parWrite(CH376_ADR_DATA, data);
			break;
		default:
			;
	}
}

uint8_t Ch376msc::spiReadData(){
	delayMicroseconds(2);//datasheet TSC min 1.5uSec
	return SPI.transfer(0x00);
}

void Ch376msc::print(const char str[]){
	uint8_t stringCounter = 0;
	switch(_interface){
		case UARTT:
			_comPort->print(str);
			break;
		case SPII: // SPI
			while(str[stringCounter]){ ///while not NULL
				write(str[stringCounter]);
				stringCounter++;
			}
			break;
		case PARALLELL:
			while(str[stringCounter]){ ///while not NULL
				parWrite(CH376_ADR_DATA, str[stringCounter]);
				stringCounter++;
			}
			break;
		default:
			;
	}
}

uint8_t Ch376msc::spiWaitInterrupt(){
	uint8_t answ = 0xFF;
	uint32_t oldMillis = millis();
	while(digitalRead(_intPin)){
		if ((millis()- oldMillis) > ANSWTIMEOUT){
			setError(CH376_ERR_TIMEOUT);
			return 0x00;
		}//end if
	}//end while

	answ = spiGetInterrupt();

	return answ;
}

uint8_t Ch376msc::spiGetInterrupt(){
	uint8_t _tmpReturn = 0;
	spiBeginTransfer();
	sendCommand(CMD_GET_STATUS);
	_tmpReturn = spiReadData();
	spiEndTransfer();
	return _tmpReturn;
}

void Ch376msc::spiBeginTransfer(){
	delayMicroseconds(2);
	//SPI.beginTransaction(SPISettings(_speed, MSBFIRST, SPI_MODE0));
	SPI.beginTransaction(_spiSpeed);
	digitalWrite(_spiChipSelect, LOW);
}

void Ch376msc::spiEndTransfer(){
	digitalWrite(_spiChipSelect, HIGH);
	SPI.endTransaction();
}

void Ch376msc::parSetBusDirection(uint8_t dir){
	if (dir == OUTPUT){
		// Setup bus as output
		DDRD |= 0xF0;   // set bits 7-4
		DDRC |= 0x0F;   // set bits 3-0
	} else {
		// Setup bus as input
		DDRD &= 0x0F;   // clear bits 7-4
		DDRC &= 0xF0;   // clear bits 3-0
	}
}

void Ch376msc::parBusInactive(){
	pinMode(_CsPin, OUTPUT);
	digitalWrite(_CsPin, HIGH);
	pinMode(_A0Pin, OUTPUT);
	digitalWrite(_A0Pin, HIGH);
	pinMode(_RdPin, OUTPUT);
	digitalWrite(_RdPin, HIGH);
	pinMode(_WrPin, OUTPUT);
	digitalWrite(_WrPin, HIGH);
}

uint8_t Ch376msc::parWaitInterrupt(){
	uint8_t answ = 0xFF;
	uint32_t oldMillis = millis();
	while(digitalRead(_intPin)){
		if ((millis()- oldMillis) > ANSWTIMEOUT){
			setError(CH376_ERR_TIMEOUT);
			return 0x00;
		}//end if
	}//end while

	answ = parGetInterrupt();

	return answ;
}

uint8_t Ch376msc::parGetInterrupt(){
	uint8_t _tmpReturn = 0;
	parWrite(1,CMD_GET_STATUS);
	_tmpReturn = parReadData();
	return _tmpReturn;
}

uint8_t Ch376msc::parRead(uint8_t Adr0){
	uint8_t bus_value = 0;

	// Setup bus as input
	DDRD = DDRD & 0x0F;   // clear bits 7-4
	DDRC = DDRC & 0xF0;   // clear bits 3-0

	digitalWrite(_CsPin, LOW);
	digitalWrite(_A0Pin, Adr0);
	digitalWrite(_RdPin, LOW);

	bus_value = (PINC & 0x0F) | (PIND & 0xF0);

	digitalWrite(_RdPin, HIGH);
	digitalWrite(_CsPin, HIGH);

	return bus_value;
}

uint8_t Ch376msc::parWrite(uint8_t Adr0, uint8_t value){
	// Setup bus as output
	DDRD = DDRD | 0xF0;   // set bits 7-4
	DDRC = DDRC | 0x0F;   // set bits 3-0

	PORTC = (PORTC & 0x30) | (value & 0x0F);
	PORTD = (PORTD & 0x03) | (value & 0xF0);

	digitalWrite(_CsPin, LOW);
	digitalWrite(_A0Pin, Adr0);
	digitalWrite(_WrPin, LOW);

	digitalWrite(_WrPin, HIGH);
	digitalWrite(_CsPin, HIGH);

	// Setup bus as input
	DDRD = DDRD & 0x0F;   // clear bits 7-4
	DDRC = DDRC & 0xF0;   // clear bits 3-0
}

uint8_t Ch376msc::parReadStatus(){
	return parRead(CH376_ADR_CTL_ST);
}

uint8_t Ch376msc::parReadData(){
	return parRead(CH376_ADR_DATA);
}

