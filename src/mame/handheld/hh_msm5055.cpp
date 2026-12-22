// license:BSD-3-Clause
// copyright-holders:MAMEdev
// thanks-to:azya

/*******************************************************************************

OKI MSM5055-based handhelds.

Currently emulated:
- Formel 1
- The Legend of Zelda (Nelsonic)

TODO:
- add LCD deflicker like hh_sm510?

*******************************************************************************/

#include "emu.h"

#include "cpu/msm5055/msm5055.h"

#include "screen_svg.h"
#include "speaker.h"

// internal artwork
#include "hh_msm5055_lcd.lh"


namespace {

class hh_msm5055_state : public driver_device
{
public:
	hh_msm5055_state(const machine_config &mconfig, device_type type, const char *tag) :
		driver_device(mconfig, type, tag),
		m_maincpu(*this, "maincpu"),
		m_out_x(*this, "%u.%u", 0U, 0U),
		m_in_ps(*this, "PS"),
		m_in_pk(*this, "PK")
	{ }

	void formel1(machine_config &config);
	void nzelda(machine_config &config);

protected:
	void segment_w(offs_t offset, u8 data);
	void msm5055_base(machine_config &config, int width, int height);

	required_device<msm5055_device> m_maincpu;
	output_finder<32, 8> m_out_x;
	required_ioport m_in_ps;
	required_ioport m_in_pk;
};

void hh_msm5055_state::segment_w(offs_t offset, u8 data)
{
	// output to x.y where x = digit and y = bit
	for (int bit = 0; bit < 8; bit++)
		m_out_x[offset][bit] = BIT(data, bit);
}

void hh_msm5055_state::msm5055_base(machine_config &config, int width, int height)
{
	MSM5055(config, m_maincpu, 32.768_kHz_XTAL);
	m_maincpu->ps_in_cb().set_ioport(m_in_ps);
	m_maincpu->pk_in_cb().set_ioport(m_in_pk);
	m_maincpu->segment_out_cb().set(FUNC(hh_msm5055_state::segment_w));
	m_maincpu->add_route(ALL_OUTPUTS, "speaker", 0.25);

	SPEAKER(config, "speaker").front_center();

	screen_svg_device &screen(SCREEN_SVG(config, "screen"));
	screen.set_refresh_hz(60);
	screen.set_size(width, height);

	config.set_default_layout(layout_hh_msm5055_lcd);
}


/*******************************************************************************

  Formel 1 (Hartung Spiele Berlin / Epoch)
  * OKI MSM5055
  * custom LCD, 1-bit sound

  Epoch released the same game as Super F1 Grand Prix.

*******************************************************************************/

static INPUT_PORTS_START( formel1 )
	PORT_START("PS")
	PORT_BIT( 0x01, IP_ACTIVE_HIGH, IPT_UNUSED )
	PORT_BIT( 0x02, IP_ACTIVE_HIGH, IPT_START ) PORT_NAME("Game")
	PORT_BIT( 0x04, IP_ACTIVE_HIGH, IPT_SELECT ) PORT_NAME("Set")
	PORT_BIT( 0x08, IP_ACTIVE_HIGH, IPT_JOYSTICK_RIGHT ) PORT_NAME("Right")

	PORT_START("PK")
	PORT_BIT( 0x01, IP_ACTIVE_HIGH, IPT_JOYSTICK_LEFT ) PORT_NAME("Left")
	PORT_BIT( 0x0e, IP_ACTIVE_HIGH, IPT_UNUSED )
INPUT_PORTS_END

void hh_msm5055_state::formel1(machine_config &config)
{
	msm5055_base(config, 1329, 1080);
	m_maincpu->set_rom_words(1024);
	m_maincpu->set_sound_freq_div(4, 8, 16);
}

ROM_START( formel1 )
	ROM_REGION( 0xe00, "maincpu", ROMREGION_ERASE00 )
	ROM_LOAD( "formel1.bin", 0x0000, 0x0800, CRC(49d63b13) SHA1(7c8f60f0caeb0f873cdeb458e9bb91eed8113231) )

	ROM_REGION( 228467, "screen", 0)
	ROM_LOAD( "formel1.svg", 0, 228467, CRC(61e738d0) SHA1(4037734f68eaa055a5ba591868802503d5f60b92) )
ROM_END


/*******************************************************************************

  The Legend of Zelda (Nelsonic Game Watch, model 8321)
  * OKI MSM5055
  * custom LCD, 1-bit sound
  * directions on PK, Mode/Set on PS

*******************************************************************************/

static INPUT_PORTS_START( nzelda )
	PORT_START("PS")
	PORT_BIT( 0x01, IP_ACTIVE_HIGH, IPT_BUTTON1 ) PORT_NAME("Mode")
	PORT_BIT( 0x02, IP_ACTIVE_HIGH, IPT_BUTTON2 ) PORT_NAME("Set")
	PORT_BIT( 0x0c, IP_ACTIVE_HIGH, IPT_UNUSED )

	PORT_START("PK")
	PORT_BIT( 0x01, IP_ACTIVE_HIGH, IPT_JOYSTICK_RIGHT ) PORT_NAME("Right")
	PORT_BIT( 0x02, IP_ACTIVE_HIGH, IPT_JOYSTICK_UP ) PORT_NAME("Up")
	PORT_BIT( 0x04, IP_ACTIVE_HIGH, IPT_JOYSTICK_LEFT ) PORT_NAME("Left")
	PORT_BIT( 0x08, IP_ACTIVE_HIGH, IPT_JOYSTICK_DOWN ) PORT_NAME("Down")
INPUT_PORTS_END

void hh_msm5055_state::nzelda(machine_config &config)
{
	static const double sound_div[16] =
	{
		0, 6, 8, 10, 6, 7, 0, 6, 0, 5.5, 0, 6.5, 0, 7.5, 0, 8.5
	};

	msm5055_base(config, 906, 1080);
	m_maincpu->set_rom_words(1792);
	m_maincpu->set_sound_freq_div_tbl(sound_div);
}

ROM_START( nzelda )
	ROM_REGION( 0xe00, "maincpu", 0 )
	ROM_LOAD( "nzelda.bin", 0x0000, 0x0e00, CRC(6208e750) SHA1(59aa8879a9e7bdaeda1571cfb23358006326d389) )

	ROM_REGION( 432256, "screen", 0)
	ROM_LOAD( "nzelda.svg", 0, 432256, CRC(98c3d10f) SHA1(29f85597d3a98d72339e22b6b21606bbf26360a7) )
ROM_END

} // anonymous namespace


/*******************************************************************************

  Game driver(s)

*******************************************************************************/

//    YEAR  NAME     PARENT  COMPAT  MACHINE  INPUT    CLASS              INIT        COMPANY,                 FULLNAME,                              FLAGS
CONS( 1990, formel1, 0,      0,      formel1, formel1, hh_msm5055_state, empty_init, "Hartung Spiele Berlin", "Formel 1",                            MACHINE_IMPERFECT_SOUND )
SYST( 1989, nzelda,  0,      0,      nzelda,  nzelda,  hh_msm5055_state, empty_init, "Nelsonic",              "The Legend of Zelda (Nelsonic)",      MACHINE_IMPERFECT_SOUND )
