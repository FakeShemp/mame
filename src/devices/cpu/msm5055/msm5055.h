// license:BSD-3-Clause
// copyright-holders:MAMEdev
// thanks-to:azya

#ifndef MAME_CPU_MSM5055_MSM5055_H
#define MAME_CPU_MSM5055_MSM5055_H

#pragma once

class msm5055_device : public cpu_device, public device_sound_interface
{
public:
	msm5055_device(const machine_config &mconfig, const char *tag, device_t *owner, u32 clock);

	auto ps_in_cb() { return m_ps_in.bind(); }
	auto pk_in_cb() { return m_pk_in.bind(); }
	auto pm_out_cb() { return m_pm_out.bind(); }

	// LCD output: digit in offset, 8 segment bits in data
	auto segment_out_cb() { return m_segment_out.bind(); }

	// program ROM size in 14-bit words; format table is the last 64 words
	void set_rom_words(u16 words) { m_rom_words = words; }

	// buzzer frequency dividers for FREG = 1, 2, 3
	void set_sound_freq_div(u8 div1, u8 div2, u8 div3);

	// 16-entry divider table indexed by FREG / FREG4
	void set_sound_freq_div_tbl(const double *div);

protected:
	virtual void device_start() override ATTR_COLD;
	virtual void device_reset() override ATTR_COLD;

	virtual void execute_run() override;
	virtual u32 execute_min_cycles() const noexcept override { return 1; }
	virtual u32 execute_max_cycles() const noexcept override { return 1; }
	virtual u64 execute_clocks_to_cycles(u64 clocks) const noexcept override { return (clocks + 3) / 4; }
	virtual u64 execute_cycles_to_clocks(u64 cycles) const noexcept override { return cycles * 4; }

	virtual std::unique_ptr<util::disasm_interface> create_disassembler() override;

	virtual space_config_vector memory_space_config() const override;

	virtual void sound_stream_update(sound_stream &stream) override;

	void program_map(address_map &map) ATTR_COLD;

private:
	u16 fetch();
	void execute(u16 op);
	void tick_timers();
	void tick_sound(int clocks);
	void update_lcd();
	void poll_inputs();

	u8 ram_r(u8 addr) const { return m_ram[addr & 0x7f] & 0x0f; }
	void ram_w(u8 addr, u8 data) { m_ram[addr & 0x7f] = data & 0x0f; }

	u8 get_ap(u16 op) const;
	u8 get_ax(u16 op) const;
	void set_acc(u8 data);
	void set_z_from_acc();
	u16 wrap_pc(u32 pc) const;

	address_space_config m_program_config;
	memory_access<12, 0, 0, ENDIANNESS_BIG>::specific m_program;

	devcb_read8 m_ps_in;
	devcb_read8 m_pk_in;
	devcb_write8 m_pm_out;
	devcb_write8 m_segment_out;

	sound_stream *m_stream;

	s32 m_icount;
	u16 m_pc;
	u8 m_acc;
	u8 m_cf;
	u8 m_zf;
	u8 m_halt;
	u8 m_tc;
	u8 m_int16;
	u8 m_int32;
	u8 m_int;
	u8 m_pm;
	u8 m_ps;
	u8 m_pk;
	u8 m_ps_prev;
	u8 m_pk_prev;
	u8 m_fmt;
	u8 m_page;
	u8 m_areg;
	u8 m_ram[128];
	u8 m_gram[32];

	s32 m_timer_div16;
	s32 m_timer_div32;

	u16 m_rom_words;
	double m_sound_div[16];
	u8 m_freg;
	u8 m_freg4;
	u8 m_mreg;
	s32 m_melody_div1;
	s32 m_melody_div2;
	u8 m_sound_state;
	u8 m_sound_on;
	u32 m_sound_freq;
	u32 m_sound_period;
	u32 m_sound_pos;
	s32 m_sound_level;
};

DECLARE_DEVICE_TYPE(MSM5055, msm5055_device)

#endif // MAME_CPU_MSM5055_MSM5055_H
