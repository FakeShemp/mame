// license:BSD-3-Clause
// copyright-holders:MAMEdev
// thanks-to:azya

#ifndef MAME_CPU_MSM5055_MSM5055D_H
#define MAME_CPU_MSM5055_MSM5055D_H

#pragma once

class msm5055_disassembler : public util::disasm_interface
{
public:
	msm5055_disassembler() = default;

protected:
	virtual u32 opcode_alignment() const override { return 2; }
	virtual offs_t disassemble(std::ostream &stream, offs_t pc, const data_buffer &opcodes, const data_buffer &params) override;
};

#endif // MAME_CPU_MSM5055_MSM5055D_H
