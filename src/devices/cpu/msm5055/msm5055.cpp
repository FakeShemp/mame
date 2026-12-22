// license:BSD-3-Clause
// copyright-holders:MAMEdev
// thanks-to:azya

/*
    OKI MSM5055 4-bit microcontroller

    32.768 kHz crystal, 4 clocks per instruction.
    1792 x 14 program ROM stored as big-endian 16-bit words.
    96 x 4 data RAM on the datasheet; this core keeps 128 nibbles.
    1/2 duty LCD, display RAM addressed as 32 digits of 8 bits.
    The LCD format table is the last 64 ROM words.

    TODO:
    - confirm RAM size and unused page behaviour on hardware
    - lamp output
*/

#include "emu.h"
#include "msm5055.h"
#include "msm5055d.h"

#define LOG_UNHANDLED_OPS (1U << 1)
#define VERBOSE (LOG_UNHANDLED_OPS)
#include "logmacro.h"

DEFINE_DEVICE_TYPE(MSM5055, msm5055_device, "msm5055", "OKI MSM5055")

msm5055_device::msm5055_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock)
	: cpu_device(mconfig, MSM5055, tag, owner, clock)
	, device_sound_interface(mconfig, *this)
	, m_program_config("program", ENDIANNESS_BIG, 8, 12, 0, address_map_constructor(FUNC(msm5055_device::program_map), this))
	, m_ps_in(*this, 0)
	, m_pk_in(*this, 0)
	, m_pm_out(*this)
	, m_segment_out(*this)
	, m_stream(nullptr)
	, m_rom_words(1792)
{
	std::fill(std::begin(m_sound_div), std::end(m_sound_div), 0.0);
	m_sound_div[1] = 4;
	m_sound_div[2] = 8;
	m_sound_div[3] = 16;
}

void msm5055_device::set_sound_freq_div(u8 div1, u8 div2, u8 div3)
{
	m_sound_div[1] = div1;
	m_sound_div[2] = div2;
	m_sound_div[3] = div3;
}

void msm5055_device::set_sound_freq_div_tbl(const double *div)
{
	std::copy_n(div, 16, m_sound_div);
}

std::unique_ptr<util::disasm_interface> msm5055_device::create_disassembler()
{
	return std::make_unique<msm5055_disassembler>();
}

device_memory_interface::space_config_vector msm5055_device::memory_space_config() const
{
	return space_config_vector{
		std::make_pair(AS_PROGRAM, &m_program_config)
	};
}

void msm5055_device::program_map(address_map &map)
{
	map(0x000, 0xdff).rom();
}

void msm5055_device::device_start()
{
	space(AS_PROGRAM).specific(m_program);
	set_icountptr(m_icount);

	state_add(STATE_GENPC, "GENPC", m_pc).noshow();
	state_add(STATE_GENPCBASE, "CURPC", m_pc).noshow();
	state_add(0, "PC", m_pc);
	state_add(1, "ACC", m_acc);
	state_add(2, "CF", m_cf);
	state_add(3, "ZF", m_zf);
	state_add(4, "PAGE", m_page);
	state_add(5, "AREG", m_areg);
	state_add(6, "HALT", m_halt);
	for (int i = 0; i < 16; i++)
		state_add(0x10 + i, string_format("GRAM%X", i).c_str(), m_gram[i]);

	save_item(NAME(m_pc));
	save_item(NAME(m_acc));
	save_item(NAME(m_cf));
	save_item(NAME(m_zf));
	save_item(NAME(m_halt));
	save_item(NAME(m_tc));
	save_item(NAME(m_int16));
	save_item(NAME(m_int32));
	save_item(NAME(m_int));
	save_item(NAME(m_pm));
	save_item(NAME(m_ps));
	save_item(NAME(m_pk));
	save_item(NAME(m_ps_prev));
	save_item(NAME(m_pk_prev));
	save_item(NAME(m_fmt));
	save_item(NAME(m_page));
	save_item(NAME(m_areg));
	save_item(NAME(m_ram));
	save_item(NAME(m_gram));
	save_item(NAME(m_timer_div16));
	save_item(NAME(m_timer_div32));
	save_item(NAME(m_freg));
	save_item(NAME(m_freg4));
	save_item(NAME(m_mreg));
	save_item(NAME(m_melody_div1));
	save_item(NAME(m_melody_div2));
	save_item(NAME(m_sound_state));
	save_item(NAME(m_sound_on));
	save_item(NAME(m_sound_freq));
	save_item(NAME(m_sound_period));
	save_item(NAME(m_sound_pos));
	save_item(NAME(m_sound_level));

	m_stream = stream_alloc(0, 1, clock());

	m_pc = 0;
	m_acc = 0;
	m_cf = 0;
	m_zf = 0;
	m_halt = 0;
	m_tc = 0;
	m_int16 = 0;
	m_int32 = 0;
	m_int = 0;
	m_pm = 0;
	m_ps = 0;
	m_pk = 0;
	m_ps_prev = 0;
	m_pk_prev = 0;
	m_fmt = 0;
	m_page = 0;
	m_areg = 0x0f;
	std::fill(std::begin(m_ram), std::end(m_ram), 0);
	std::fill(std::begin(m_gram), std::end(m_gram), 0);
	m_timer_div16 = 0;
	m_timer_div32 = 0;
	m_freg = 0;
	m_freg4 = 2;
	m_mreg = 0;
	m_melody_div1 = 0;
	m_melody_div2 = 0;
	m_sound_state = 0;
	m_sound_on = 0;
	m_sound_freq = 0;
	m_sound_period = 1;
	m_sound_pos = 0;
	m_sound_level = 0;
}

void msm5055_device::device_reset()
{
	m_pc = 0;
	m_acc = 0;
	m_cf = 0;
	m_zf = 0;
	m_halt = 0;
	m_tc = 0;
	m_int16 = 0;
	m_int32 = 0;
	m_int = 0;
	m_pm = 0;
	m_ps = 0;
	m_pk = 0;
	m_ps_prev = 0;
	m_pk_prev = 0;
	m_fmt = 0;
	m_page = 0;
	m_areg = 0x0f;
	std::fill(std::begin(m_ram), std::end(m_ram), 0);
	std::fill(std::begin(m_gram), std::end(m_gram), 0);
	m_timer_div16 = 0;
	m_timer_div32 = 0;
	m_freg = 0;
	m_freg4 = 2;
	m_mreg = 0;
	m_melody_div1 = 0;
	m_melody_div2 = 0;
	m_sound_state = 0;
	m_sound_on = 0;
	m_sound_freq = 0;
	m_sound_period = 1;
	m_sound_pos = 0;
	m_sound_level = 0;
	update_lcd();
}

void msm5055_device::sound_stream_update(sound_stream &stream)
{
	if (!m_sound_on || m_sound_period == 0)
	{
		stream.fill(0, 0);
		return;
	}

	for (int i = 0; i < stream.samples(); i++)
	{
		if (m_sound_pos >= m_sound_period)
		{
			m_sound_pos -= m_sound_period;
			m_sound_level = !m_sound_level;
		}
		stream.put(0, i, m_sound_level ? 1.0 : -1.0);
		m_sound_pos++;
	}
}

u16 msm5055_device::wrap_pc(u32 pc) const
{
	const u32 limit = u32(m_rom_words) << 1;
	return u16((pc % limit) & ~1);
}

u16 msm5055_device::fetch()
{
	const u16 op = (u16(m_program.read_byte(m_pc)) << 8) | m_program.read_byte(m_pc + 1);
	m_pc = wrap_pc(m_pc + 2);
	return op & 0x3fff;
}

u8 msm5055_device::get_ap(u16 op) const
{
	const u8 a = op & 0x0f;
	return (m_page << 4) | ((a == 0x0f) ? m_areg : a);
}

u8 msm5055_device::get_ax(u16 op) const
{
	const u8 a = op & 0x0f;
	return (op & 0x70) | ((a == 0x0f) ? m_areg : a);
}

void msm5055_device::set_acc(u8 data)
{
	m_acc = data & 0x0f;
}

void msm5055_device::set_z_from_acc()
{
	m_zf = (m_acc == 0) ? 1 : 0;
}

void msm5055_device::update_lcd()
{
	const bool all_on = (m_gram[15] & 1) || (m_gram[31] & 1);
	for (int digit = 0; digit < 32; digit++)
		m_segment_out(digit, all_on ? 0xff : m_gram[digit]);
}

void msm5055_device::poll_inputs()
{
	m_ps = m_ps_in() & 0x0f;
	m_pk = m_pk_in() & 0x0f;

	if ((m_ps & ~m_ps_prev) || (m_pk & ~m_pk_prev))
		m_halt = 0;

	m_ps_prev = m_ps;
	m_pk_prev = m_pk;
}

void msm5055_device::tick_timers()
{
	if (m_int16)
	{
		m_timer_div16 -= 4;
		if (m_timer_div16 <= 0)
		{
			m_timer_div16 += 2048;
			m_tc = (m_tc + 1) & 0x0f;
			if (m_tc == 0)
				m_int |= 0x08;
			m_halt = 0;
		}
	}

	if (m_int32)
	{
		m_timer_div32 -= 4;
		if (m_timer_div32 <= 0)
		{
			m_timer_div32 += 1024;
			m_tc = (m_tc + 1) & 0x0f;
			if (m_tc == 0)
				m_int |= 0x08;
			m_halt = 0;
		}
	}
}

void msm5055_device::tick_sound(int clocks)
{
	if (m_freg)
	{
		m_melody_div2 -= clocks;
		if (m_melody_div2 <= 0)
		{
			m_melody_div2 += clock() / 16;
			m_sound_state ^= 0x02;
			m_melody_div1 -= m_melody_div2;
			if (m_melody_div1 <= 0)
			{
				m_melody_div1 += clock() / 2;
				m_sound_state ^= 0x01;
			}

			const double div = (m_freg < 16) ? m_sound_div[m_freg] : 0.0;
			u8 next_on = 0;
			u32 next_freq = 0;
			if (m_mreg == 0 && (m_sound_state & 0x02) == 0)
			{
				m_freg = 0;
			}
			else if (((m_sound_state & m_mreg) == m_mreg) && div)
			{
				next_on = 1;
				next_freq = u32(clock() / div + 0.5);
			}

			if (next_on != m_sound_on || next_freq != m_sound_freq)
			{
				m_stream->update();
				m_sound_on = next_on;
				m_sound_freq = next_freq;
				m_sound_period = next_freq ? std::max<u32>(1, clock() / (next_freq * 2)) : 1;
			}
		}
	}
	else if (m_sound_on)
	{
		m_stream->update();
		m_sound_state = 0;
		m_melody_div1 = 0;
		m_melody_div2 = 0;
		m_sound_on = 0;
		m_sound_freq = 0;
	}
}

void msm5055_device::execute(u16 op)
{
	const u8 a0 = op & 0x0f;
	const u8 imm = (op >> 4) & 0x0f;
	const u16 group = op >> 4;

	auto ram_alu = [this](u8 addr, u8 result, u8 cf)
	{
		ram_w(addr, result);
		set_acc(result);
		m_cf = cf;
		set_z_from_acc();
	};

	// 00 000P .... AAAA  register ops on page 0 / AP
	if ((op & 0x3c00) == 0x0000 && (group & 0x0f0) <= 0x030)
	{
		const bool ap = BIT(op, 8);
		const u8 addr = ap ? get_ap(op) : a0;
		const u8 fn = (op >> 4) & 0x0f;

		switch (op & 0x3ef0)
		{
		case 0x0000:
			if (op == 0x0000)
				return;
			break;
		case 0x0020: // ROR
		{
			const u8 cfb = ram_r(addr) & 1;
			ram_alu(addr, (m_cf << 3) | (ram_r(addr) >> 1), cfb);
			return;
		}
		case 0x0030: // ASR
		{
			const u8 cfb = ram_r(addr) & 1;
			ram_alu(addr, ram_r(addr) >> 1, cfb);
			return;
		}
		case 0x0040: // ADD ACC
		{
			const u8 res = ram_r(addr) + m_acc;
			ram_alu(addr, res, res > 15);
			return;
		}
		case 0x0050: // ADC ACC decimal
		{
			const u8 res = ram_r(addr) + m_acc + m_cf;
			ram_alu(addr, res % 10, res >= 10);
			return;
		}
		case 0x0060: // BIS ACC
			ram_w(addr, ram_r(addr) | m_acc);
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		case 0x0070: // XOR ACC
			ram_w(addr, ram_r(addr) ^ m_acc);
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		case 0x0090:
			if (!ap && a0 == 0)
			{
				m_cf = 0;
				return;
			}
			break;
		case 0x00a0:
			if (!ap && a0 == 0)
			{
				m_zf = 0;
				return;
			}
			break;
		case 0x00b0:
			if (!ap && a0 == 0)
			{
				m_cf = m_zf = 0;
				return;
			}
			break;
		case 0x00d0: // JMP @
			m_pc = wrap_pc(m_pc + (ram_r(addr) << 1));
			return;
		case 0x00e0: // BIT ACC
			m_zf = ((~ram_r(addr) & m_acc) != 0) ? 1 : 0;
			return;
		case 0x0230: // ASL
		{
			const u8 cfb = ram_r(addr) > 7;
			ram_alu(addr, ram_r(addr) << 1, cfb);
			return;
		}
		case 0x0240: // SUB ACC
		{
			const u8 ram = ram_r(addr);
			ram_alu(addr, ram - m_acc, ram < m_acc);
			return;
		}
		case 0x0250: // SBC ACC decimal
		{
			int res = int(ram_r(addr)) - int(m_acc) - int(m_cf);
			const u8 cfb = res < 0;
			int digit = res % 10;
			if (digit < 0)
				digit += 10;
			ram_alu(addr, digit, cfb);
			return;
		}
		case 0x0260: // BIC ACC
			ram_w(addr, ram_r(addr) & (~m_acc & 0x0f));
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		case 0x0290:
			if (!ap && a0 == 0)
			{
				m_cf = 1;
				return;
			}
			break;
		case 0x02a0:
			if (!ap && a0 == 0)
			{
				m_zf = 1;
				return;
			}
			break;
		case 0x02b0:
			if (!ap && a0 == 0)
			{
				m_cf = m_zf = 1;
				return;
			}
			break;
		case 0x02d0: // JMPIO @
			m_pc = wrap_pc(m_pc + ((ram_r(addr) & 0x07) << 1));
			return;
		case 0x02e0: // CMP ACC
			m_zf = (ram_r(addr) == m_acc) ? 1 : 0;
			return;
		default:
			break;
		}

		(void)fn;
	}

	switch (op & 0x3ff0)
	{
	case 0x0400:
		if (a0 == 0)
		{
			m_halt = 1;
			return;
		}
		break;
	case 0x0410: // LAMP / BACKUP
		return;
	case 0x0420:
		m_pm = a0;
		m_pm_out(m_pm);
		return;
	case 0x0430:
		m_fmt = a0;
		return;
	case 0x0440:
		m_int16 = BIT(op, 1);
		return;
	case 0x0450:
		m_page = a0;
		return;
	case 0x0460:
		m_areg = a0;
		return;
	case 0x0480:
		if (a0 == 0x08)
		{
			m_tc = 0;
			return;
		}
		break;
	case 0x04b0:
		m_int32 = BIT(op, 3);
		return;
	case 0x04c0: // BUZZER
		m_stream->update();
		m_freg = a0 & 0x03;
		m_mreg = a0 >> 2;
		if (m_freg == 2)
			m_freg = m_freg4 & 0x0f;
		if (!m_freg)
		{
			m_sound_on = 0;
			m_sound_freq = 0;
		}
		return;
	case 0x04d0:
		m_freg4 = a0;
		return;
	case 0x0490: // RATE A0? handled below with AP variants
	default:
		break;
	}

	// branches: 00 0110 ....
	if ((op & 0x3f00) == 0x0600)
	{
		const u8 cond = (op >> 5) & 0x07;
		bool take = false;
		switch (cond)
		{
		case 0: take = m_cf; break;                 // BCS
		case 2: take = m_zf; break;                 // BZE
		case 3: take = m_zf | m_cf; break;          // BLE
		case 4: take = !m_cf; break;                // BCC
		case 6: take = !m_zf; break;                // BNZ
		case 7: take = !(m_zf | m_cf); break;       // BGT
		default: break;
		}
		if (take)
			m_pc = wrap_pc(m_pc + ((op & 0x1f) << 1));
		if (cond == 0 || cond == 2 || cond == 3 || cond == 4 || cond == 6 || cond == 7)
			return;
	}

	// DSP / DSPH: 00 10HD DDDD AAAA
	if ((op & 0x3c00) == 0x0800)
	{
		const bool ap = BIT(op, 8);
		const u8 addr = ap ? get_ap(op) : a0;
		const u8 digit = (BIT(op, 9) << 4) | ((op >> 4) & 0x0f);
		m_gram[digit] = (ram_r(addr) << 4) | m_acc;
		update_lcd();
		return;
	}

	// DSPF / DSPFH: 00 11HP DDDD AAAA
	if ((op & 0x3c00) == 0x0c00)
	{
		const bool ap = BIT(op, 8);
		const u8 addr = ap ? get_ap(op) : a0;
		const u8 digit = (BIT(op, 9) << 4) | ((op >> 4) & 0x0f);
		const u16 table = m_rom_words - 64;
		const u16 offset = table + (((m_fmt & 0x06) << 3) | ram_r(addr));
		u16 word = (u16(m_program.read_byte(offset << 1)) << 8) | m_program.read_byte((offset << 1) + 1);
		if (m_fmt & 1)
			word >>= 7;
		m_gram[digit] = (word << 1) & 0xfe;
		update_lcd();
		return;
	}

	// immediate digit ops: 01 ....
	if ((op & 0x3000) == 0x1000)
	{
		const bool ap = BIT(op, 8);
		const u8 addr = ap ? get_ap(op) : a0;
		const u8 d = imm;
		const u8 ram = ram_r(addr);

		switch ((op >> 9) & 0x07)
		{
		case 0: // BIS
			ram_w(addr, ram | d);
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		case 1: // BIC
			ram_w(addr, ram & (~d & 0x0f));
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		case 2: // BIT
			m_zf = ((~ram & d) != 0) ? 1 : 0;
			return;
		case 3: // CMP
			m_zf = (ram == d) ? 1 : 0;
			return;
		case 4: // ADD
		{
			const u8 res = (ram + d) & 0x0f;
			ram_alu(addr, res, res < d);
			return;
		}
		case 5: // SUB
			ram_alu(addr, ram - d, ram < d);
			return;
		case 6: // MOV
			ram_w(addr, d);
			set_acc(d);
			set_z_from_acc();
			return;
		case 7: // XOR
			ram_w(addr, ram ^ d);
			set_acc(ram_r(addr));
			set_z_from_acc();
			return;
		}
	}

	// JMP adrs
	if ((op & 0x3000) == 0x2000)
	{
		m_pc = wrap_pc((op & 0x7ff) << 1);
		return;
	}

	// ADJUST
	if ((op & 0x3e00) == 0x3000)
	{
		const bool ap = BIT(op, 8);
		const u8 addr = ap ? get_ap(op) : a0;
		const u8 value = ram_r(addr);
		const u8 mod = ((~imm) & 0x0f) + 1;
		ram_alu(addr, value % mod, value >= mod);
		return;
	}

	auto load_port = [this](u8 addr, u8 value)
	{
		ram_w(addr, value);
		set_acc(value);
		set_z_from_acc();
	};

	switch (op & 0x3ff0)
	{
	case 0x3410: load_port(a0, m_ps); return;          // SWITCH A0
	case 0x3420: load_port(a0, m_pk); return;          // KSWITCH A0
	case 0x3440:                                       // INTMODE A0
		load_port(a0, m_int);
		m_int = 0;
		return;
	case 0x3490: load_port(a0, m_tc); return;          // RATE A0
	case 0x3510: load_port(get_ap(op), m_ps); return;  // SWITCH AP
	case 0x3520: load_port(get_ap(op), m_pk); return;  // KSWITCH AP
	case 0x3540:                                       // INTMODE AP
		load_port(get_ap(op), m_int);
		m_int = 0;
		return;
	case 0x3590: load_port(get_ap(op), m_tc); return;  // RATE AP
	case 0x3620: m_pm = ram_r(a0); m_pm_out(m_pm); return;
	case 0x3630: m_fmt = ram_r(a0); return;
	case 0x3650: m_page = ram_r(a0); return;
	case 0x3660: m_areg = ram_r(a0); return;
	case 0x3720: m_pm = ram_r(get_ap(op)); m_pm_out(m_pm); return;
	case 0x3730: m_fmt = ram_r(get_ap(op)); return;
	case 0x3760: m_areg = ram_r(get_ap(op)); return;
	case 0x3900: // CHG AP
	{
		const u8 addr = get_ap(op);
		const u8 tmp = m_acc;
		set_acc(ram_r(addr));
		ram_w(addr, tmp);
		return;
	}
	case 0x3d00: ram_w(get_ap(op), m_acc); return;      // MOV ACC, AP
	case 0x3f00:                                       // MOV AP, ACC
		set_acc(ram_r(get_ap(op)));
		set_z_from_acc();
		return;
	default:
		break;
	}

	if ((op & 0x3f80) == 0x3800) // CHG AX
	{
		const u8 addr = get_ax(op);
		const u8 tmp = m_acc;
		set_acc(ram_r(addr));
		ram_w(addr, tmp);
		return;
	}
	if ((op & 0x3f80) == 0x3c00) // MOV ACC, AX
	{
		ram_w(get_ax(op), m_acc);
		return;
	}
	if ((op & 0x3f80) == 0x3e00) // MOV AX, ACC
	{
		set_acc(ram_r(get_ax(op)));
		set_z_from_acc();
		return;
	}

	LOGMASKED(LOG_UNHANDLED_OPS, "%03X: unhandled opcode %04X\n", wrap_pc(u32(m_pc) + (u32(m_rom_words) << 1) - 2), op);
}

void msm5055_device::execute_run()
{
	while (m_icount > 0)
	{
		poll_inputs();

		if (!m_halt)
		{
			debugger_instruction_hook(m_pc);
			execute(fetch());
		}

		tick_timers();
		tick_sound(4);
		m_icount--;
	}
}
