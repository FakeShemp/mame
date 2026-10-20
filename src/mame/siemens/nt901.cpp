// license:BSD-3-Clause
// copyright-holders:FakeShemp
/*****************************************************************************************

Skeleton driver for Siemens NT901 NMT-900 car phone transceiver.

The handset / control unit with the LCD and keypad is not present; only the
transceiver box was dumped.

Main PCB (SIEMENS W24859-A1009-A40-01):
 - OKI MSM80C154 (V24851-Z2010-A1) - CMOS 8052-family MCU, ROMless
 - OKI custom (V24851-Z2006-A4-01) - 28-pin DIP, function unknown
 - ST M27C512 labelled P24859-A1009-A130-3 - 64 KB program EPROM (fw 1.5, 10.FEB.94)
 - SEEQ PE28C64-250 - 8 KB parallel EEPROM
 - National NMC9346EN - 93C46 serial EEPROM
 - NEC D4464G-12L - 8 KB SRAM
 - NEC D71055G - 8255-compatible PPI
 - 2x NEC uPD9513AD - system timing controllers
 - Philips PCF8591T - I2C ADC/DAC
 - National MF6CM-50 - switched-capacitor filter
 - CPU crystal frequency unknown (marking unreadable in photos)

RF section (same chassis):
 - Murata GIGAFIL DFY2R902CR947BSS duplex filter (NMT-900 RX/TX)
 - Mitsubishi M57776 RF power amplifier
 - Motorola MC145158 PLL frequency synthesizers
 - Toyocom 64.2 MHz / NDK 10.7 MHz references

Firmware strings identify NMT 900 with a country selector for Danmark, Sverige,
Norge, Suomi/Finland, Schweiz and Nederland.

Tentative external data map (from ROM disassembly):
 - 0x8000-0x8001  OKI V24851-Z2006 custom?
 - 0xA000-0xA003  D71055 / 8255 PPI
 - 0xC000-0xDFFF  D4464 SRAM (cleared at reset)
 - 0xE000-0xFFFF  PE28C64 parallel EEPROM

*****************************************************************************************/

#include "emu.h"

#include "cpu/mcs51/i80c52.h"
#include "machine/eeprompar.h"
#include "machine/i8255.h"


namespace {

class nt901_state : public driver_device
{
public:
	nt901_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_ppi(*this, "ppi"),
		m_eeprom(*this, "eeprom")
	{ }

	void nt901(machine_config &config) ATTR_COLD;

private:
	required_device<i80c32_device> m_maincpu;
	required_device<i8255_device> m_ppi;
	required_device<eeprom_parallel_28xx_device> m_eeprom;

	void program_map(address_map &map) ATTR_COLD;
	void data_map(address_map &map) ATTR_COLD;
};


void nt901_state::program_map(address_map &map)
{
	map(0x0000, 0xffff).rom().region("maincpu", 0);
}

void nt901_state::data_map(address_map &map)
{
	map(0x8000, 0x8003).noprw(); // TODO: OKI V24851-Z2006 custom?
	map(0xa000, 0xa003).rw(m_ppi, FUNC(i8255_device::read), FUNC(i8255_device::write));
	map(0xc000, 0xdfff).ram();
	map(0xe000, 0xffff).rw(m_eeprom, FUNC(eeprom_parallel_28xx_device::read), FUNC(eeprom_parallel_28xx_device::write));
}


static INPUT_PORTS_START(nt901)
INPUT_PORTS_END


void nt901_state::nt901(machine_config &config)
{
	I80C32(config, m_maincpu, 12'000'000); // OKI MSM80C154; clock unknown (crystal marking unreadable)
	m_maincpu->set_addrmap(AS_PROGRAM, &nt901_state::program_map);
	m_maincpu->set_addrmap(AS_DATA, &nt901_state::data_map);

	I8255(config, m_ppi); // NEC D71055G

	EEPROM_2864(config, m_eeprom); // SEEQ PE28C64-250
}


ROM_START(nt901)
	ROM_REGION(0x10000, "maincpu", 0)
	ROM_LOAD("p24859-a1009-a130-3", 0x00000, 0x10000, CRC(de94fabb) SHA1(0a12a7412375aba718ca5cc21de7e810a52ae4ce))
ROM_END

} // anonymous namespace


//    YEAR  NAME   PARENT  COMPAT  MACHINE  INPUT  CLASS        INIT        COMPANY    FULLNAME                       FLAGS
SYST( 1994, nt901, 0,      0,      nt901,   nt901, nt901_state, empty_init, "Siemens", "NT901 (NMT-900 car phone)", MACHINE_NO_SOUND | MACHINE_NOT_WORKING )
