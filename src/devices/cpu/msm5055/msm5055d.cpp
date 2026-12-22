// license:BSD-3-Clause
// copyright-holders:MAMEdev
// thanks-to:azya

#include "emu.h"
#include "msm5055d.h"

offs_t msm5055_disassembler::disassemble(std::ostream &stream, offs_t pc, const data_buffer &opcodes, const data_buffer &params)
{
	const u16 op = (u16(opcodes.r8(pc)) << 8) | opcodes.r8(pc + 1);
	const u8 a = op & 0x0f;
	const u8 d = (op >> 4) & 0x0f;
	const bool ap = BIT(op, 8);
	auto ram = [&](bool paged) {
		return paged ? util::string_format("P(%X)", a) : util::string_format("(%X)", a);
	};

	u32 flags = SUPPORTED;
	const offs_t len = 2;

	if ((op & 0x3c00) == 0x0000)
	{
		switch (op & 0x3ef0)
		{
		case 0x0000:
			if (op == 0x0000) { stream << "nop"; return len | flags; }
			break;
		case 0x0020: util::stream_format(stream, "ror %s", ram(ap)); return len | flags;
		case 0x0030: util::stream_format(stream, "asr %s", ram(ap)); return len | flags;
		case 0x0040: util::stream_format(stream, "add ACC, %s", ram(ap)); return len | flags;
		case 0x0050: util::stream_format(stream, "adc ACC, %s", ram(ap)); return len | flags;
		case 0x0060: util::stream_format(stream, "bis ACC, %s", ram(ap)); return len | flags;
		case 0x0070: util::stream_format(stream, "xor ACC, %s", ram(ap)); return len | flags;
		case 0x0090: if (!ap && a == 0) { stream << "clc"; return len | flags; } break;
		case 0x00a0: if (!ap && a == 0) { stream << "clz"; return len | flags; } break;
		case 0x00b0: if (!ap && a == 0) { stream << "cla"; return len | flags; } break;
		case 0x00d0: util::stream_format(stream, "jmp +%s", ram(ap)); return len | flags;
		case 0x00e0: util::stream_format(stream, "bit ACC, %s", ram(ap)); return len | flags;
		case 0x0230: util::stream_format(stream, "asl %s", ram(ap)); return len | flags;
		case 0x0240: util::stream_format(stream, "sub ACC, %s", ram(ap)); return len | flags;
		case 0x0250: util::stream_format(stream, "sbc ACC, %s", ram(ap)); return len | flags;
		case 0x0260: util::stream_format(stream, "bic ACC, %s", ram(ap)); return len | flags;
		case 0x0290: if (!ap && a == 0) { stream << "sec"; return len | flags; } break;
		case 0x02a0: if (!ap && a == 0) { stream << "sez"; return len | flags; } break;
		case 0x02b0: if (!ap && a == 0) { stream << "sea"; return len | flags; } break;
		case 0x02d0: util::stream_format(stream, "jmpio +%s", ram(ap)); return len | flags;
		case 0x02e0: util::stream_format(stream, "cmp ACC, %s", ram(ap)); return len | flags;
		default: break;
		}
	}

	switch (op & 0x3ff0)
	{
	case 0x0400: if (a == 0) { stream << "halt"; return len | flags; } break;
	case 0x0410: stream << ((op & 3) ? "lamp" : "backup"); return len | flags;
	case 0x0420: util::stream_format(stream, "matrix %X", a); return len | flags;
	case 0x0430: util::stream_format(stream, "format %X", a); return len | flags;
	case 0x0440: stream << (BIT(op, 1) ? "inten 16" : "intds 16"); return len | flags;
	case 0x0450: util::stream_format(stream, "page %X", a); return len | flags;
	case 0x0460: util::stream_format(stream, "adrs %X", a); return len | flags;
	case 0x0480: if (a == 8) { stream << "rstrate"; return len | flags; } break;
	case 0x04b0: stream << (BIT(op, 3) ? "inten 32" : "intds 32"); return len | flags;
	case 0x04c0: util::stream_format(stream, "buzzer %X", a); return len | flags;
	case 0x04d0: util::stream_format(stream, "freq %X", a); return len | flags;
	default: break;
	}

	if ((op & 0x3f00) == 0x0600)
	{
		static const char *const bname[8] = { "bcs", nullptr, "bze", "ble", "bcc", nullptr, "bnz", "bgt" };
		const u8 cond = (op >> 5) & 7;
		if (bname[cond])
		{
			util::stream_format(stream, "%s %03X", bname[cond], (pc + 2 + ((op & 0x1f) << 1)) & 0xffe);
			return len | flags | STEP_COND;
		}
	}

	if ((op & 0x3c00) == 0x0800)
	{
		const u8 digit = (BIT(op, 9) << 4) | d;
		util::stream_format(stream, "%s %X, %s", BIT(op, 9) ? "dsph" : "dsp", digit, ram(ap));
		return len | flags;
	}

	if ((op & 0x3c00) == 0x0c00)
	{
		const u8 digit = (BIT(op, 9) << 4) | d;
		util::stream_format(stream, "%s %X, %s", BIT(op, 9) ? "dspfh" : "dspf", digit, ram(ap));
		return len | flags;
	}

	if ((op & 0x3000) == 0x1000)
	{
		static const char *const iname[8] = { "bis", "bic", "bit", "cmp", "add", "sub", "mov", "xor" };
		util::stream_format(stream, "%s %X, %s", iname[(op >> 9) & 7], d, ram(ap));
		return len | flags;
	}

	if ((op & 0x3000) == 0x2000)
	{
		util::stream_format(stream, "jmp %03X", (op & 0x7ff) << 1);
		return len | flags;
	}

	if ((op & 0x3e00) == 0x3000)
	{
		util::stream_format(stream, "adjust %X, %s", d, ram(ap));
		return len | flags;
	}

	switch (op & 0x3ff0)
	{
	case 0x3410: util::stream_format(stream, "switch (%X)", a); return len | flags;
	case 0x3420: util::stream_format(stream, "kswitch (%X)", a); return len | flags;
	case 0x3440: util::stream_format(stream, "intmode (%X)", a); return len | flags;
	case 0x3490: util::stream_format(stream, "rate (%X)", a); return len | flags;
	case 0x3510: util::stream_format(stream, "switch P(%X)", a); return len | flags;
	case 0x3520: util::stream_format(stream, "kswitch P(%X)", a); return len | flags;
	case 0x3540: util::stream_format(stream, "intmode P(%X)", a); return len | flags;
	case 0x3590: util::stream_format(stream, "rate P(%X)", a); return len | flags;
	case 0x3620: util::stream_format(stream, "matrix (%X)", a); return len | flags;
	case 0x3630: util::stream_format(stream, "format (%X)", a); return len | flags;
	case 0x3650: util::stream_format(stream, "page (%X)", a); return len | flags;
	case 0x3660: util::stream_format(stream, "adrs (%X)", a); return len | flags;
	case 0x3720: util::stream_format(stream, "matrix P(%X)", a); return len | flags;
	case 0x3730: util::stream_format(stream, "format P(%X)", a); return len | flags;
	case 0x3760: util::stream_format(stream, "adrs P(%X)", a); return len | flags;
	case 0x3900: util::stream_format(stream, "chg ACC, P(%X)", a); return len | flags;
	case 0x3d00: util::stream_format(stream, "mov ACC, P(%X)", a); return len | flags;
	case 0x3f00: util::stream_format(stream, "mov P(%X), ACC", a); return len | flags;
	default: break;
	}

	if ((op & 0x3f80) == 0x3800)
	{
		util::stream_format(stream, "chg ACC, %02X", ((op & 0x70) | ((a == 0x0f) ? 0x0f : a)));
		return len | flags;
	}
	if ((op & 0x3f80) == 0x3c00)
	{
		util::stream_format(stream, "mov ACC, %02X", ((op & 0x70) | a));
		return len | flags;
	}
	if ((op & 0x3f80) == 0x3e00)
	{
		util::stream_format(stream, "mov %02X, ACC", ((op & 0x70) | a));
		return len | flags;
	}

	util::stream_format(stream, "dw %04X", op);
	return len;
}
